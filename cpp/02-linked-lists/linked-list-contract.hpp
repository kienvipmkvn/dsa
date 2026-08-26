// Every behaviour both linked lists must share, written once.
//
// singly-linked-list.test.cpp and doubly-linked-list.test.cpp each call
// contract::run<TheList>(...) and get the whole suite. C# needed an interface
// (ILinkedList) before its test base could say "any linked list"; a function
// template needs nothing -- it just uses the members it uses, and fails to compile
// if the type does not have them. That is the practical difference between generics
// and templates, and this file is the clearest example of it in the repo.
//
// The `match` callback is the second half of the trick: the doubly linked test
// passes one that also walks the chain backwards, so every case below doubles as a
// check that the prev pointers were maintained -- with no duplicated cases.
//
// Not a catalogue item and never compiled on its own; it is included by the two
// .test.cpp files.
#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "../check.hpp"

namespace contract {

/// Runs `body` and reports whether it threw std::out_of_range.
template <typename F>
inline void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

/// Checks the list holds exactly `expected`, through every forward read path there
/// is: size, empty, to_vector, at(i), front/back, and the two indexes that must
/// always be rejected.
template <typename ListT>
inline void forward_match(const std::string &label, ListT &list, const std::vector<int> &expected) {
    check::equal(label + " size", list.size(), expected.size());
    check::equal(label + " empty", list.empty(), expected.empty());
    check::equal(label + " to_vector", list.to_vector(), expected);

    bool by_index = true;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (list.at(i) != expected[i]) by_index = false;
    }
    check::is_true(label + " at(i)", by_index);

    if (expected.empty()) {
        throws_out_of_range(label + " front on empty", [&list]() { list.front(); });
        throws_out_of_range(label + " back on empty", [&list]() { list.back(); });
    } else {
        check::equal(label + " front", list.front(), expected.front());
        check::equal(label + " back", list.back(), expected.back());
    }

    throws_out_of_range(label + " at(size)", [&list]() { list.at(list.size()); });
    // -1 as a size_t is the largest value there is, so the same single unsigned
    // comparison that guards the end of the list also catches it.
    throws_out_of_range(label + " at(-1)", [&list]() { list.at(static_cast<std::size_t>(-1)); });
}

/// Fills `list` with `values` using push_back.
template <typename ListT>
inline void fill(ListT &list, const std::vector<int> &values) {
    for (int value : values) list.push_back(value);
}

