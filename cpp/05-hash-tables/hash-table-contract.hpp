// Every behaviour both hash tables must share, written once.
//
// hash-table-chaining.test.cpp and hash-table-open-addressing.test.cpp each call
// contract::run<TheTable>(...) and get the whole suite. C# needed an interface
// (IHashTable) before its test base could say "any table"; a function template needs
// nothing -- it just uses the members it uses, and fails to compile if the type does
// not have them.
//
// The `match` callback is the other half of the trick. The open addressing driver
// passes one that also asserts size() < capacity() -- the invariant that guarantees a
// free slot exists, and a free slot is the only thing that terminates a probe loop. So
// every case below, including the 2000-step random run, silently checks that the table
// can never be probed forever. The chaining driver passes the plain one, because
// chaining has no such requirement, and the asymmetry is real rather than an oversight.
//
// Every case compares keys() as a **sorted** vector. The contract promises no order,
// the real order depends on the bucket layout, and the layout changes on every rehash
// -- so comparing them unsorted would assert something the structure explicitly does
// not offer.
//
// Note how many cases here go through a resize and then keep using the table. A rehash
// recomputes every key's home, so it is the likeliest place for a table to lose
// entries, and a table that never grows past its first array will not show you.
//
// Not a catalogue item and never compiled on its own.
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "../check.hpp"
#include "hashing.hpp"

namespace contract {

/// The model both suites compare against: a std::map, which is a red-black tree and so
/// is obviously correct, obviously ordered, and obviously not a hash table.
using Model = std::map<std::string, int>;

template <typename F>
inline void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

template <typename F>
inline void throws_invalid_argument(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::invalid_argument &) {
        check::is_true(label + " throws", true);
    }
}

inline std::vector<std::string> sorted_keys(const Model &model) {
    std::vector<std::string> keys;
    keys.reserve(model.size());
    for (const auto &entry : model) keys.push_back(entry.first);
    return keys; // std::map is already sorted
}

/// Checks the table holds exactly `expected`, through every read path there is: size,
/// empty, keys, get, try_get, contains_key.
template <typename TableT>
inline void table_match(const std::string &label, TableT &table, const Model &expected) {
    check::equal(label + " size", table.size(), expected.size());
    check::equal(label + " empty", table.empty(), expected.empty());

    std::vector<std::string> keys = table.keys();
    std::sort(keys.begin(), keys.end());
    check::equal(label + " keys", keys, sorted_keys(expected));

    bool ok = true;
    for (const auto &entry : expected) {
        if (!table.contains_key(entry.first)) ok = false;
        if (table.get(entry.first) != entry.second) ok = false;
        int fetched = -1;
        if (!table.try_get(entry.first, fetched)) ok = false;
        if (fetched != entry.second) ok = false;
    }
    check::is_true(label + " every entry readable", ok);

    // A key nobody ever inserted, checked every time. Cheap, and it catches a probe or
    // a walk that returns a slot it should have rejected.
    int ignored = 0;
    check::is_true(label + " absent key", !table.contains_key("absent-sentinel"));
    check::is_true(label + " absent try_get", !table.try_get("absent-sentinel", ignored));
}

template <typename TableT>
inline void fill(TableT &table, Model &model, const std::vector<std::pair<std::string, int>> &entries) {
    for (const auto &entry : entries) {
        table.put(entry.first, entry.second);
        model[entry.first] = entry.second;
    }
}

