// Every behaviour both heaps must share, written once.
//
// binary-heap.test.cpp calls contract::run<dsa::MinHeap>(...) and then
// contract::run<dsa::MaxHeap>(...), and gets the whole suite twice -- the second time
// checking the opposite invariant, because `compare` is the only thing this file
// knows about the ordering and the second call passes the reverse of it.
//
// C# needed an abstract base class before its test base could say "any heap"; a
// function template needs nothing. It just uses the members it uses, and fails to
// compile if the type does not have them. Note that MinHeap and MaxHeap are not
// related by inheritance at all over here -- they are two unrelated stamped-out
// classes -- and the suite does not care, which is the practical difference between
// generics and templates showing up for the third chapter running.
//
// The assertion that makes this suite worth having is is_valid_heap: after **every**
// operation below it walks the level-order vector and checks that each parent
// precedes both of its children. That invariant is invisible from top() and size(),
// and a broken sift_down will survive a suite that only looks at what pop returns --
// right up until the one element left in the wrong place reaches the top, thousands
// of operations later and in a completely different case.
//
// Nothing here assumes to_vector is sorted, because a heap does not promise that.
// Contents are compared as multisets, with both sides sorted first, so the only
// ordering claims in the file are the ones the structure actually makes: the root is
// the extreme, and pop drains in order.
//
// Not a catalogue item and never compiled on its own; it is included by
// binary-heap.test.cpp.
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

/// `values` in the order pop will hand them back.
template <typename CompareFn>
inline std::vector<int> in_pop_order(std::vector<int> values, CompareFn compare) {
    std::stable_sort(values.begin(), values.end(),
                     [&compare](int a, int b) { return compare(a, b) < 0; });
    return values;
}

/// Whether `level_order` satisfies the one rule the structure has: every parent
/// precedes both of its children. Non-strict on purpose -- equal values are a legal
/// parent and child, and a check that insisted otherwise would reject correct heaps
/// full of duplicates.
template <typename CompareFn>
inline bool is_valid_heap(const std::vector<int> &level_order, CompareFn compare) {
    for (std::size_t i = 1; i < level_order.size(); ++i) {
        const std::size_t parent = (i - 1) / 2;
        if (compare(level_order[parent], level_order[i]) > 0) return false;
    }
    return true;
}

/// Checks the heap holds exactly `expected` as a multiset -- in any arrangement --
/// and that the arrangement it chose is a valid heap. Every read path there is:
/// size, empty, to_vector, top, plus the parent-child walk.
template <typename HeapT, typename CompareFn>
inline void heap_match(const std::string &label, HeapT &heap, std::vector<int> expected,
                       CompareFn compare) {
    check::equal(label + " size", heap.size(), expected.size());
    check::equal(label + " empty", heap.empty(), expected.empty());

    std::vector<int> contents = heap.to_vector();
    check::equal(label + " to_vector length", contents.size(), expected.size());

    // Multiset equality: same values, same number of each, any order. Sorting both
    // sides is how the suite refuses to depend on an order the heap never promised.
    std::vector<int> actual_sorted = contents;
    std::sort(actual_sorted.begin(), actual_sorted.end());
    std::vector<int> expected_sorted = expected;
    std::sort(expected_sorted.begin(), expected_sorted.end());
    check::equal(label + " contents", actual_sorted, expected_sorted);

    check::is_true(label + " heap property", is_valid_heap(contents, compare));

    if (expected.empty()) {
        throws_out_of_range(label + " top on empty", [&heap]() { heap.top(); });
    } else {
        // The root is the extreme -- and this is a claim about the *contents*,
        // computed independently of the heap, not merely "whatever is in slot 0".
        check::equal(label + " top", heap.top(), in_pop_order(expected, compare).front());
    }
}

template <typename HeapT>
inline void fill(HeapT &heap, const std::vector<int> &values) {
    for (int value : values) heap.push(value);
}

/// Drains the heap and returns everything it gave back, in that order.
template <typename HeapT>
inline std::vector<int> drain(HeapT &heap) {
    std::vector<int> drained;
    drained.reserve(heap.size());
    while (!heap.empty()) drained.push_back(heap.pop());
    return drained;
}

