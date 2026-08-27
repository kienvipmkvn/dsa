// Every behaviour all three stacks must share, written once.
//
// array-stack.test.cpp, linked-stack.test.cpp and min-stack.test.cpp each call
// contract::run<TheStack>(...) and get the whole suite. C# needed an interface
// (IStack) before its test base could say "any stack"; a function template needs
// nothing -- it just uses the members it uses, and fails to compile if the type does
// not have them.
//
// The `match` callback is the second half of the trick: the min-stack test passes one
// that also checks min(), so every case below doubles as a check that the running
// minimum was maintained -- with no duplicated cases. Same shape as
// linked-list-contract.hpp in the previous chapter.
//
// Not a catalogue item and never compiled on its own; it is included by the three
// .test.cpp files.
#pragma once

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

/// Checks the stack holds exactly `expected` -- bottom first -- through every read
/// path there is: size, empty, to_vector, top.
template <typename StackT>
inline void forward_match(const std::string &label, StackT &stack, const std::vector<int> &expected) {
    check::equal(label + " size", stack.size(), expected.size());
    check::equal(label + " empty", stack.empty(), expected.empty());
    check::equal(label + " to_vector", stack.to_vector(), expected);

    if (expected.empty()) {
        throws_out_of_range(label + " top on empty", [&stack]() { stack.top(); });
    } else {
        // The top is the LAST element of `expected`, not the first.
        check::equal(label + " top", stack.top(), expected.back());
    }
}

/// Fills `stack` with `values` using push, so the last one ends up on top.
template <typename StackT>
inline void fill(StackT &stack, const std::vector<int> &values) {
    for (int value : values) stack.push(value);
}