/// The hash function's own cases. Both drivers call this, because neither table can
/// test it: a hash returning a constant leaves every case in `run` passing and every
/// operation O(n), and a test suite cannot see speed.
inline void hashing_cases() {
    using dsa::hashing::bucket_of;
    using dsa::hashing::hash_of;

    // Determinism, which sounds too obvious to test until you remember that a hash
    // seeded from the clock or from an address compiles fine. A key stored under one
    // hash and looked up under another is simply gone.
    {
        bool ok = true;
        for (const std::string &key : {"", "a", "cat", "a longer key with spaces", "9"}) {
            if (hash_of(key) != hash_of(key)) ok = false;
        }
        check::is_true("hash: deterministic", ok);
    }

    // Two distinct string objects with the same characters. A hash computed from the
    // address rather than the contents passes the case above and fails here.
    {
        std::string built = "de";
        built += "ploy";
        check::equal("hash: equal keys hash equally", hash_of(built), hash_of("deploy"));
    }

    // Not strictly required -- any pair is allowed to collide -- but a hash that gives
    // these the same answer is doing no mixing at all, and the structure rests on it
    // doing some.
    {
        bool ok = hash_of("user1") != hash_of("user2") && hash_of("ab") != hash_of("ba") &&
                  hash_of("a") != hash_of("aa") && hash_of("cat") != hash_of("dog");
        check::is_true("hash: similar keys hash differently", ok);
    }

    // Unsigned arithmetic means the modulo is always in range by construction. The C#
    // version of this case is load-bearing -- its hash returns a signed int and about
    // half of all keys hash negative -- and here it is a sanity check that the modulo
    // is present at all.
    {
        bool ok = true;
        for (std::size_t capacity : {std::size_t{1}, std::size_t{2}, std::size_t{7},
                                     std::size_t{8}, std::size_t{1024}}) {
            for (int i = 0; i < 20000; ++i) {
                if (bucket_of("key" + std::to_string(i), capacity) >= capacity) ok = false;
            }
        }
        check::is_true("hash: bucket is always in range", ok);
    }

    // Degenerate but legal: every key lands in the only slot there is.
    {
        bool ok = true;
        for (const std::string &key : {"", "a", "cat", "user1", "zzzzzzzzzz"}) {
            if (bucket_of(key, 1) != 0) ok = false;
        }
        check::is_true("hash: capacity of one", ok);
    }

    // The one statistical assertion in the repo, and the only check that can tell an
    // O(1) hash table from an O(n) one.
    //
    // A thousand keys into 1024 buckets. A uniform hash fills about 638 of them -- that
    // is 1024 * (1 - (1 - 1/1024)^1000), and the gap from 1000 is collisions, which are
    // expected. The bounds are generous because the exact number depends on the hash;
    // what they rule out is the two hashes people write by accident:
    //
    //   return 0;             1 bucket used, one chain a thousand nodes long
    //   return key.size();    about 5 buckets used, and this is the sneaky one -- it is
    //                         deterministic, it satisfies both stated requirements, and
    //                         it makes the table a linked list
    //
    // Sequential keys are the right input because they are the realistic hostile case:
    // "user1", "user2", "session-1000" differ in one or two characters, and a hash that
    // does not smear its low bits upwards puts them all in adjacent buckets.
    {
        const std::size_t capacity = 1024;
        std::vector<int> counts(capacity, 0);
        for (int i = 0; i < 1000; ++i) counts[bucket_of("key" + std::to_string(i), capacity)]++;

        std::size_t used = 0;
        int fullest = 0;
        for (int c : counts) {
            if (c > 0) ++used;
            fullest = std::max(fullest, c);
        }

        check::is_true("hash: sequential keys spread across buckets (used > 400)", used > 400);
        check::is_true("hash: no bucket is overloaded (fullest < 25)", fullest < 25);
    }

    // The property the multiply in FNV-1a exists for. XOR alone would put these 26 keys
    // in 26 adjacent buckets; the multiply smears the changed low bits across the whole
    // word first, so they scatter.
    {
        std::vector<std::size_t> buckets;
        for (char c = 'a'; c <= 'z'; ++c) {
            buckets.push_back(bucket_of(std::string("prefix-") + c, 64));
        }
        std::sort(buckets.begin(), buckets.end());
        const std::size_t distinct =
            static_cast<std::size_t>(std::unique(buckets.begin(), buckets.end()) - buckets.begin());
        check::is_true("hash: keys differing in one character spread out", distinct > 12);
    }

    // A hash that only looks at the first few characters -- a real optimisation in some
    // libraries, and a disaster when the keys are URLs sharing a long prefix.
    {
        std::vector<std::size_t> buckets;
        for (int i = 0; i < 200; ++i) {
            buckets.push_back(
                bucket_of("https://example.com/very/long/shared/prefix/resource/" + std::to_string(i), 256));
        }
        std::sort(buckets.begin(), buckets.end());
        const std::size_t distinct =
            static_cast<std::size_t>(std::unique(buckets.begin(), buckets.end()) - buckets.begin());
        check::is_true("hash: long keys with a shared prefix still spread", distinct > 80);
    }
}