/// The shared suite. `match(label, heap, expected)` is how each case checks the
/// contents, and `compare(a, b)` is negative when a pops before b -- the two are the
/// only things this file knows about which way up the heap goes.
template <typename HeapT, typename MatchFn, typename CompareFn>
inline void run(const std::string &prefix, MatchFn match, CompareFn compare) {
    const std::string p = prefix + ": ";
    const auto ordered = [&compare](std::vector<int> values) {
        return in_pop_order(std::move(values), compare);
    };

    // ---------------- empty heap ----------------
    {
        HeapT heap;
        match(p + "fresh", heap, {});
        check::is_true(p + "fresh contains", !heap.contains(1));
    }

    {
        HeapT heap;
        throws_out_of_range(p + "pop on empty", [&heap]() { heap.pop(); });
        throws_out_of_range(p + "top on empty", [&heap]() { heap.top(); });
    }

    {
        // The size has to come all the way back to a genuinely empty state, not
        // merely to something that looks empty from one accessor.
        HeapT heap;
        fill(heap, {3, 1, 2});
        heap.pop();
        heap.pop();
        heap.pop();
        match(p + "drained", heap, {});
        throws_out_of_range(p + "pop after drain", [&heap]() { heap.pop(); });
        throws_out_of_range(p + "top after drain", [&heap]() { heap.top(); });
    }

    // ---------------- push ----------------
    {
        // Six values chosen so that both a new extreme and a value that belongs at
        // the bottom arrive at least once, and so that sift_up has to travel more
        // than one level. `match` audits the tree after each one.
        HeapT heap;
        heap.push(5);
        match(p + "push 1", heap, {5});
        heap.push(3);
        match(p + "push 2", heap, {5, 3});
        heap.push(9);
        match(p + "push 3", heap, {5, 3, 9});
        heap.push(1);
        match(p + "push 4", heap, {5, 3, 9, 1});
        heap.push(7);
        match(p + "push 5", heap, {5, 3, 9, 1, 7});
        heap.push(2);
        match(p + "push 6", heap, {5, 3, 9, 1, 7, 2});
    }

    {
        // Half of this pair is the worst case for sift_up -- every arrival is a new
        // extreme and travels the whole height of the tree -- and the other half is
        // the case where sift_up must do nothing at all. Which half is which depends
        // on the ordering, which is exactly why both belong in the shared suite.
        std::vector<int> values;
        for (int i = 1; i <= 15; ++i) values.push_back(i);

        HeapT ascending;
        bool ok = true;
        for (int i = 1; i <= 15; ++i) {
            ascending.push(i);
            if (ascending.size() != static_cast<std::size_t>(i)) ok = false;
            if (!is_valid_heap(ascending.to_vector(), compare)) ok = false;
        }
        check::is_true(p + "ascending pushes stay valid", ok);
        check::equal(p + "ascending drains in order", drain(ascending), ordered(values));

        HeapT descending;
        ok = true;
        for (int i = 15; i >= 1; --i) {
            descending.push(i);
            if (descending.size() != static_cast<std::size_t>(16 - i)) ok = false;
            if (!is_valid_heap(descending.to_vector(), compare)) ok = false;
        }
        check::is_true(p + "descending pushes stay valid", ok);
        check::equal(p + "descending drains in order", drain(descending), ordered(values));
    }

    {
        // A heap is not a set. Three 7s are three elements, and popping one leaves two.
        HeapT heap;
        fill(heap, {7, 7, 7});
        match(p + "duplicates", heap, {7, 7, 7});
        check::equal(p + "pop one duplicate", heap.pop(), 7);
        match(p + "duplicates after pop", heap, {7, 7});
        check::is_true(p + "duplicate still present", heap.contains(7));
    }

    {
        // The <= trap, isolated. Every parent equals every child here, so a
        // comparison written with a strict < declares the whole tree broken: sift_up
        // swaps at every level on the way in, and at index 0 it compares slot 0 with
        // itself and swaps that too. The contents survive -- which is why this needs
        // the structural walk to catch it and not just a drain.
        HeapT heap;
        bool ok = true;
        for (int i = 0; i < 20; ++i) {
            heap.push(4);
            if (!is_valid_heap(heap.to_vector(), compare)) ok = false;
        }
        check::is_true(p + "twenty identical values stay a valid heap", ok);
        check::equal(p + "identical size", heap.size(), std::size_t{20});
        check::equal(p + "identical top", heap.top(), 4);

        ok = true;
        for (int i = 20; i > 0; --i) {
            if (heap.size() != static_cast<std::size_t>(i)) ok = false;
            if (heap.pop() != 4) ok = false;
        }
        check::is_true(p + "identical values all come back", ok);
        match(p + "after the identical drain", heap, {});
    }

    // ---------------- top ----------------
    {
        HeapT heap;
        fill(heap, {4, 8, 2});
        const int expected = ordered({4, 8, 2}).front();
        check::equal(p + "top is not destructive (1)", heap.top(), expected);
        check::equal(p + "top is not destructive (2)", heap.top(), expected);
        match(p + "unchanged by top", heap, {4, 8, 2});
    }

    {
        // Push a run of values one at a time and re-derive the answer from scratch
        // after each. A heap that only fixes the root when the root is popped passes
        // the drain cases and fails here on the push that should have displaced it.
        const std::vector<int> values = {50, 20, 80, 10, 90, 30, 5, 95, 40};
        HeapT heap;
        std::vector<int> seen;
        bool ok = true;

        for (int value : values) {
            heap.push(value);
            seen.push_back(value);
            if (heap.top() != ordered(seen).front()) ok = false;
        }
        check::is_true(p + "top tracks the extreme as elements arrive", ok);
    }

    // ---------------- pop: the point of the structure ----------------
    {
        const std::vector<int> values = {5, 3, 9, 1, 7, 2, 8, 6, 4};
        HeapT heap;
        fill(heap, values);

        const std::vector<int> expected = ordered(values);
        bool ok = true;
        for (std::size_t i = 0; i < expected.size(); ++i) {
            if (heap.pop() != expected[i]) ok = false;
            const std::vector<int> remaining(expected.begin() + static_cast<long>(i) + 1,
                                             expected.end());
            if (!is_valid_heap(heap.to_vector(), compare)) ok = false;
            if (heap.size() != remaining.size()) ok = false;
        }
        check::is_true(p + "pop returns everything in order", ok);
        match(p + "after the full drain", heap, {});
    }

    {
        // The two sizes where "move the last element to the root" degenerates -- with
        // one element it copies slot 0 onto itself, with two the sift has a left
        // child and no right child. Both are where an off-by-one in sift_down's
        // bounds tests shows up first.
        HeapT one;
        one.push(42);
        check::equal(p + "pop from a one-element heap", one.pop(), 42);
        match(p + "one-element heap after pop", one, {});

        HeapT two;
        fill(two, {10, 20});
        const std::vector<int> order = ordered({10, 20});
        check::equal(p + "pop from a two-element heap", two.pop(), order[0]);
        match(p + "two-element heap after one pop", two, {order[1]});
        check::equal(p + "pop the second", two.pop(), order[1]);
        match(p + "two-element heap after two pops", two, {});
    }

    {
        // The case that catches sifting before shrinking. If sift_down runs while the
        // vector still holds the element that was just copied out of the last slot,
        // the popped value is compared against, swapped with, and quietly reinstated
        // -- so the heap ends up with the value it just handed back still inside it.
        HeapT heap;
        fill(heap, {3, 1, 2});
        heap.pop();
        heap.pop();
        heap.pop();
        match(p + "emptied", heap, {});
        check::is_true(p + "popped 1 is gone", !heap.contains(1));
        check::is_true(p + "popped 2 is gone", !heap.contains(2));
        check::is_true(p + "popped 3 is gone", !heap.contains(3));

        heap.push(9);
        match(p + "refilled after drain", heap, {9});
        heap.push(8);
        match(p + "refilled twice", heap, {9, 8});
        check::equal(p + "refilled drains in order", drain(heap), ordered({9, 8}));
    }

    {
        // The same idea at eight increasing depths, because a stale size or a
        // mis-reset index sometimes survives one round trip and not the next.
        HeapT heap;
        bool ok = true;
        for (int round = 1; round <= 8; ++round) {
            std::vector<int> pushed;
            for (int i = 0; i < round; ++i) {
                const int value = (round * 7 + i * 13) % 20;
                pushed.push_back(value);
                heap.push(value);
            }
            if (heap.size() != static_cast<std::size_t>(round)) ok = false;
            if (!is_valid_heap(heap.to_vector(), compare)) ok = false;
            if (drain(heap) != ordered(pushed)) ok = false;
            if (!heap.empty()) ok = false;
        }
        check::is_true(p + "drain and refill at eight depths", ok);
        match(p + "after the rounds", heap, {});
    }

    // ---------------- to_vector ----------------
    {
        // Documented on binary-heap.hpp and worth one dedicated case: index 0 is the
        // root, which is what top returns and what pop will hand back next. Nothing
        // is claimed about index 1 onwards beyond the heap property, and this case
        // deliberately claims none.
        //
        // There is no "does it alias the buffer?" case here, unlike the C# suite --
        // to_vector returns a std::vector by value, so a copy is the only thing it
        // can return.
        HeapT heap;
        fill(heap, {5, 3, 9, 1, 7});
        const std::vector<int> contents = heap.to_vector();
        check::equal(p + "to_vector length", contents.size(), std::size_t{5});
        check::equal(p + "to_vector starts at the root", contents.front(), heap.top());
        check::is_true(p + "to_vector is a valid heap", is_valid_heap(contents, compare));
    }

    {
        // Push ten, pop six. A to_vector that reports anything other than the four
        // live elements is reading past the size it should be respecting.
        HeapT heap;
        fill(heap, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
        for (int i = 0; i < 6; ++i) heap.pop();
        check::equal(p + "to_vector after six pops", heap.to_vector().size(), std::size_t{4});
        check::equal(p + "size after six pops", heap.size(), std::size_t{4});
    }

    // ---------------- contains and clear ----------------
    {
        HeapT heap;
        fill(heap, {50, 20, 80, 10, 90, 30});
        bool ok = true;
        for (int value : {50, 20, 80, 10, 90, 30}) {
            if (!heap.contains(value)) ok = false;
        }
        check::is_true(p + "contains finds every element", ok);
        check::is_true(p + "does not contain absent", !heap.contains(60));
    }

    {
        // A search that descends like a binary search tree -- comparing and then
        // taking one branch -- finds the root and misses most of the rest. Siblings
        // are unordered in a heap, so there is no branch to skip. This pushes enough
        // values that some land in subtrees such a search would never enter.
        HeapT heap;
        for (int i = 0; i < 64; ++i) heap.push(i * 3);

        bool ok = true;
        for (int i = 0; i < 64; ++i) {
            if (!heap.contains(i * 3)) ok = false;
        }
        check::is_true(p + "contains finds values off the root path", ok);
        check::is_true(p + "contains rejects a near miss", !heap.contains(1));
        check::is_true(p + "contains rejects one past the end", !heap.contains(64 * 3));
    }

    {
        HeapT heap;
        fill(heap, {1, 2, 3});
        const int first = heap.pop();
        check::is_true(p + "popped value is gone", !heap.contains(first));
        std::vector<int> remaining = ordered({1, 2, 3});
        remaining.erase(remaining.begin());
        match(p + "after popping the root", heap, remaining);
    }

    {
        HeapT heap;
        fill(heap, {5, 3, 9, 1});
        heap.clear();
        match(p + "cleared", heap, {});
        check::is_true(p + "cleared contains", !heap.contains(3));
        throws_out_of_range(p + "pop after clear", [&heap]() { heap.pop(); });

        heap.push(4);
        heap.push(2);
        match(p + "reused after clear", heap, {4, 2});
        check::equal(p + "drains after reuse", drain(heap), ordered({4, 2}));
    }

    {
        HeapT heap;
        heap.clear();
        match(p + "clear on empty", heap, {});
    }

    // ---------------- build_from ----------------
    {
        // Deliberately hostile input: the reverse of the order a min-heap wants, so
        // every internal node has to move. A build_from that loops upwards from 0
        // instead of downwards from the last parent leaves a vector that is not a
        // heap, and the structural walk is what says so -- the drain alone would very
        // nearly pass.
        const std::vector<int> values = {9, 8, 7, 6, 5, 4, 3, 2, 1};
        HeapT heap;
        heap.build_from(values);
        match(p + "build_from hostile input", heap, values);
        check::equal(p + "build_from drains in order", drain(heap), ordered(values));
    }

    {
        // Two different algorithms -- n sift-downs from the middle versus n sift-ups
        // from the end -- and they may legitimately produce different arrangements.
        // What they may not differ on is the multiset, the root, or the drain order.
        const std::vector<int> values = {15, 3, 42, 8, 23, 4, 16, 15, 0, 99, 7};

        HeapT built;
        built.build_from(values);
        HeapT pushed;
        fill(pushed, values);

        match(p + "build_from agrees on contents", built, values);
        check::equal(p + "build_from agrees on the root", built.top(), pushed.top());
        check::equal(p + "build_from agrees on the drain", drain(built), drain(pushed));
    }

    {
        // "Discards the current contents" means discards, not merges.
        HeapT heap;
        fill(heap, {100, 200, 300, 400, 500});
        heap.build_from({1, 2, 3});
        match(p + "build_from replaces", heap, {1, 2, 3});
        check::is_true(p + "build_from dropped the old contents", !heap.contains(100));
    }

    {
        // (size / 2) - 1 is where an unsigned index goes wrong: for zero and one
        // element it wraps to SIZE_MAX rather than becoming -1. A loop written as
        // `for (std::size_t i = size / 2 - 1; i >= 0; --i)` never terminates for any
        // input at all and indexes far out of bounds for these two.
        HeapT heap;
        fill(heap, {1, 2, 3});

        heap.build_from({});
        match(p + "build_from empty", heap, {});
        throws_out_of_range(p + "pop after build_from empty", [&heap]() { heap.pop(); });

        heap.build_from({42});
        match(p + "build_from one element", heap, {42});
        check::equal(p + "build_from one element top", heap.top(), 42);

        heap.build_from({2, 1});
        match(p + "build_from two elements", heap, {2, 1});
        check::equal(p + "build_from two elements drain", drain(heap), ordered({2, 1}));
    }

    {
        const std::vector<int> values = {4, 4, 4, 1, 4, 4, 4};
        HeapT heap;
        heap.build_from(values);
        match(p + "build_from with duplicates", heap, values);
        check::equal(p + "build_from duplicates drain", drain(heap), ordered(values));
    }

    {
        // build_from takes a const reference and must copy out of it. Keeping a
        // reference or a view would make the heap change under the caller's feet --
        // and this is C++, so it would be a dangling one the moment the caller's
        // vector went out of scope.
        std::vector<int> values = {5, 4, 3, 2, 1};
        HeapT heap;
        heap.build_from(values);
        values[0] = 999;
        check::is_true(p + "build_from copied its input", !heap.contains(999));
        match(p + "build_from unaffected by the caller", heap, {5, 4, 3, 2, 1});
    }

    // ---------------- volume ----------------
    {
        // Ten thousand pseudo-shuffled values in, ten thousand ordered values out --
        // which is heap sort, and is chapter 11 arriving early. Also a check that
        // nothing here is accidentally quadratic: 10000 pushes at O(log n) is about
        // 130000 comparisons, and at O(n) it is fifty million.
        const int n = 10000;
        HeapT heap;
        std::vector<int> expected;
        expected.reserve(n);

        for (int i = 0; i < n; ++i) {
            const int value = (i * 7919) % n;
            expected.push_back(value);
            heap.push(value);
        }

        check::equal(p + "bulk size", heap.size(), static_cast<std::size_t>(n));
        check::is_true(p + "bulk is a valid heap", is_valid_heap(heap.to_vector(), compare));
        check::equal(p + "bulk drains in order", drain(heap), ordered(expected));
    }

    {
        // Ascending and descending are the two worst cases for the two sift
        // directions, and one of them is the worst case for this heap whichever way
        // round it is. Nothing here is quadratic in either direction if sift_up stops
        // as soon as the parent precedes -- and if it does not, this is where the
        // suite starts taking noticeable time.
        const int n = 10000;

        HeapT ascending;
        for (int i = 0; i < n; ++i) ascending.push(i);
        check::is_true(p + "ascending at volume is a valid heap",
                       is_valid_heap(ascending.to_vector(), compare));

        HeapT descending;
        for (int i = n - 1; i >= 0; --i) descending.push(i);
        check::is_true(p + "descending at volume is a valid heap",
                       is_valid_heap(descending.to_vector(), compare));

        check::equal(p + "both orders drain identically", drain(ascending), drain(descending));
    }

    {
        const int n = 10000;
        std::vector<int> values;
        values.reserve(n);
        for (int i = 0; i < n; ++i) values.push_back((i * 6151) % n);

        HeapT heap;
        heap.build_from(values);
        check::equal(p + "build_from at volume size", heap.size(), static_cast<std::size_t>(n));
        check::is_true(p + "build_from at volume is a valid heap",
                       is_valid_heap(heap.to_vector(), compare));
        check::equal(p + "build_from at volume drains in order", drain(heap), ordered(values));
    }

    // ---------------- mixed traffic ----------------
    {
        // The most useful case in the file: 2000 pseudo-random operations against a
        // plain std::vector in lockstep, with the structural walk firing after every
        // one of them. Any disagreement about which element is next, any duplicate
        // mishandled, any sift that leaves the tree subtly wrong, surfaces here in a
        // case nobody thought to write by hand. The seed is fixed, so a failure is
        // reproducible.
        //
        // The value range is deliberately narrow (0..19) so duplicates and repeated
        // extremes come up constantly, and push outweighs pop so the heap spends its
        // time at a real depth rather than hovering around empty.
        //
        // The model finds its own extreme by sorting, which is the O(n log n) work
        // this whole chapter exists to avoid doing per query. That is fine: a model
        // only has to be obviously correct.
        std::mt19937 rng(20260828);
        std::uniform_int_distribution<int> op(0, 6);
        std::uniform_int_distribution<int> val(0, 19);

        HeapT heap;
        std::vector<int> model;
        bool agreed = true;

        for (int step = 0; step < 2000 && agreed; ++step) {
            switch (op(rng)) {
            case 0:
            case 1:
            case 2: {
                const int v = val(rng);
                heap.push(v);
                model.push_back(v);
                break;
            }
            case 3:
                if (!model.empty()) {
                    const int expected = ordered(model).front();
                    if (heap.pop() != expected) agreed = false;
                    model.erase(std::find(model.begin(), model.end(), expected));
                }
                break;
            case 4:
                if (!model.empty()) {
                    if (heap.top() != ordered(model).front()) agreed = false;
                }
                break;
            case 5:
                if (model.size() > 40) {
                    heap.clear();
                    model.clear();
                }
                break;
            case 6:
                if (model.size() > 8) {
                    // Rebuild from what is already there. Legal at any moment, and it
                    // drops build_from into the middle of a live sequence rather than
                    // only ever exercising it on a fresh object.
                    heap.build_from(model);
                }
                break;
            }

            if (heap.size() != model.size()) agreed = false;
            if (!is_valid_heap(heap.to_vector(), compare)) agreed = false;
        }

        check::is_true(p + "mixed traffic agrees with the model", agreed);
        match(p + "final state after mixed traffic", heap, model);
        check::equal(p + "final drain after mixed traffic", drain(heap), ordered(model));
    }
}

} // namespace contract
