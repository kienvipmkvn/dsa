#include "array-stack.hpp"
#include "linked-stack.hpp" // only to compare sizeof at the bottom
#include "stack-contract.hpp"

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first (see stack-contract.hpp), then the cases that
// only mean anything when the elements live in a buffer.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
int main() {
    try {
        contract::run<dsa::ArrayStack>(
            "array",
            [](const std::string &label, dsa::ArrayStack &stack, const std::vector<int> &expected) {
                contract::forward_match(label, stack, expected);
            });

        {
            // The same sequence DynamicArray asserts: 0 -> 1 -> 2 -> 4 -> 8. Pinning
            // it down is what makes "amortised O(1)" a claim about this code rather
            // than about array stacks in general -- growing by one instead would pass
            // every other case in the suite and be O(n) per push.
            dsa::ArrayStack stack;
            check::equal("array: capacity starts at 0", stack.capacity(), std::size_t{0});

            stack.push(1);
            check::equal("array: capacity after 1 push", stack.capacity(), std::size_t{1});

            stack.push(2);
            check::equal("array: capacity after 2 pushes", stack.capacity(), std::size_t{2});

            stack.push(3);
            check::equal("array: capacity after 3 pushes", stack.capacity(), std::size_t{4});

            stack.push(4);
            check::equal("array: capacity holds at 4", stack.capacity(), std::size_t{4});

            stack.push(5);
            check::equal("array: capacity after 5 pushes", stack.capacity(), std::size_t{8});

            check::equal("array: contents survived the grows", stack.to_vector(),
                         std::vector<int>({1, 2, 3, 4, 5}));
        }

        {
            // A grow copies the live elements into a new buffer, and copying them in
            // the wrong order -- or copying capacity_ of them instead of size_ -- is a
            // bug that only appears at the boundary. This crosses several.
            dsa::ArrayStack stack;
            bool ok = true;
            for (int i = 0; i < 100; ++i) {
                stack.push(i);
                if (stack.top() != i) ok = false;
                if (stack.size() != static_cast<std::size_t>(i) + 1) ok = false;
            }
            check::is_true("array: pushing across grows keeps the top correct", ok);

            for (int i = 99; i >= 0; --i) {
                if (stack.pop() != i) ok = false;
            }
            check::is_true("array: draining across grows returns them in order", ok);
            check::is_true("array: empty after drain", stack.empty());
        }

        {
            // Deliberate: the buffer never shrinks. Releasing it on pop would make a
            // push/pop pair at the capacity boundary allocate and copy every single
            // time, and clear is usually followed by refilling.
            dsa::ArrayStack stack;
            for (int i = 0; i < 10; ++i) stack.push(i);

            const std::size_t grown = stack.capacity();
            check::equal("array: capacity grew to 16", grown, std::size_t{16});

            stack.pop();
            stack.pop();
            check::equal("array: capacity survives pop", stack.capacity(), grown);

            stack.clear();
            check::equal("array: capacity survives clear", stack.capacity(), grown);
            check::equal("array: cleared to_vector", stack.to_vector(), std::vector<int>{});

            for (int i = 0; i < 10; ++i) stack.push(i);
            check::equal("array: refilling reuses the retained buffer", stack.capacity(), grown);
        }

        {
            // pop leaves the old value sitting in the buffer above the new top.
            // Nothing public should be able to see it: not size, not to_vector, not
            // contains -- and the next push must land in that slot rather than past it.
            dsa::ArrayStack stack;
            contract::fill(stack, {1, 2, 3});

            check::equal("array: pop the top", stack.pop(), 3);
            check::equal("array: slot is still allocated", stack.capacity(), std::size_t{4});
            check::is_true("array: stale slot is not visible", !stack.contains(3));

            stack.push(99);
            check::equal("array: pushed into the reused slot", stack.to_vector(),
                         std::vector<int>({1, 2, 99}));
            check::equal("array: no grow was needed", stack.capacity(), std::size_t{4});
        }

        {
            // 100k pushes means seventeen grows in total, not 100k of them. Not a
            // timing test, but a growth policy of "capacity + 1" would take visibly
            // long here -- and would make this file the slowest in the repo.
            dsa::ArrayStack stack;
            for (int i = 0; i < 100000; ++i) stack.push(i);

            check::equal("array: deep stack size", stack.size(), std::size_t{100000});
            check::equal("array: deep stack capacity", stack.capacity(), std::size_t{131072});
            check::equal("array: deep stack top", stack.top(), 99999);

            bool ok = true;
            for (int i = 99999; i >= 0; --i) {
                if (stack.pop() != i) ok = false;
            }
            check::is_true("array: deep stack drains in order", ok);
        }

        // Not an assertion -- the memory argument for preferring this implementation,
        // in bytes rather than in prose. An ArrayStack element costs one int in a
        // shared buffer; a LinkedStack element costs a whole node.
        std::cout << "  note   sizeof(int) = " << sizeof(int) << " bytes per array slot"
                  << ", sizeof(StackNode) = " << sizeof(dsa::StackNode)
                  << " bytes per linked element\n";
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