/// The shared suite. `match(label, table, expected)` is how each case checks the
/// contents -- pass contract::table_match for chaining, or something stricter.
template <typename TableT, typename MatchFn>
inline void run(const std::string &prefix, MatchFn match) {
    const std::string p = prefix + ": ";

    // ---------------- empty table ----------------
    {
        TableT table;
        Model model;
        match(p + "fresh", table, model);
        check::is_true(p + "fresh has capacity", table.capacity() > 0);
    }

    {
        TableT table;
        int value = 12345;
        throws_out_of_range(p + "get on empty", [&table]() { table.get("nothing"); });
        check::is_true(p + "try_get on empty", !table.try_get("nothing", value));
        // try_get writes `out` only on success, so a failed lookup must leave it alone.
        // This is the one place the C++ contract differs from C#'s, where an out
        // parameter must be assigned on every path.
        check::equal(p + "try_get left out alone", value, 12345);
        check::is_true(p + "contains_key on empty", !table.contains_key("nothing"));
    }

    {
        // Removing something absent is a no-op, not an error. That is why remove
        // returns bool rather than throwing -- "delete if present" is the common case.
        TableT table;
        Model model;
        check::is_true(p + "remove on empty is false", !table.remove("nothing"));
        match(p + "still empty", table, model);
    }

    // ---------------- put and get ----------------
    {
        TableT table;
        Model model;
        fill(table, model, {{"cat", 1}});
        match(p + "one entry", table, model);
        fill(table, model, {{"dog", 2}});
        match(p + "two entries", table, model);
        fill(table, model, {{"emu", 3}});
        match(p + "three entries", table, model);
    }

    {
        // The classic put bug in one case. A table that inserts instead of overwriting
        // has two entries for "cat", a size of 3, and a get that returns whichever the
        // chain or probe order happens to reach first.
        TableT table;
        Model model;
        fill(table, model, {{"cat", 1}, {"dog", 2}});

        fill(table, model, {{"cat", 99}});
        match(p + "overwrite", table, model);
        check::equal(p + "overwrite size", table.size(), std::size_t{2});

        fill(table, model, {{"cat", 100}, {"cat", 101}});
        check::equal(p + "repeated overwrite size", table.size(), std::size_t{2});
        check::equal(p + "repeated overwrite value", table.get("cat"), 101);
    }

    {
        // A put that treats an overwrite as an insertion also feeds the load factor, so
        // a table hammered with updates to one key resizes forever and fills with
        // duplicates. capacity() is the cheapest place to see it.
        TableT table;
        table.put("key", 0);
        const std::size_t capacity = table.capacity();

        for (int i = 0; i < 500; ++i) table.put("key", i);

        check::equal(p + "overwriting does not grow: size", table.size(), std::size_t{1});
        check::equal(p + "overwriting does not grow: value", table.get("key"), 499);
        check::equal(p + "overwriting does not grow: capacity", table.capacity(), capacity);
    }

    {
        // Keys are unique; values are not, and nothing may deduplicate on value.
        TableT table;
        Model model;
        fill(table, model, {{"a", 7}, {"b", 7}, {"c", 7}});
        match(p + "same value under three keys", table, model);
    }

    {
        // The empty string hashes like anything else and must not be special-cased --
        // not as "missing", not as a sentinel, not as an unused slot.
        TableT table;
        Model model;
        fill(table, model, {{"", 42}, {"a", 1}});
        check::is_true(p + "empty key present", table.contains_key(""));
        check::equal(p + "empty key value", table.get(""), 42);
        match(p + "empty string is a key", table, model);

        check::is_true(p + "empty key removable", table.remove(""));
        model.erase("");
        match(p + "after removing the empty key", table, model);
    }

    {
        // A key built by concatenation is a different object with the same characters.
        // std::string's operator== compares contents, so the straightforward version is
        // right -- this catches a comparison of pointers or of .c_str().
        TableT table;
        table.put("deploy-service", 1);

        std::string built = "deploy";
        built += "-";
        built += "service";

        check::is_true(p + "keys compared by content", table.contains_key(built));
        check::equal(p + "and readable by content", table.get(built), 1);

        table.put(built, 2);
        check::equal(p + "and writable by content: size", table.size(), std::size_t{1});
        check::equal(p + "and writable by content: value", table.get("deploy-service"), 2);
    }

    // ---------------- missing keys ----------------
    {
        TableT table;
        Model model;
        fill(table, model, {{"cat", 1}, {"dog", 2}});

        int value = -1;
        throws_out_of_range(p + "get a missing key", [&table]() { table.get("emu"); });
        check::is_true(p + "try_get a missing key", !table.try_get("emu", value));
        check::is_true(p + "contains a missing key", !table.contains_key("emu"));

        // The failed lookups must not have inserted anything, which a probe or a walk
        // that creates the slot it was looking for very much would.
        match(p + "unchanged by failed lookups", table, model);
    }

    {
        // Nothing should be comparing by length, by first character, or by hash alone.
        // Two keys with the same hash must still be told apart by their contents, and
        // these four are deliberately confusable.
        TableT table;
        Model model;
        fill(table, model, {{"a", 1}, {"ab", 2}, {"abc", 3}, {"abcd", 4}});

        bool ok = table.get("a") == 1 && table.get("ab") == 2 && table.get("abc") == 3 &&
                  table.get("abcd") == 4 && !table.contains_key("abcde") && !table.contains_key("b");
        check::is_true(p + "prefixes are different keys", ok);
    }

    // ---------------- remove ----------------
    {
        TableT table;
        Model model;
        fill(table, model, {{"cat", 1}, {"dog", 2}, {"emu", 3}});

        check::is_true(p + "remove reports true", table.remove("dog"));
        model.erase("dog");
        match(p + "after remove", table, model);
        throws_out_of_range(p + "get a removed key", [&table]() { table.get("dog"); });

        // Removing it again is false, and must not decrement the count a second time.
        check::is_true(p + "remove again is false", !table.remove("dog"));
        check::equal(p + "size after a failed remove", table.size(), std::size_t{2});
    }

    {
        // The drain-then-refill shape every chapter has. Here it is where an open
        // addressing table full of tombstones has to keep working, and where a chaining
        // table with a mis-unlinked head shows up.
        TableT table;
        Model model;
        fill(table, model, {{"a", 1}, {"b", 2}, {"c", 3}});
        table.remove("a");
        table.remove("b");
        table.remove("c");
        model.clear();
        match(p + "emptied by removal", table, model);

        fill(table, model, {{"d", 4}});
        match(p + "refilled", table, model);
        fill(table, model, {{"a", 9}});
        match(p + "refilled with an old key", table, model);
        check::equal(p + "refilled value", table.get("a"), 9);
    }

    {
        // The most important case in the file, and the one the open addressing item
        // exists for. Two hundred keys guarantees collisions by the birthday bound, so
        // some survivors are certainly sitting past a removed key in a probe sequence,
        // or further down a chain from one.
        //
        // A remove that empties its slot instead of tombstoning it, or a lookup that
        // stops at a tombstone, cuts those sequences and loses keys that are still
        // physically present. Nothing throws; the table just quietly forgets things.
        TableT table;
        Model model;
        for (int i = 0; i < 200; ++i) {
            const std::string key = "key" + std::to_string(i);
            table.put(key, i);
            model[key] = i;
        }
        match(p + "200 keys in", table, model);

        bool ok = true;
        for (int i = 0; i < 200; i += 2) {
            const std::string key = "key" + std::to_string(i);
            if (!table.remove(key)) ok = false;
            model.erase(key);

            for (const auto &entry : model) {
                if (!table.contains_key(entry.first)) ok = false;
                if (table.get(entry.first) != entry.second) ok = false;
            }
        }
        check::is_true(p + "removing breaks no other key's lookup", ok);
        match(p + "after removing every other key", table, model);
    }

    {
        // On an open addressing table this is where a tombstone has to be reusable; on
        // a chaining table it is where a re-prepended node must not collide with a
        // stale link.
        TableT table;
        Model model;
        for (int i = 0; i < 100; ++i) {
            table.put("k" + std::to_string(i), i);
            model["k" + std::to_string(i)] = i;
        }
        for (int i = 0; i < 100; i += 3) {
            table.remove("k" + std::to_string(i));
            model.erase("k" + std::to_string(i));
        }
        for (int i = 0; i < 100; i += 3) {
            table.put("k" + std::to_string(i), i * 10);
            model["k" + std::to_string(i)] = i * 10;
        }
        match(p + "removed keys can be put back", table, model);
    }

    // ---------------- clear ----------------
    {
        TableT table;
        Model model;
        fill(table, model, {{"a", 1}, {"b", 2}, {"c", 3}});

        table.clear();
        model.clear();
        match(p + "cleared", table, model);
        check::is_true(p + "cleared contains", !table.contains_key("a"));
        throws_out_of_range(p + "get after clear", [&table]() { table.get("b"); });

        fill(table, model, {{"d", 4}, {"a", 5}});
        match(p + "reused after clear", table, model);
    }

    {
        // Reaching clear from a table already full of holes. An open addressing clear
        // that resets live slots but leaves tombstones still reports a size of 0 -- and
        // then every lookup for an absent key walks all of them.
        TableT table;
        Model model;
        for (int i = 0; i < 100; ++i) table.put("k" + std::to_string(i), i);
        for (int i = 0; i < 100; i += 2) table.remove("k" + std::to_string(i));

        table.clear();
        match(p + "cleared from a table full of holes", table, model);

        bool ok = true;
        for (int i = 0; i < 100; ++i) {
            if (table.contains_key("k" + std::to_string(i))) ok = false;
        }
        check::is_true(p + "nothing survived the clear", ok);

        for (int i = 0; i < 50; ++i) {
            table.put("k" + std::to_string(i), i);
            model["k" + std::to_string(i)] = i;
        }
        match(p + "refilled after that clear", table, model);
    }

    {
        TableT table;
        Model model;
        table.clear();
        match(p + "clear on empty", table, model);
    }

    // ---------------- keys ----------------
    {
        TableT table;
        Model model;
        fill(table, model, {{"a", 1}, {"b", 2}, {"c", 3}, {"d", 4}});

        std::vector<std::string> keys = table.keys();
        check::equal(p + "keys count", keys.size(), std::size_t{4});
        std::sort(keys.begin(), keys.end());
        check::equal(p + "keys are unique and complete", keys,
                     std::vector<std::string>({"a", "b", "c", "d"}));
    }

    {
        // On an open addressing table the removed key may still be sitting in its slot;
        // keys() has to test the slot state rather than whether the key looks populated.
        TableT table;
        Model model;
        fill(table, model, {{"a", 1}, {"b", 2}, {"c", 3}});
        table.remove("b");
        model.erase("b");
        match(p + "keys after a removal", table, model);
    }

    // ---------------- growth and rehashing ----------------
    {
        // A rehash recomputes every key's home, because the home depends on the
        // capacity. A rehash that copies slot for slot leaves a table where every
        // lookup computes an index nothing was stored at -- so this starts small,
        // forces several growths, and checks after each one that everything inserted so
        // far is still findable.
        TableT table(2);
        Model model;
        int growths = 0;
        std::size_t capacity = table.capacity();

        for (int i = 0; i < 300; ++i) {
            const std::string key = "key" + std::to_string(i);
            table.put(key, i);
            model[key] = i;

            if (table.capacity() != capacity) {
                ++growths;
                capacity = table.capacity();
                match(p + "after growth " + std::to_string(growths), table, model);
            }
        }

        check::is_true(p + "grew several times from capacity 2", growths >= 5);
        match(p + "after 300 keys from capacity 2", table, model);
    }

    {
        // Deliberate: the table never shrinks. Removing does not free the array and
        // clear does not either -- a table that shrank at its threshold would rehash on
        // every other operation while hovering there.
        TableT table;
        for (int i = 0; i < 200; ++i) table.put("k" + std::to_string(i), i);

        const std::size_t grown = table.capacity();
        check::is_true(p + "grew to hold 200", grown >= 200);

        for (int i = 0; i < 200; ++i) table.remove("k" + std::to_string(i));
        check::equal(p + "removal does not shrink", table.capacity(), grown);
        check::equal(p + "and the table is empty", table.size(), std::size_t{0});

        table.clear();
        check::equal(p + "clear does not shrink", table.capacity(), grown);
    }

    {
        // Whatever threshold an implementation picks, it has to enforce it. size()
        // strictly less than capacity() is the weakest form and is a hard correctness
        // requirement for open addressing, where it is what lets a probe loop stop.
        TableT table(2);
        bool ok = true;
        for (int i = 0; i < 500; ++i) {
            table.put("key" + std::to_string(i), i);
            if (table.size() >= table.capacity()) ok = false;
        }
        check::is_true(p + "the table stays below its load factor as it grows", ok);
    }

    {
        // A capacity of zero is not an index that is out of range -- it is an argument
        // that makes no sense -- so it gets its own exception type. See the note in
        // hash-table-chaining.hpp about why this repo has been using out_of_range for
        // everything until now.
        throws_invalid_argument(p + "capacity of zero", []() { TableT table(0); });
    }

    // ---------------- volume ----------------
    {
        // The load-bearing case for "O(1) average". Ten thousand inserts and ten
        // thousand lookups take a moment if the table is doing its job and take minutes
        // if every operation is a linear scan -- which is what a hash returning a
        // constant, or a table that never grows, actually produces.
        const int n = 10000;
        TableT table;
        for (int i = 0; i < n; ++i) table.put("key-" + std::to_string(i), i * 2);

        check::equal(p + "10k size", table.size(), static_cast<std::size_t>(n));

        bool ok = true;
        for (int i = 0; i < n; ++i) {
            if (table.get("key-" + std::to_string(i)) != i * 2) ok = false;
        }
        check::is_true(p + "10k keys all survive", ok);
        check::is_true(p + "10k does not invent keys", !table.contains_key("key-" + std::to_string(n)));

        std::vector<std::string> keys = table.keys();
        check::equal(p + "10k keys count", keys.size(), static_cast<std::size_t>(n));
        std::sort(keys.begin(), keys.end());
        check::is_true(p + "10k keys are unique",
                       std::unique(keys.begin(), keys.end()) == keys.end());
    }

    {
        // A table held at a constant small size while a hundred thousand keys pass
        // through it -- the shape a cache actually runs at. This is where an open
        // addressing table that never reclaims its tombstones falls over: the size
        // stays at 50, the capacity grows without bound, and every lookup walks an ever
        // longer trail of dead slots. It does not fail an assertion first; it just gets
        // slower until this is the slowest thing in the suite.
        TableT table;
        for (int i = 0; i < 50; ++i) table.put("k" + std::to_string(i), i);

        bool ok = true;
        for (int i = 50; i < 100000; ++i) {
            table.remove("k" + std::to_string(i - 50));
            table.put("k" + std::to_string(i), i);
            if (table.size() != 50) ok = false;
        }
        check::is_true(p + "churn keeps the size steady", ok);
        check::equal(p + "churn kept the newest key", table.get("k99999"), 99999);
        check::is_true(p + "churn dropped the oldest key", !table.contains_key("k0"));
        check::equal(p + "churn keys count", table.keys().size(), std::size_t{50});
    }

    // ---------------- mixed traffic ----------------
    {
        // The most useful case in the file: 2000 pseudo-random operations run against a
        // std::map in lockstep. Every silent failure this chapter can produce -- an
        // overwrite that inserted, a removal that cut someone else's probe sequence, a
        // rehash that dropped a bucket, a count that drifted -- surfaces here in a case
        // nobody thought to write by hand. The seed is fixed, so a failure is
        // reproducible.
        //
        // The key space is deliberately tiny (40 keys) so the same key is put, removed
        // and put again constantly, which is exactly the traffic that fills an open
        // addressing table with tombstones. A run with unique keys throughout would
        // miss all of it.
        std::mt19937 rng(20260828);
        std::uniform_int_distribution<int> op(0, 7);
        std::uniform_int_distribution<int> which(0, 39);
        std::uniform_int_distribution<int> val(0, 999);

        TableT table;
        Model model;
        bool agreed = true;

        for (int step = 0; step < 2000 && agreed; ++step) {
            const std::string key = "k" + std::to_string(which(rng));

            switch (op(rng)) {
            case 0:
            case 1:
            case 2:
            case 3: {
                const int v = val(rng);
                table.put(key, v);
                model[key] = v;
                break;
            }
            case 4:
            case 5: {
                const bool expected = model.erase(key) > 0;
                if (table.remove(key) != expected) agreed = false;
                break;
            }
            case 6: {
                int fetched = -1;
                const auto found = model.find(key);
                const bool got = table.try_get(key, fetched);
                if (got != (found != model.end())) agreed = false;
                if (got && fetched != found->second) agreed = false;
                break;
            }
            case 7:
                if (model.size() > 25) {
                    table.clear();
                    model.clear();
                }
                break;
            }

            if (table.size() != model.size()) agreed = false;
        }

        check::is_true(p + "mixed traffic agrees with std::map", agreed);
        match(p + "final state after mixed traffic", table, model);
    }
}

} // namespace contract