/// The shared suite. `match(label, list, expected)` is how each case checks the
/// contents -- pass contract::forward_match for a singly linked list, or something
/// stricter for a doubly linked one.
template <typename ListT, typename MatchFn>
inline void run(const std::string &prefix, MatchFn match) {
    const std::string p = prefix + ": ";

    // ---------------- empty list ----------------
    {
        ListT list;
        match(p + "fresh", list, {});
        check::equal(p + "fresh index_of", list.index_of(1), ListT::npos);
        check::is_true(p + "fresh contains", !list.contains(1));
    }

    {
        ListT list;
        throws_out_of_range(p + "pop_front on empty", [&list]() { list.pop_front(); });
        throws_out_of_range(p + "pop_back on empty", [&list]() { list.pop_back(); });
        throws_out_of_range(p + "remove_at on empty", [&list]() { list.remove_at(0); });
        check::is_true(p + "remove missing from empty", !list.remove(7));

        // And still after it has been filled and drained -- the pointers have to end
        // up back exactly where they started, not merely near enough.
        list.push_back(1);
        list.pop_back();
        throws_out_of_range(p + "pop_front after drain", [&list]() { list.pop_front(); });
        throws_out_of_range(p + "pop_back after drain", [&list]() { list.pop_back(); });
        match(p + "drained", list, {});
    }

    // ---------------- adding ----------------
    {
        ListT list;
        list.push_back(10);
        match(p + "push_back 1", list, {10});
        list.push_back(20);
        match(p + "push_back 2", list, {10, 20});
        list.push_back(30);
        match(p + "push_back 3", list, {10, 20, 30});
    }

    {
        ListT list;
        list.push_front(10);
        match(p + "push_front 1", list, {10});
        list.push_front(20);
        match(p + "push_front 2", list, {20, 10});
        list.push_front(30);
        match(p + "push_front 3", list, {30, 20, 10});
    }

    {
        ListT list;
        list.push_back(1);
        list.push_front(0);
        list.push_back(2);
        list.push_front(-1);
        match(p + "interleaved pushes", list, {-1, 0, 1, 2});
    }

    {
        ListT list;
        fill(list, {10, 30});

        list.insert_at(1, 20); // middle
        match(p + "insert middle", list, {10, 20, 30});

        list.insert_at(0, 0); // head
        match(p + "insert head", list, {0, 10, 20, 30});

        list.insert_at(list.size(), 40); // append -- index == size() is legal
        match(p + "insert at end", list, {0, 10, 20, 30, 40});
    }

    {
        ListT list;
        throws_out_of_range(p + "insert past end of empty", [&list]() { list.insert_at(1, 5); });
        list.insert_at(0, 5);
        match(p + "insert into empty", list, {5});
    }

    {
        ListT list;
        fill(list, {1, 2, 3});
        throws_out_of_range(p + "insert at size+1", [&list]() { list.insert_at(4, 9); });
        throws_out_of_range(p + "insert far past end", [&list]() { list.insert_at(99, 9); });
        throws_out_of_range(p + "insert at -1", [&list]() {
            list.insert_at(static_cast<std::size_t>(-1), 9);
        });
        match(p + "unchanged after bad inserts", list, {1, 2, 3});
    }

    {
        // Catches an insert_at that splices correctly but forgets to move tail_: the
        // list reads fine, then the next push_back lands in the wrong place.
        ListT list;
        fill(list, {1, 2});
        list.insert_at(2, 3);
        list.push_back(4);
        match(p + "append after inserting at end", list, {1, 2, 3, 4});
    }

    // ---------------- reading and writing by index ----------------
    {
        // at() returns a reference, so writing through it sticks.
        ListT list;
        fill(list, {1, 2, 3});
        list.at(0) = 10;
        list.at(2) = 30;
        match(p + "write through at()", list, {10, 2, 30});
    }

    // ---------------- removing ----------------
    {
        ListT list;
        fill(list, {1, 2, 3});
        check::equal(p + "pop_front returns head", list.pop_front(), 1);
        match(p + "after pop_front", list, {2, 3});
        check::equal(p + "pop_front again", list.pop_front(), 2);
        check::equal(p + "pop_front last", list.pop_front(), 3);
        match(p + "emptied by pop_front", list, {});
    }

    {
        ListT list;
        fill(list, {1, 2, 3});
        check::equal(p + "pop_back returns tail", list.pop_back(), 3);
        match(p + "after pop_back", list, {1, 2});
        check::equal(p + "pop_back again", list.pop_back(), 2);
        check::equal(p + "pop_back last", list.pop_back(), 1);
        match(p + "emptied by pop_back", list, {});
    }

    {
        // head_/tail_ have to survive a round trip through empty. A list that reports
        // size 0 but still holds a stale tail_ appends into a freed node.
        ListT list;
        fill(list, {1, 2, 3});
        list.pop_back();
        list.pop_front();
        list.pop_back();
        match(p + "drained completely", list, {});

        list.push_back(9);
        match(p + "rebuilt with push_back", list, {9});
        list.push_front(8);
        match(p + "rebuilt with push_front", list, {8, 9});
    }

    {
        ListT list;
        fill(list, {1, 2, 3, 4, 5});
        check::equal(p + "remove_at middle", list.remove_at(2), 3);
        match(p + "after remove middle", list, {1, 2, 4, 5});
        check::equal(p + "remove_at head", list.remove_at(0), 1);
        match(p + "after remove head", list, {2, 4, 5});
        check::equal(p + "remove_at tail", list.remove_at(list.size() - 1), 5);
        match(p + "after remove tail", list, {2, 4});
    }

    {
        ListT list;
        fill(list, {1, 2, 3});
        throws_out_of_range(p + "remove_at size", [&list]() { list.remove_at(3); });
        throws_out_of_range(p + "remove_at far past end", [&list]() { list.remove_at(99); });
        match(p + "unchanged after bad removes", list, {1, 2, 3});
    }

    {
        ListT list;
        fill(list, {1, 2, 3});
        list.remove_at(2);
        list.push_back(4);
        match(p + "append after removing tail", list, {1, 2, 4});
    }

    {
        ListT list;
        fill(list, {1, 2, 3, 2, 1});
        check::is_true(p + "remove finds 2", list.remove(2));
        match(p + "first 2 gone only", list, {1, 3, 2, 1});
        check::is_true(p + "remove finds 1", list.remove(1));
        match(p + "first 1 gone only", list, {3, 2, 1});
        check::is_true(p + "remove missing", !list.remove(99));
        match(p + "unchanged by missing remove", list, {3, 2, 1});
    }

    {
        ListT list;
        list.push_back(7);
        check::is_true(p + "remove the only element", list.remove(7));
        match(p + "empty after removing only", list, {});
        list.push_back(8);
        match(p + "reusable after removing only", list, {8});
    }

    // ---------------- searching ----------------
    {
        ListT list;
        fill(list, {10, 20, 30, 20});
        check::equal(p + "index_of first", list.index_of(10), std::size_t{0});
        check::equal(p + "index_of first duplicate", list.index_of(20), std::size_t{1});
        check::equal(p + "index_of last", list.index_of(30), std::size_t{2});
        check::equal(p + "index_of missing", list.index_of(99), ListT::npos);
        check::is_true(p + "contains present", list.contains(30));
        check::is_true(p + "contains absent", !list.contains(0));
    }

    // ---------------- clear ----------------
    {
        ListT list;
        fill(list, {1, 2, 3});
        list.clear();
        match(p + "cleared", list, {});
        check::equal(p + "index_of after clear", list.index_of(1), ListT::npos);

        list.push_back(4);
        list.push_front(3);
        match(p + "reusable after clear", list, {3, 4});

        list.clear();
        list.clear(); // clearing twice must be harmless, not a double free
        match(p + "cleared twice", list, {});
    }

    // ---------------- reverse ----------------
    {
        ListT list;
        fill(list, {1, 2, 3, 4, 5});
        list.reverse();
        match(p + "reversed", list, {5, 4, 3, 2, 1});
        list.reverse();
        match(p + "reversed back", list, {1, 2, 3, 4, 5});
    }

    {
        ListT empty_list;
        empty_list.reverse();
        match(p + "reverse empty", empty_list, {});

        ListT one;
        one.push_back(42);
        one.reverse();
        match(p + "reverse single", one, {42});

        ListT two;
        fill(two, {1, 2});
        two.reverse();
        match(p + "reverse pair", two, {2, 1});
    }

    {
        // reverse has to swap head_ and tail_, not just flip the pointers between
        // them. If it forgets, this is where it shows up.
        ListT list;
        fill(list, {1, 2, 3});
        list.reverse();
        list.push_back(0);
        list.push_front(4);
        match(p + "pushes after reverse", list, {4, 3, 2, 1, 0});
        check::equal(p + "pop_front after reverse", list.pop_front(), 4);
        check::equal(p + "pop_back after reverse", list.pop_back(), 0);
        match(p + "ends trimmed after reverse", list, {3, 2, 1});
    }

    // ---------------- volume ----------------
    {
        ListT list;
        std::vector<int> expected;
        for (int i = 0; i < 1000; ++i) {
            list.push_back(i);
            expected.push_back(i);
        }
        check::equal(p + "bulk push_back size", list.size(), std::size_t{1000});
        check::equal(p + "bulk push_back contents", list.to_vector(), expected);
        check::equal(p + "bulk front", list.front(), 0);
        check::equal(p + "bulk back", list.back(), 999);
    }

    {
        ListT list;
        for (int i = 0; i < 1000; ++i) list.push_front(i);

        bool reversed_ok = true;
        const std::vector<int> values = list.to_vector();
        for (int i = 0; i < 1000; ++i) {
            if (values[static_cast<std::size_t>(i)] != 999 - i) reversed_ok = false;
        }
        check::is_true(p + "bulk push_front reverses input", reversed_ok);

        bool drained_ok = true;
        for (int i = 999; i >= 0; --i) {
            if (list.pop_front() != i) drained_ok = false;
        }
        check::is_true(p + "bulk drain order", drained_ok);
        match(p + "empty after bulk drain", list, {});
    }

    // ---------------- mixed traffic ----------------
    {
        // The most useful case in the file: 2000 pseudo-random operations run against
        // a std::vector<int> in lockstep. Any disagreement about ordering, indexing,
        // or the head/tail pointers surfaces here, in a case no one thought to write
        // by hand. The seed is fixed, so a failure is reproducible.
        std::mt19937 rng(20260824);
        std::uniform_int_distribution<int> op(0, 7);
        std::uniform_int_distribution<int> val(0, 99);

        ListT list;
        std::vector<int> model;
        bool agreed = true;

        for (int step = 0; step < 2000 && agreed; ++step) {
            const std::size_t n = model.size();
            switch (op(rng)) {
            case 0: {
                const int v = val(rng);
                list.push_front(v);
                model.insert(model.begin(), v);
                break;
            }
            case 1: {
                const int v = val(rng);
                list.push_back(v);
                model.push_back(v);
                break;
            }
            case 2:
                if (n > 0) {
                    if (list.pop_front() != model.front()) agreed = false;
                    model.erase(model.begin());
                }
                break;
            case 3:
                if (n > 0) {
                    if (list.pop_back() != model.back()) agreed = false;
                    model.pop_back();
                }
                break;
            case 4: {
                const std::size_t at = std::uniform_int_distribution<std::size_t>(0, n)(rng);
                const int v = val(rng);
                list.insert_at(at, v);
                model.insert(model.begin() + static_cast<std::ptrdiff_t>(at), v);
                break;
            }
            case 5:
                if (n > 0) {
                    const std::size_t at = std::uniform_int_distribution<std::size_t>(0, n - 1)(rng);
                    if (list.remove_at(at) != model[at]) agreed = false;
                    model.erase(model.begin() + static_cast<std::ptrdiff_t>(at));
                }
                break;
            case 6: {
                const int target = val(rng);
                const auto found = std::find(model.begin(), model.end(), target);
                const std::size_t expected_index =
                    found == model.end()
                        ? ListT::npos
                        : static_cast<std::size_t>(found - model.begin());
                if (list.index_of(target) != expected_index) agreed = false;
                if (list.remove(target) != (found != model.end())) agreed = false;
                if (found != model.end()) model.erase(found);
                break;
            }
            case 7:
                list.reverse();
                std::reverse(model.begin(), model.end());
                break;
            }

            if (list.size() != model.size()) agreed = false;
        }

        check::is_true(p + "mixed traffic agrees with std::vector", agreed);
        match(p + "final state after mixed traffic", list, model);
    }
}

} // namespace contract
