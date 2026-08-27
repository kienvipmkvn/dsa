#include "circular-queue.hpp"
#include "queue-contract.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

/// Puts `values` into `queue` with its head walked round to slot `head`, without
/// reaching into the private fields: enqueue and immediately dequeue throwaway
/// values until the head is where the case wants it.
///
/// The throwaway value is -1, so a `contains(-1)` that comes back true is proof the
/// implementation is scanning slots rather than live elements.
///
/// It fills a queue passed by reference rather than returning one, because
/// CircularQueue owns a raw buffer and therefore has its copy constructor deleted --
/// which also deletes the move constructor, so there is no way to hand one back.
void wrap_at(dsa::CircularQueue &queue, std::size_t head, const std::vector<int> &values) {
    for (std::size_t i = 0; i < values.size(); ++i) queue.enqueue(-1);
    for (std::size_t i = 0; i < values.size(); ++i) queue.dequeue();

    const std::size_t capacity = queue.capacity();
    const std::size_t steps = (head + capacity - values.size() % capacity) % capacity;
    for (std::size_t i = 0; i < steps; ++i) {
        queue.enqueue(-1);
        queue.dequeue();
    }

    for (int value : values) queue.enqueue(value);
}

} // namespace

// The whole shared suite runs first (see queue-contract.hpp), then the cases that
// only mean anything when the elements live in a ring buffer: the growth sequence,
// what happens when the run wraps, and the promise that a queue at steady state
// stops allocating altogether.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
int main() {
    try {
        contract::run<dsa::CircularQueue>(
            "circular",
            [](const std::string &label, dsa::CircularQueue &queue, const std::vector<int> &expected) {
                contract::forward_match(label, queue, expected);
            });

        {
            // The same sequence DynamicArray and ArrayStack assert: 0 -> 1 -> 2 -> 4
            // -> 8. Pinning it down is what makes "amortised O(1)" a claim about this
            // code rather than about ring buffers in general -- growing by one
            // instead would pass every other case in the suite and be O(n) per
            // enqueue.
            dsa::CircularQueue queue;
            check::equal("circular: capacity starts at 0", queue.capacity(), std::size_t{0});

            queue.enqueue(1);
            check::equal("circular: capacity after 1", queue.capacity(), std::size_t{1});

            queue.enqueue(2);
            check::equal("circular: capacity after 2", queue.capacity(), std::size_t{2});

            queue.enqueue(3);
            check::equal("circular: capacity after 3", queue.capacity(), std::size_t{4});

            queue.enqueue(4);
            check::equal("circular: capacity holds at 4", queue.capacity(), std::size_t{4});

            queue.enqueue(5);
            check::equal("circular: capacity after 5", queue.capacity(), std::size_t{8});

            check::equal("circular: contents survived the grows", queue.to_vector(),
                         std::vector<int>({1, 2, 3, 4, 5}));
        }

        {
            // size() exactly capacity(), which is the state where head and tail
            // coincide and where a two-index implementation with no size field cannot
            // tell full from empty. Filling it, reading it and draining it are three
            // separate chances to get that wrong.
            dsa::CircularQueue queue;
            for (int i = 1; i <= 4; ++i) queue.enqueue(i);

            check::equal("circular: full capacity", queue.capacity(), std::size_t{4});
            check::equal("circular: full size", queue.size(), std::size_t{4});
            check::is_true("circular: full is not empty", !queue.empty());
            check::equal("circular: full contents", queue.to_vector(),
                         std::vector<int>({1, 2, 3, 4}));

            bool ok = true;
            for (int i = 1; i <= 4; ++i) {
                if (queue.dequeue() != i) ok = false;
            }
            check::is_true("circular: a full buffer drains in order", ok);
            check::is_true("circular: and is empty afterwards", queue.empty());
            check::equal("circular: capacity is untouched", queue.capacity(), std::size_t{4});
            contract::throws_out_of_range("circular: dequeue when drained",
                                          [&queue]() { queue.dequeue(); });
        }

        {
            // Capacity 4, head walked to slot 2, then four elements enqueued: the run
            // occupies slots 2, 3, 0, 1 and is physically stored out of order.
            // Everything that reads the queue has to go through head_ and the modulo
            // to see it correctly.
            dsa::CircularQueue queue;
            wrap_at(queue, 2, {10, 20, 30, 40});

            check::equal("circular: wrapped capacity", queue.capacity(), std::size_t{4});
            check::equal("circular: wrapped size", queue.size(), std::size_t{4});
            check::equal("circular: wrapped front", queue.front(), 10);
            check::equal("circular: wrapped to_vector", queue.to_vector(),
                         std::vector<int>({10, 20, 30, 40}));
            check::is_true("circular: wrapped contains", queue.contains(30));
            check::is_true("circular: throwaway values are not live", !queue.contains(-1));

            check::equal("circular: wrapped dequeue 1", queue.dequeue(), 10);
            check::equal("circular: wrapped dequeue 2", queue.dequeue(), 20);
            check::equal("circular: wrapped remainder", queue.to_vector(),
                         std::vector<int>({30, 40}));
        }

        {
            // The chapter's headline bug. The run is split across the end of the
            // buffer, so a grow that copies slot for slot preserves the storage
            // layout and scrambles the reading order -- the two halves come back
            // swapped. Copying logically, front first, is the only version that
            // survives this.
            //
            // A queue that only ever grows before its first dequeue -- which is every
            // other growth case in this file -- passes with the broken copy.
            dsa::CircularQueue queue;
            wrap_at(queue, 2, {10, 20, 30, 40});
            check::equal("circular: about to grow from a wrap", queue.capacity(), std::size_t{4});

            queue.enqueue(50);

            check::equal("circular: grew", queue.capacity(), std::size_t{8});
            check::equal("circular: wrapped grow kept the order", queue.to_vector(),
                         std::vector<int>({10, 20, 30, 40, 50}));

            bool ok = true;
            for (int expected = 10; expected <= 50; expected += 10) {
                if (queue.dequeue() != expected) ok = false;
            }
            check::is_true("circular: and drains in order afterwards", ok);
            check::is_true("circular: empty after the wrapped grow", queue.empty());
        }

        {
            // The promise the word "circular" is making. Five elements pass through
            // the queue 50000 times over, and because every dequeue frees a slot that
            // a later enqueue reuses, the buffer allocated at the start is the buffer
            // still in use at the end.
            //
            // An implementation that only ever moves forwards -- appending at size_
            // and never reusing a vacated slot -- passes every ordering case in the
            // suite and fails here, having allocated 50000 slots to hold five ints.
            dsa::CircularQueue queue;
            for (int i = 0; i < 5; ++i) queue.enqueue(i);

            const std::size_t settled = queue.capacity();
            check::equal("circular: settled capacity", settled, std::size_t{8});

            bool ok = true;
            for (int i = 5; i < 50000; ++i) {
                if (queue.dequeue() != i - 5) ok = false;
                queue.enqueue(i);
            }

            check::is_true("circular: steady state stayed in order", ok);
            check::equal("circular: steady state never grew", queue.capacity(), settled);
            check::equal("circular: steady state contents", queue.to_vector(),
                         std::vector<int>({49995, 49996, 49997, 49998, 49999}));
        }

        {
            // Deliberate: the buffer never shrinks. Freeing it on dequeue would make
            // a queue at the capacity boundary allocate and copy on every operation,
            // and a clear is usually followed by a refill.
            dsa::CircularQueue queue;
            for (int i = 0; i < 10; ++i) queue.enqueue(i);

            const std::size_t grown = queue.capacity();
            check::equal("circular: grown to 16", grown, std::size_t{16});

            queue.dequeue();
            queue.dequeue();
            check::equal("circular: dequeue does not shrink", queue.capacity(), grown);

            queue.clear();
            check::equal("circular: clear does not shrink", queue.capacity(), grown);
            check::is_true("circular: cleared", queue.empty());

            for (int i = 0; i < 16; ++i) queue.enqueue(i);
            check::equal("circular: refilled into the retained buffer", queue.capacity(), grown);
            check::equal("circular: refilled size", queue.size(), std::size_t{16});
        }

        {
            // clear reached from a wrapped state. If it zeroes the size but leaves
            // the head in the middle of the buffer the queue is still correct -- an
            // empty ring may start anywhere -- so this checks the refill really does
            // work either way, not only when the head happens to sit at 0.
            dsa::CircularQueue queue;
            wrap_at(queue, 3, {1, 2, 3, 4});
            queue.clear();
            check::is_true("circular: cleared from a wrap", queue.empty());

            for (int i = 1; i <= 6; ++i) queue.enqueue(i);
            check::equal("circular: refilled after a wrapped clear", queue.to_vector(),
                         std::vector<int>({1, 2, 3, 4, 5, 6}));
            check::equal("circular: refilled dequeue", queue.dequeue(), 1);
        }

        {
            // A grow copies the live elements into a new buffer, and copying
            // capacity_ of them instead of size_ -- or starting at slot 0 instead of
            // the head -- is a bug that only appears at a boundary. This crosses
            // several, with the head moved off zero first so no grow is ever the easy
            // case.
            dsa::CircularQueue queue;
            for (int i = 0; i < 3; ++i) queue.enqueue(-1);
            for (int i = 0; i < 3; ++i) queue.dequeue();

            bool ok = true;
            for (int i = 0; i < 100; ++i) {
                queue.enqueue(i);
                if (queue.front() != 0) ok = false;
                if (queue.size() != static_cast<std::size_t>(i + 1)) ok = false;
            }
            check::is_true("circular: many grows from a moved head", ok);

            for (int i = 0; i < 100; ++i) {
                if (queue.dequeue() != i) ok = false;
            }
            check::is_true("circular: and it all comes back in order", ok);
        }

        {
            // 100k enqueues means seventeen grows in total, not 100k of them. Not a
            // timing test, but a growth policy of "capacity + 1" would take visibly
            // long here, and so would a dequeue that shifts.
            dsa::CircularQueue queue;
            for (int i = 0; i < 100000; ++i) queue.enqueue(i);

            check::equal("circular: deep size", queue.size(), std::size_t{100000});
            check::equal("circular: deep capacity", queue.capacity(), std::size_t{131072});
            check::equal("circular: deep front", queue.front(), 0);

            bool ok = true;
            for (int i = 0; i < 100000; ++i) {
                if (queue.dequeue() != i) ok = false;
            }
            check::is_true("circular: deep queue drains in order", ok);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
