#include "min-stack.hpp"
#include "stack-contract.hpp"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// The same shared suite the other two stacks run, but with a stricter `match`: this
// one checks min() as well. That single lambda is what makes every inherited case --
// the interleaved pushes, the drain-and-refill, the 2000-step random run -- double as
// a check that the running minimum was maintained, which is the bug this structure is
// prone to and the one a plain LIFO suite can never see.
//
// MinStack is built out of two ArrayStacks, so this file passes only once
// array-stack.hpp is finished. Do that one first.
int main() {
    try {
        contract::run<dsa::MinStack>(
            "min",
            [](const std::string &label, dsa::MinStack &stack, const std::vector<int> &expected) {
                contract::forward_match(label, stack, expected);

                if (expected.empty()) {
                    contract::throws_out_of_range(label + " min on empty",
                                                  [&stack]() { stack.min(); });
                } else {
                    const int smallest = *std::min_element(expected.begin(), expected.end());
                    check::equal(label + " min", stack.min(), smallest);
                }
            });

        {
            dsa::MinStack stack;

            stack.push(5);
            check::equal("min: first push sets the minimum", stack.min(), 5);

            stack.push(9); // bigger: minimum unchanged
            check::equal("min: bigger value leaves it alone", stack.min(), 5);

            stack.push(3); // smaller: new minimum
            check::equal("min: smaller value replaces it", stack.min(), 3);

            stack.push(4); // bigger than the minimum, smaller than nothing that matters
            check::equal("min: only the minimum matters", stack.min(), 3);
            check::equal("min: top is unaffected by all this", stack.top(), 4);
        }

        {
            // The reason one field cannot do this job. Popping the 3 has to bring back
            // 5, which nothing in the stack itself records -- only the parallel
            // minimums do.
            dsa::MinStack stack;
            stack.push(5);
            stack.push(3);
            check::equal("min: before the pop", stack.min(), 3);

            check::equal("min: pop returns the top", stack.pop(), 3);
            check::equal("min: older minimum came back", stack.min(), 5);

            check::equal("min: pop the last one", stack.pop(), 5);
            contract::throws_out_of_range("min: min on drained", [&stack]() { stack.min(); });
        }

        {
            // The case that breaks the space-optimised variant when it uses < instead
            // of <=: the minimum appears three times, and popping one of them must not
            // retire the record the other two still depend on.
            dsa::MinStack stack;
            contract::fill(stack, {2, 5, 2, 7, 2});
            check::equal("min: with duplicates", stack.min(), 2);

            check::equal("min: pop a duplicate minimum", stack.pop(), 2);
            check::equal("min: still 2 (the middle one)", stack.min(), 2);

            check::equal("min: pop the 7", stack.pop(), 7);
            check::equal("min: pop another duplicate", stack.pop(), 2);
            check::equal("min: still 2 (the bottom one)", stack.min(), 2);

            check::equal("min: pop the 5", stack.pop(), 5);
            check::equal("min: last 2 remains", stack.min(), 2);
        }

        {
            // Every push is a new minimum, so the minimums stack is strictly
            // decreasing and every pop moves the answer.
            dsa::MinStack stack;
            bool ok = true;
            for (int i = 10; i >= 1; --i) {
                stack.push(i);
                if (stack.min() != i) ok = false;
            }
            check::is_true("min: descending run tracks every push", ok);

            for (int i = 1; i <= 10; ++i) {
                if (stack.min() != i) ok = false;
                if (stack.pop() != i) ok = false;
            }
            check::is_true("min: descending run unwinds correctly", ok);
        }

        {
            // The mirror image: nothing after the first push changes the answer, which
            // is exactly the shape that makes the parallel stack look wasteful -- the
            // same number recorded ten times over.
            dsa::MinStack stack;
            bool ok = true;
            for (int i = 1; i <= 10; ++i) {
                stack.push(i);
                if (stack.min() != 1) ok = false;
            }
            for (int i = 10; i >= 1; --i) {
                if (stack.min() != 1) ok = false;
                if (stack.pop() != i) ok = false;
            }
            check::is_true("min: ascending run holds the first value", ok);
        }

        {
            // INT_MIN is worth a case on its own: an implementation that seeds its
            // running minimum with a sentinel rather than with the first pushed value
            // tends to pick INT_MAX and then get this exactly wrong.
            dsa::MinStack stack;
            stack.push(0);
            check::equal("min: zero", stack.min(), 0);

            stack.push(-5);
            check::equal("min: negative", stack.min(), -5);

            stack.push(INT_MIN);
            check::equal("min: INT_MIN", stack.min(), INT_MIN);

            stack.push(INT_MAX);
            check::equal("min: INT_MAX does not disturb it", stack.min(), INT_MIN);

            check::equal("min: pop INT_MAX", stack.pop(), INT_MAX);
            check::equal("min: pop INT_MIN", stack.pop(), INT_MIN);
            check::equal("min: back to the negative", stack.min(), -5);
        }

        {
            // Clearing the values but not the minimums leaves a MinStack that reports
            // size 0 and still answers min() -- and worse, the next push compares
            // against a minimum from the previous life and records a number that is
            // not in the stack at all.
            dsa::MinStack stack;
            stack.push(1);
            stack.push(2);
            check::equal("min: before clear", stack.min(), 1);

            stack.clear();
            contract::throws_out_of_range("min: min after clear", [&stack]() { stack.min(); });

            stack.push(9);
            check::equal("min: 9, not the 1 from before", stack.min(), 9);
        }

        {
            // The contract's `match` already checks min on every shared case. This one
            // goes the other way: it drives long random runs and compares against the
            // honest O(n) answer -- rescan the whole model for its smallest -- after
            // every single operation, which is the definition min() is supposed to be
            // a fast shortcut for.
            std::mt19937 rng(20260826);
            std::uniform_int_distribution<int> value(-10, 9);
            std::uniform_int_distribution<int> choice(0, 2);

            dsa::MinStack stack;
            std::vector<int> model;
            bool agreed = true;

            for (int step = 0; step < 5000 && agreed; ++step) {
                if (model.empty() || choice(rng) != 0) {
                    const int v = value(rng);
                    stack.push(v);
                    model.push_back(v);
                } else {
                    if (stack.pop() != model.back()) agreed = false;
                    model.pop_back();
                }

                if (stack.size() != model.size()) agreed = false;

                if (!model.empty()) {
                    const int smallest = *std::min_element(model.begin(), model.end());
                    if (stack.min() != smallest) agreed = false;
                    if (stack.top() != model.back()) agreed = false;
                }
            }

            check::is_true("min: agrees with a full rescan under random traffic", agreed);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass. If this names an ArrayStack method, that is the file
        // to finish first -- MinStack is built out of two of them.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
