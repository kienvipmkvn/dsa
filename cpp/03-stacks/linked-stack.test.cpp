#include "linked-stack.hpp"
#include "stack-contract.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

// The same shared suite the array stack runs, then the cases that only mean anything
// when each element is its own node.
//
// Worth building this one with the address sanitizer at least once, since plain
// asserts cannot see a leak or a use-after-free:
//
//   clang++ -std=c++20 -Wall -Wextra -fsanitize=address 03-stacks\linked-stack.test.cpp -o t.exe
//
// pop and clear are the two places a node changes hands, and they are the two places
// this file cannot check by itself.
int main() {
    try {
        contract::run<dsa::LinkedStack>(
            "linked",
            [](const std::string &label, dsa::LinkedStack &stack, const std::vector<int> &expected) {
                contract::forward_match(label, stack, expected);
            });

        {
            // The point of the linked version: no buffer, so no grow, so no push that
            // costs more than any other. 100k elements go in without a single copy of
            // anything already stored -- and 100k separate allocations, which is the
            // price.
            dsa::LinkedStack stack;
            for (int i = 0; i < 100000; ++i) stack.push(i);

            check::equal("linked: deep stack size", stack.size(), std::size_t{100000});
            check::equal("linked: deep stack top", stack.top(), 99999);

            bool ok = true;
            for (int i = 99999; i >= 0; --i) {
                if (stack.pop() != i) ok = false;
            }
            check::is_true("linked: deep stack drains in order", ok);
            check::is_true("linked: empty after deep drain", stack.empty());
        }

        {
            // The walk runs top to bottom while the result is defined bottom first, so
            // to_vector fills its vector backwards. An off-by-one there gives an array
            // that is right at one end and shifted at the other -- which a
            // three-element case can miss and this one cannot.
            dsa::LinkedStack stack;
            for (int i = 0; i < 1000; ++i) stack.push(i);

            const std::vector<int> contents = stack.to_vector();
            check::equal("linked: to_vector length", contents.size(), std::size_t{1000});

            bool ok = contents.front() == 0 && contents.back() == 999;
            for (std::size_t i = 0; i < contents.size(); ++i) {
                if (contents[i] != static_cast<int>(i)) ok = false;
            }
            check::is_true("linked: long to_vector is bottom first", ok);
        }

        {
            // clear has to walk the chain freeing each node, saving `next` before it
            // deletes the node holding it. A recursive free would be 100k stack frames
            // here and would crash rather than fail -- which is why the guidance in
            // the header insists on the loop.
            dsa::LinkedStack stack;
            for (int i = 0; i < 100000; ++i) stack.push(i);

            stack.clear();
            check::is_true("linked: cleared a long chain", stack.empty());
            check::equal("linked: cleared to_vector", stack.to_vector(), std::vector<int>{});

            stack.push(1);
            check::equal("linked: reusable after clearing a long chain", stack.to_vector(),
                         std::vector<int>({1}));
        }

        {
            // Nothing here can inspect a popped node -- StackNode::next is public but
            // the stack never hands a node out, and after pop the node is freed
            // anyway. What is observable is that the stack left behind is intact and
            // the value that came off is no longer findable.
            dsa::LinkedStack stack;
            contract::fill(stack, {1, 2, 3});

            check::equal("linked: pop returns the top", stack.pop(), 3);
            check::equal("linked: chain intact after pop", stack.to_vector(),
                         std::vector<int>({1, 2}));
            check::is_true("linked: popped value is gone", !stack.contains(3));
            check::is_true("linked: bottom value survives", stack.contains(1));
        }

        {
            // Repeatedly emptying and refilling the same single slot. On the array
            // stack this reuses one buffer slot forever; here it is a `new` and a
            // `delete` every iteration, which is exactly the cost being illustrated.
            // Either way the observable state has to be identical after every pair.
            dsa::LinkedStack stack;
            bool ok = true;

            for (int i = 0; i < 1000; ++i) {
                stack.push(i);
                if (stack.size() != std::size_t{1}) ok = false;
                if (stack.top() != i) ok = false;
                if (stack.pop() != i) ok = false;
                if (!stack.empty()) ok = false;
            }

            check::is_true("linked: churn at depth one is stable", ok);
        }

        {
            // A stack that is destroyed while still holding elements must free them.
            // This case cannot assert that -- it exists so that a sanitizer build has
            // something to catch, and so the destructor is exercised on a non-empty
            // stack at least once.
            dsa::LinkedStack stack;
            contract::fill(stack, {1, 2, 3, 4, 5});
            check::equal("linked: non-empty at destruction", stack.size(), std::size_t{5});
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
