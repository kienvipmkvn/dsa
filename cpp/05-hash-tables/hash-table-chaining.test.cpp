#include "hash-table-chaining.hpp"
#include "hash-table-contract.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

// The hash function's own cases run first (see hashing_cases in hash-table-contract.hpp
// -- neither table can test it, because a hash returning a constant leaves every
// correctness case passing and every operation O(n)), then the whole shared suite, then
// the cases that only mean anything when the colliding entries live in linked lists.
//
// Note that the plain contract::table_match is passed here. The open addressing driver
// passes a stricter one; chaining has no invariant to add, because a chain can be any
// length, the table works at any load factor, and nothing here can loop forever. That
// asymmetry is genuinely the difference between the two implementations.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up to
// that point -- so the run stops at the first thing left to write instead of calling
// std::terminate, and still exits non-zero. An out_of_range from a finished method is a
// real result and is not caught here.
//
// Run this one under a sanitizer once it compiles. Every entry is a raw `new` and the
// only thing that frees them is clear(), which the destructor calls -- a leak here is
// invisible to every assertion in the file:
//
//   clang++ -std=c++20 -Wall -Wextra -fsanitize=address 05-hash-tables\hash-table-chaining.test.cpp -o t.exe
int main() {
    try {
        contract::hashing_cases();

        contract::run<dsa::HashTableChaining>(
            "chaining",
            [](const std::string &label, dsa::HashTableChaining &table, const contract::Model &expected) {
                contract::table_match(label, table, expected);
            });

        {
            // Pins down the exact predicate the file specifies: grow when
            // (size + 1) / capacity would be strictly greater than 0.75.
            //
            // Starting at 4, the first three puts leave the load factor at 0.25, 0.5
            // and exactly 0.75 -- and 0.75 does not exceed 0.75, so none of them grows.
            // The fourth would make it 1.0 and does.
            //
            // If this fails at the third put rather than the fourth, the comparison is
            // >= where it should be >. If it never fires at all, the arithmetic is
            // integer division: (size + 1) / capacity is 0 for any table that is not
            // already overfull, so the condition can never be true. Cast to double.
            dsa::HashTableChaining table(4);
            check::equal("chaining: starts at 4", table.capacity(), std::size_t{4});

            table.put("a", 1);
            check::equal("chaining: capacity after 1", table.capacity(), std::size_t{4});
            table.put("b", 2);
            check::equal("chaining: capacity after 2", table.capacity(), std::size_t{4});
            table.put("c", 3);
            check::equal("chaining: capacity after 3", table.capacity(), std::size_t{4});
            table.put("d", 4);
            check::equal("chaining: capacity after 4", table.capacity(), std::size_t{8});

            table.put("e", 5);
            table.put("f", 6);
            check::equal("chaining: capacity holds at 8", table.capacity(), std::size_t{8});
            table.put("g", 7);
            check::equal("chaining: capacity after 7", table.capacity(), std::size_t{16});

            // Everything survived all of it.
            contract::Model model;
            for (int i = 0; i < 7; ++i) model[std::string(1, static_cast<char>('a' + i))] = i + 1;
            contract::table_match("chaining: after the growth sequence", table, model);
        }

        {
            dsa::HashTableChaining table(8);
            check::equal("chaining: empty load factor", table.load_factor(), 0.0);
            table.put("a", 1);
            table.put("b", 2);
            check::equal("chaining: load factor with two", table.load_factor(), 0.25);
            table.remove("a");
            check::equal("chaining: load factor after a removal", table.load_factor(), 0.125);
        }

        {
            // Six hundred keys in a table that starts at 2 slots. Collisions are
            // certain several times over -- the table spends its early life smaller
            // than the number of keys in it, and 600 keys never distribute perfectly
            // across any array. longest_chain proves it actually happened rather than
            // leaving it as an assumption.
            dsa::HashTableChaining table(2);
            for (int i = 0; i < 600; ++i) table.put("key" + std::to_string(i), i);

            check::is_true("chaining: 600 keys produced at least one chain",
                           table.longest_chain() > 1);

            bool ok = true;
            for (int i = 0; i < 600; ++i) {
                if (table.get("key" + std::to_string(i)) != i) ok = false;
            }
            check::is_true("chaining: every colliding key is still findable", ok);
        }

        {
            // The performance claim, made checkable. At a load factor below 0.75 the
            // average chain is about one node and the longest should be a handful. A
            // chain of hundreds means the hash is piling keys up and every operation on
            // this table is really O(n) -- which no correctness case can see.
            //
            // The bound is generous on purpose: the exact maximum depends on the hash,
            // and what this rules out is the hash that does no work at all.
            dsa::HashTableChaining table;
            for (int i = 0; i < 5000; ++i) table.put("session-" + std::to_string(i), i);

            check::is_true("chaining: chains stay short with a decent hash",
                           table.longest_chain() < 15);
        }

        {
            dsa::HashTableChaining empty_table;
            check::equal("chaining: empty longest_chain", empty_table.longest_chain(), std::size_t{0});

            dsa::HashTableChaining cleared;
            cleared.put("a", 1);
            cleared.clear();
            check::equal("chaining: cleared longest_chain", cleared.longest_chain(), std::size_t{0});
        }

        {
            // Unlinking has two cases and the head one is the case people forget: there
            // is no previous node to repoint, so the bucket array itself has to be
            // updated. A remove that only ever writes previous->next silently does
            // nothing when the match is the head -- the entry stays findable and the
            // count drops, so the table now disagrees with itself.
            //
            // Built by putting many keys into a tiny table so that chains three deep
            // exist, then removing keys one at a time and checking every survivor after
            // each.
            dsa::HashTableChaining table(2);
            contract::Model model;
            for (int i = 0; i < 60; ++i) {
                table.put("k" + std::to_string(i), i);
                model["k" + std::to_string(i)] = i;
            }

            check::is_true("chaining: built at least one real chain to remove from",
                           table.longest_chain() >= 2);

            bool ok = true;
            std::vector<std::string> keys = table.keys();
            for (const std::string &key : keys) {
                if (!table.remove(key)) ok = false;
                model.erase(key);
                if (table.size() != model.size()) ok = false;
                for (const auto &entry : model) {
                    if (table.get(entry.first) != entry.second) ok = false;
                }
            }
            check::is_true("chaining: removing head and middle nodes keeps the rest", ok);
            check::is_true("chaining: empty after removing everything", table.empty());
            check::equal("chaining: no chains left", table.longest_chain(), std::size_t{0});
        }

        {
            // A rehash that relinks the existing nodes has to capture node->next before
            // overwriting it. Forget, and the node being moved drags the remainder of
            // its old chain into its new bucket -- so keys become reachable from
            // buckets they do not belong to, the count says one thing and the chains
            // say another, and longest_chain climbs without limit.
            dsa::HashTableChaining table(2);
            contract::Model model;
            bool ok = true;

            for (int i = 0; i < 400; ++i) {
                const std::string key = "k" + std::to_string(i);
                table.put(key, i);
                model[key] = i;

                if (table.size() != model.size()) ok = false;
                if (table.keys().size() != model.size()) ok = false;
            }
            check::is_true("chaining: rehashing keeps the count honest", ok);
            check::is_true("chaining: rehashing does not splice chains together",
                           table.longest_chain() < 20);
            contract::table_match("chaining: after 400 rehashed keys", table, model);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and
        // look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
