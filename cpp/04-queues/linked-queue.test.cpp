#include "linked-queue.hpp"
#include "queue-contract.hpp"

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first (see queue-contract.hpp), then the cases that
// only mean anything when the elements live in nodes: there is no capacity to run out
// of, and there is a second pointer that has to be told the moment the queue empties.
//
// Worth running once under the address sanitizer, which turns the dangling-tail bug
// from "seems to work" into a report naming the line:
//
//     clang++ -std=c++20 -Wall -Wextra -fsanitize=address 04-queues\linked-queue.test.cpp -o t.exe
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
int main() {
    try {
        contract::run<dsa::LinkedQueue>(
            "linked",
            [](const std::string &label, dsa::LinkedQueue &queue, const std::vector<int> &expected) {
                contract::forward_match(label, queue, expected);
            });

        {
            // The bug this implementation exists to teach, isolated to the smallest
            // queue that can have it. One element in, one element out, and the queue
            // is empty -- but if dequeue nulled head_ and left tail_ pointing at the
            // node it just deleted, the next enqueue writes tail_->next through a
            // dangling pointer.
            //
            // Without the sanitizer this often appears to pass, because the freed
            // memory has not been handed out again yet. That is what undefined
            // behaviour looks like from the outside, and it is why the case is here
            // rather than left to the shared drain-and-refill to stumble over.
            dsa::LinkedQueue queue;
            queue.enqueue(1);
            check::equal("linked: dequeue the only element", queue.dequeue(), 1);
            check::is_true("linked: empty again", queue.empty());

            queue.enqueue(2);
            check::equal("linked: size after reuse", queue.size(), std::size_t{1});
            check::equal("linked: front after reuse", queue.front(), 2);
            check::equal("linked: contents after reuse", queue.to_vector(), std::vector<int>({2}));
            check::is_true("linked: the new element is findable", queue.contains(2));
            check::is_true("linked: the old one is not", !queue.contains(1));
            check::equal("linked: dequeue after reuse", queue.dequeue(), 2);
            check::is_true("linked: empty once more", queue.empty());
        }

        {
            // The same pointer, hammered. A tail_ that is only sometimes reset --
            // reset in dequeue but not in clear, say, or reset only when size_ was
            // exactly one -- survives a single round trip and fails somewhere in here.
            dsa::LinkedQueue queue;
            bool ok = true;

            for (int round = 0; round < 50; ++round) {
                queue.enqueue(round);
                queue.enqueue(round + 1000);

                if (queue.dequeue() != round) ok = false;
                if (queue.dequeue() != round + 1000) ok = false;
                if (!queue.empty()) ok = false;

                if (round % 7 == 0) {
                    // Reach the empty state through clear() instead, from a non-empty
                    // queue, so both routes to "no elements" get exercised.
                    queue.enqueue(round);
                    queue.clear();
                    if (!queue.empty()) ok = false;
                }
            }

            check::is_true("linked: fifty empty-and-refill rounds", ok);
            queue.enqueue(99);
            check::equal("linked: still usable at the end", queue.to_vector(),
                         std::vector<int>({99}));
        }

        {
            // LinkedQueue has no buffer and no growth policy, so there is no boundary
            // at which its behaviour changes -- element 100001 costs exactly what
            // element 2 cost. That is the one thing it is unambiguously better at than
            // the ring buffer, whose worst-case enqueue copies the whole buffer.
            dsa::LinkedQueue queue;
            bool ok = true;
            for (int i = 0; i < 100000; ++i) {
                queue.enqueue(i);
                if (queue.front() != 0) ok = false; // the front never moves while only adding
            }
            check::is_true("linked: 100k enqueues with no boundary", ok);
            check::equal("linked: deep size", queue.size(), std::size_t{100000});

            for (int i = 0; i < 100000; ++i) {
                if (queue.dequeue() != i) ok = false;
            }
            check::is_true("linked: deep queue drains in order", ok);
            check::is_true("linked: deep queue is empty", queue.empty());
            contract::throws_out_of_range("linked: dequeue after the deep drain",
                                          [&queue]() { queue.dequeue(); });
        }

        {
            // clear() has to walk the chain and delete every node -- this is the loop
            // C# does not have, where dropping the head reference is enough and the
            // collector does the rest. A clear that only nulls the pointers leaks
            // 1000 nodes here, and only the sanitizer build will say so.
            dsa::LinkedQueue queue;
            for (int i = 0; i < 1000; ++i) queue.enqueue(i);

            queue.clear();
            check::is_true("linked: cleared", queue.empty());
            check::equal("linked: cleared size", queue.size(), std::size_t{0});
            check::is_true("linked: cleared contains", !queue.contains(500));

            queue.enqueue(7);
            check::equal("linked: reusable after a big clear", queue.to_vector(),
                         std::vector<int>({7}));
        }

        {
            // A queue held at a small depth for a long time, which is the traffic
            // shape that repeatedly takes the chain down to one node and back up.
            // Every pass through length 1 is another chance for enqueue and dequeue to
            // disagree about whether head_ and tail_ are the same node.
            dsa::LinkedQueue queue;
            std::vector<int> model;
            bool ok = true;

            for (int i = 0; i < 20000 && ok; ++i) {
                queue.enqueue(i);
                model.push_back(i);

                if (model.size() >= 2) {
                    if (queue.dequeue() != model.front()) ok = false;
                    model.erase(model.begin());
                }

                if (i % 500 == 0) {
                    // Drain to genuinely empty, not just to short.
                    while (!model.empty()) {
                        if (queue.dequeue() != model.front()) ok = false;
                        model.erase(model.begin());
                    }
                    if (!queue.empty()) ok = false;
                }

                if (queue.size() != model.size()) ok = false;
            }

            check::is_true("linked: the chain survives interleaved traffic", ok);
            check::equal("linked: final state", queue.to_vector(), model);
        }

        // Not an assertion -- the memory argument for preferring the ring buffer, in
        // bytes rather than in prose. A CircularQueue element costs one int in a
        // shared buffer; a LinkedQueue element costs a whole node, and one call to the
        // allocator on the way in and another on the way out.
        std::cout << "  note   sizeof(int) = " << sizeof(int) << " bytes per ring slot"
                  << ", sizeof(QueueNode) = " << sizeof(dsa::QueueNode)
                  << " bytes per linked element\n";
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