/// The shared suite. `match(label, stack, expected)` is how each case checks the
/// contents -- pass contract::forward_match for a plain stack, or something stricter
/// for one that tracks more.
template <typename StackT, typename MatchFn>
inline void run(const std::string &prefix, MatchFn match) {
    const std::string p = prefix + ": ";

    // ---------------- empty stack ----------------
    {
        StackT stack;
        match(p + "fresh", stack, {});
        check::is_true(p + "fresh contains", !stack.contains(1));
    }

    {
        StackT stack;
        throws_out_of_range(p + "pop on empty", [&stack]() { stack.pop(); });
        throws_out_of_range(p + "top on empty", [&stack]() { stack.top(); });
    }

    {
        // The top pointer -- or the size counter -- has to end up back exactly where
        // it started, not merely near enough.
        StackT stack;
        fill(stack, {1, 2, 3});
        stack.pop();
        stack.pop();
        stack.pop();
        match(p + "drained", stack, {});
        throws_out_of_range(p + "pop after drain", [&stack]() { stack.pop(); });
        throws_out_of_range(p + "top after drain", [&stack]() { stack.top(); });
    }

    // ---------------- push and top ----------------
    {
        StackT stack;
        stack.push(10);
        match(p + "push 1", stack, {10});
        stack.push(20);
        match(p + "push 2", stack, {10, 20});
        stack.push(30);
        match(p + "push 3", stack, {10, 20, 30});
    }

    {
        StackT stack;
        fill(stack, {1, 2, 3});
        check::equal(p + "top is not destructive (1)", stack.top(), 3);
        check::equal(p + "top is not destructive (2)", stack.top(), 3);
        match(p + "unchanged by top", stack, {1, 2, 3});
    }

    {
        // A stack is not a set. Three 7s are three elements -- and this is also the
        // case a min stack is most likely to get wrong.
        StackT stack;
        fill(stack, {7, 7, 7});
        match(p + "duplicates", stack, {7, 7, 7});
        check::equal(p + "pop one duplicate", stack.pop(), 7);
        match(p + "duplicates after pop", stack, {7, 7});
        check::is_true(p + "duplicate still present", stack.contains(7));
    }

    // ---------------- pop order: the point of the structure ----------------
    {
        StackT stack;
        fill(stack, {1, 2, 3});

        check::equal(p + "pop 3rd", stack.pop(), 3);
        match(p + "after pop 3", stack, {1, 2});

        check::equal(p + "pop 2nd", stack.pop(), 2);
        match(p + "after pop 2", stack, {1});

        check::equal(p + "pop 1st", stack.pop(), 1);
        match(p + "after pop 1", stack, {});
    }

    {
        // Pushing to a fixed depth and popping straight back down is the pattern that
        // catches an off-by-one in whichever direction the top moves.
        StackT stack;
        stack.push(1);
        stack.push(2);
        check::equal(p + "interleave pop a", stack.pop(), 2);
        match(p + "interleave a", stack, {1});

        stack.push(3);
        match(p + "interleave b", stack, {1, 3});

        stack.push(4);
        check::equal(p + "interleave pop b", stack.pop(), 4);
        check::equal(p + "interleave pop c", stack.pop(), 3);
        match(p + "interleave c", stack, {1});
    }

    {
        StackT stack;
        fill(stack, {1, 2, 3});
        stack.pop();
        stack.pop();
        stack.pop();
        match(p + "emptied", stack, {});

        stack.push(9);
        match(p + "refilled 1", stack, {9});
        stack.push(8);
        match(p + "refilled 2", stack, {9, 8});
        check::equal(p + "refilled pop", stack.pop(), 8);
        match(p + "refilled 3", stack, {9});
    }

    // ---------------- to_vector ordering ----------------
    {
        // Documented on each implementation, and worth one dedicated case rather than
        // only being implied by `match`: index 0 is the oldest element, the last entry
        // is what top() returns.
        //
        // There is no "does it alias the buffer?" case here, unlike the C# suite --
        // to_vector returns a std::vector by value, so a copy is the only thing it
        // can return. The C# version hands back an int[], which is a reference, and
        // handing out the internal one is a real mistake to make there.
        StackT stack;
        fill(stack, {10, 20, 30});
        check::equal(p + "to_vector is bottom first", stack.to_vector(), std::vector<int>({10, 20, 30}));
        check::equal(p + "last entry is the top", stack.to_vector().back(), stack.top());
    }

    // ---------------- contains and clear ----------------
    {
        StackT stack;
        fill(stack, {10, 20, 30});
        check::is_true(p + "contains bottom", stack.contains(10));
        check::is_true(p + "contains middle", stack.contains(20));
        check::is_true(p + "contains top", stack.contains(30));
        check::is_true(p + "does not contain absent", !stack.contains(0));
    }

    {
        // On an array-backed stack the popped value is still sitting in the buffer.
        // contains has to scan the live range only, or it reports elements that were
        // removed long ago.
        StackT stack;
        fill(stack, {1, 2, 3});
        stack.pop();
        check::is_true(p + "popped value is gone", !stack.contains(3));
        check::is_true(p + "surviving value is not", stack.contains(2));
        match(p + "after popping the top", stack, {1, 2});
    }

    {
        StackT stack;
        fill(stack, {1, 2, 3});
        stack.clear();
        match(p + "cleared", stack, {});
        check::is_true(p + "cleared contains", !stack.contains(2));
        throws_out_of_range(p + "pop after clear", [&stack]() { stack.pop(); });

        stack.push(4);
        stack.push(5);
        match(p + "reused after clear", stack, {4, 5});
        check::equal(p + "pop after reuse", stack.pop(), 5);
    }

    {
        StackT stack;
        stack.clear();
        match(p + "clear on empty", stack, {});
    }

    // ---------------- volume ----------------
    {
        StackT stack;
        for (int i = 0; i < 1000; ++i) stack.push(i);

        check::equal(p + "bulk size", stack.size(), std::size_t{1000});
        check::equal(p + "bulk top", stack.top(), 999);

        bool in_order = true;
        const std::vector<int> contents = stack.to_vector();
        for (int i = 0; i < 1000; ++i) {
            if (contents[static_cast<std::size_t>(i)] != i) in_order = false;
        }
        check::is_true(p + "bulk to_vector is bottom first", in_order);

        bool drained_in_order = true;
        for (int i = 999; i >= 0; --i) {
            if (stack.pop() != i) drained_in_order = false;
        }
        check::is_true(p + "bulk drains in reverse", drained_in_order);
        match(p + "after bulk drain", stack, {});
    }

    // ---------------- mixed traffic ----------------
    {
        // The most useful case in the file: 2000 pseudo-random operations run against
        // a std::vector in lockstep. Any disagreement about ordering, the top, or --
        // through the min-stack's stricter `match` -- the running minimum, surfaces
        // here in a case no one thought to write by hand. The seed is fixed, so a
        // failure is reproducible.
        //
        // The value range is deliberately narrow (0..19) so duplicates, and repeated
        // minimums in particular, come up constantly.
        std::mt19937 rng(20260826);
        std::uniform_int_distribution<int> op(0, 5);
        std::uniform_int_distribution<int> val(0, 19);

        StackT stack;
        std::vector<int> model;
        bool agreed = true;

        for (int step = 0; step < 2000 && agreed; ++step) {
            switch (op(rng)) {
            case 0:
            case 1:
            case 2: {
                const int v = val(rng);
                stack.push(v);
                model.push_back(v);
                break;
            }
            case 3:
                if (!model.empty()) {
                    if (stack.pop() != model.back()) agreed = false;
                    model.pop_back();
                }
                break;
            case 4:
                if (!model.empty()) {
                    if (stack.top() != model.back()) agreed = false;
                }
                break;
            case 5:
                if (model.size() > 40) {
                    stack.clear();
                    model.clear();
                }
                break;
            }

            if (stack.size() != model.size()) agreed = false;
        }

        check::is_true(p + "mixed traffic agrees with std::vector", agreed);
        match(p + "final state after mixed traffic", stack, model);
    }
}

} // namespace contract
