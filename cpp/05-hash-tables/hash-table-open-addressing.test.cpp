#include "hash-table-contract.hpp"
#include "hash-table-open-addressing.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

/// The strengthened match. This is the driver that adds to the shared suite, and the
/// extra assertion is not cosmetic: a probe walks forward until it hits an empty slot,
/// so if the table can ever fill completely, a lookup for an absent key wraps around
/// forever and the test process hangs rather than failing. Asserting it after every
/// operation in the inherited suite turns that hang into an ordinary red line at the
/// operation that caused it.
void strict_match(const std::string &label, dsa::HashTableOpenAddressing &table,
                  const contract::Model &expected) {
    contract::table_match(label, table, expected);

    check::is_true(label + " has a free slot", table.size() < table.capacity());
    check::is_true(label + " used accounting",
                   table.size() + table.tombstones() <= table.capacity());
}

} // namespace

// The hash function's cases run first, then the whole shared suite with the stricter
// match above, then the cases that only mean anything when there is nowhere else to put
// a colliding key.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up to
// that point -- so the run stops at the first thing left to write instead of calling
// std::terminate, and still exits non-zero.
//
// If this file ever *hangs* rather than failing, the load factor is not being enforced
// and a probe loop has nowhere to stop. That is the one failure mode in this chapter
// that a test cannot report, which is exactly why strict_match exists.
int main() {
    try {
        contract::hashing_cases();

        contract::run<dsa::HashTableOpenAddressing>("open", strict_match);

        {
            // Pins down the exact predicate the file specifies: grow when
            // (used + 1) / capacity would be strictly greater than 0.5.
            //
            // Starting at 4, the first put takes it to 0.25 and the second to exactly
            // 0.5, neither of which exceeds 0.5. The third would make it 0.75 and grows.
            //
            // The threshold is lower than the chaining table's on purpose -- primary
            // clustering makes linear probing slow long before the array is full -- so
            // the two implementations deliberately do not grow at the same moment, and
            // that is why the growth cases live in the per-implementation files.
            dsa::HashTableOpenAddressing table(4);
            check::equal("open: starts at 4", table.capacity(), std::size_t{4});

            table.put("a", 1);
            check::equal("open: capacity after 1", table.capacity(), std::size_t{4});
            table.put("b", 2);
            check::equal("open: capacity after 2", table.capacity(), std::size_t{4});
            table.put("c", 3);
            check::equal("open: capacity after 3", table.capacity(), std::size_t{8});
            table.put("d", 4);
            check::equal("open: capacity after 4", table.capacity(), std::size_t{8});
            table.put("e", 5);
            check::equal("open: capacity after 5", table.capacity(), std::size_t{16});

            contract::Model model;
            for (int i = 0; i < 5; ++i) model[std::string(1, static_cast<char>('a' + i))] = i + 1;
            strict_match("open: after the growth sequence", table, model);
        }

        {
            // Stated separately from strict_match because it is what the whole design
            // rests on, and because this version watches it through a workload of
            // removals as well as insertions -- where the number that matters is
            // entries plus tombstones, not entries alone.
            dsa::HashTableOpenAddressing table(2);
            bool ok = true;

            for (int i = 0; i < 1000; ++i) {
                table.put("k" + std::to_string(i), i);
                if (i % 3 == 0) table.remove("k" + std::to_string(i / 2));
                if (table.size() + table.tombstones() >= table.capacity()) ok = false;
            }
            check::is_true("open: there is always at least one free slot", ok);
        }

        {
            // The mechanism, checked directly rather than only through its
            // consequences. A remove that empties the slot reports zero tombstones here
            // and then loses keys somewhere else entirely, which is a much harder
            // failure to read.
            dsa::HashTableOpenAddressing table;
            for (int i = 0; i < 20; ++i) table.put("k" + std::to_string(i), i);
            check::equal("open: no tombstones yet", table.tombstones(), std::size_t{0});

            table.remove("k5");
            check::equal("open: one tombstone", table.tombstones(), std::size_t{1});
            check::equal("open: size dropped", table.size(), std::size_t{19});

            table.remove("k6");
            table.remove("k7");
            check::equal("open: three tombstones", table.tombstones(), std::size_t{3});
            check::equal("open: size dropped again", table.size(), std::size_t{17});

            // Removing something absent creates nothing.
            check::is_true("open: removing a removed key is false", !table.remove("k5"));
            check::is_true("open: removing an absent key is false", !table.remove("nope"));
            check::equal("open: still three tombstones", table.tombstones(), std::size_t{3});
        }

        {
            // A tombstone is a free slot for insertion purposes, and reusing it is what
            // stops a table that churns one key from growing forever. A put that
            // insists on an Empty slot leaves the tombstone count climbing every cycle.
            dsa::HashTableOpenAddressing table;
            for (int i = 0; i < 20; ++i) table.put("k" + std::to_string(i), i);
            const std::size_t capacity = table.capacity();

            bool ok = true;
            for (int round = 0; round < 500; ++round) {
                table.remove("k5");
                if (table.size() != 19) ok = false;
                table.put("k5", round);
                if (table.size() != 20) ok = false;
                if (table.get("k5") != round) ok = false;
            }
            check::is_true("open: 500 remove/put cycles on one key stay correct", ok);
            check::equal("open: and never grew the table", table.capacity(), capacity);
            check::is_true("open: because the tombstone was reused", table.tombstones() <= 1);
        }

        {
            // The subtle half of put. When the probe passes a tombstone it has to
            // remember it and *keep going*, because the key may already exist further
            // along the sequence. A put that stops at the first tombstone and inserts
            // there ends up with two slots claiming the same key: the size is one too
            // high, and which value get returns depends on which slot the probe reaches
            // first.
            //
            // Built by filling a small table, punching holes in it, and then overwriting
            // every key still there. With this many keys in this few slots, some of
            // those overwrites certainly probe past a tombstone.
            dsa::HashTableOpenAddressing table(2);
            contract::Model model;
            for (int i = 0; i < 300; ++i) {
                table.put("k" + std::to_string(i), i);
                model["k" + std::to_string(i)] = i;
            }
            for (int i = 0; i < 300; i += 2) {
                table.remove("k" + std::to_string(i));
                model.erase("k" + std::to_string(i));
            }

            check::is_true("open: there are tombstones to probe past", table.tombstones() > 0);

            bool ok = true;
            for (const std::string &key : table.keys()) {
                table.put(key, 999);
                model[key] = 999;
                if (table.size() != model.size()) ok = false;
            }
            check::is_true("open: put over a key that sits past a tombstone", ok);
            strict_match("open: after overwriting everything", table, model);
        }

        {
            // The reason the rehash trigger watches used_ rather than count_. Churn the
            // table hard: the size stays put, but every remove leaves a tombstone. A
            // table that grows on the live count alone never rehashes, never reclaims,
            // and ends up walking a trail of dead slots on every lookup -- technically
            // correct and unusably slow, and eventually it runs out of free slots and
            // hangs.
            //
            // A table that grows on used_ does rehash, and a rehash drops every
            // tombstone on the floor. So the tombstone count has to come back down,
            // repeatedly.
            dsa::HashTableOpenAddressing table;
            int reclaimed = 0;
            std::size_t previous = 0;

            for (int i = 0; i < 5000; ++i) {
                table.put("k" + std::to_string(i), i);
                if (i >= 30) table.remove("k" + std::to_string(i - 30));

                if (table.tombstones() < previous) ++reclaimed;
                previous = table.tombstones();
            }

            check::is_true("open: tombstones are reclaimed by growing", reclaimed > 0);
            check::equal("open: churned size", table.size(), std::size_t{30});

            bool ok = true;
            for (int i = 4970; i < 5000; ++i) {
                if (table.get("k" + std::to_string(i)) != i) ok = false;
            }
            check::is_true("open: and the survivors survived", ok);
        }

        {
            dsa::HashTableOpenAddressing table;
            for (int i = 0; i < 20; ++i) table.put("k" + std::to_string(i), i);
            for (int i = 0; i < 20; i += 2) table.remove("k" + std::to_string(i));
            check::is_true("open: tombstones exist before the clear", table.tombstones() > 0);

            table.clear();
            check::equal("open: clear removes entries", table.size(), std::size_t{0});
            check::equal("open: clear removes tombstones too", table.tombstones(), std::size_t{0});

            contract::Model model;
            strict_match("open: cleared", table, model);
        }

        {
            // A tombstone occupies the array and slows every probe that walks it, so for
            // the purpose of "how full is this table?" it is exactly as bad as a live
            // entry. A load_factor computed from the live count alone reports a nearly
            // empty table that is in fact nearly full.
            dsa::HashTableOpenAddressing table(16);
            for (int i = 0; i < 6; ++i) table.put("k" + std::to_string(i), i);
            const double before = table.load_factor();

            table.remove("k0");
            table.remove("k1");

            check::equal("open: size after two removals", table.size(), std::size_t{4});
            check::equal("open: tombstones after two removals", table.tombstones(), std::size_t{2});
            check::equal("open: load factor counts tombstones", table.load_factor(), before);
        }

        {
            // This table owns nothing but a vector of self-contained slots, so unlike
            // every structure since chapter 2 it is copyable for free -- no destructor,
            // no rule of three, nothing written. hash-set.hpp depends on that, so it is
            // worth one case confirming the copy is a real one rather than two names for
            // the same storage.
            dsa::HashTableOpenAddressing original;
            for (int i = 0; i < 10; ++i) original.put("k" + std::to_string(i), i);

            dsa::HashTableOpenAddressing copy = original;
            check::equal("copy: same size", copy.size(), original.size());
            check::equal("copy: same value", copy.get("k3"), 3);

            copy.put("k3", 999);
            copy.remove("k4");
            copy.put("brand-new", 1);

            check::equal("copy: original value untouched", original.get("k3"), 3);
            check::is_true("copy: original key untouched", original.contains_key("k4"));
            check::is_true("copy: original did not gain a key", !original.contains_key("brand-new"));
            check::equal("copy: original size untouched", original.size(), std::size_t{10});
            check::equal("copy: the copy has its own contents", copy.size(), std::size_t{10});
            check::equal("copy: and its own value", copy.get("k3"), 999);
        }
    } catch (const std::logic_error &e) {
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
