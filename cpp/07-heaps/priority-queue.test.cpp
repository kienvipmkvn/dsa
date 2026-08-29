#include "priority-queue.hpp"

#include "../check.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// PriorityQueue's own suite. There is no shared contract file here, and that is not an
// oversight: there is one implementation in this half of the chapter, and a shared
// suite with one caller is a shared suite doing no work. MinHeap and MaxHeap earned
// heap-contract.hpp because there are two of them; if a PairingHeap or a SkewHeap
// arrives later with the same surface, this file is what gets lifted.
//
// The queue holds string payloads keyed by int priorities, which is the first
// structure in the repo whose elements are not the things being compared. Half the
// cases below exist because of that split: the payload must never influence the
// ordering, and the ordering must never be visible from the payload.
//
// The other half exist because of stability. A heap is not stable on its own, so
// "equal priorities" and its neighbours are the cases that force the arrival stamp to
// exist and to be used. They are deliberately hard to pass by accident: the payloads
// are enqueued in an order that is not alphabetical, not reverse alphabetical, and not
// the tree order a naive heap would produce.
namespace {

/// Local copy of the helper in heap-contract.hpp, so this file stays independent of a
/// suite it does not run.
template <typename F>
void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

struct Item {
    std::string value;
    int priority;
};

void fill(dsa::PriorityQueue &queue, const std::vector<Item> &items) {
    for (const Item &item : items) queue.enqueue(item.value, item.priority);
}

/// Dequeues everything and returns the payloads in the order they came.
std::vector<std::string> drain(dsa::PriorityQueue &queue) {
    std::vector<std::string> drained;
    drained.reserve(queue.size());
    while (!queue.empty()) drained.push_back(queue.dequeue());
    return drained;
}

/// Checks the queue will serve exactly `expected`, in that order, through every read
/// path there is -- size, empty, to_vector, top -- without consuming anything.
void serves(const std::string &label, dsa::PriorityQueue &queue,
            const std::vector<std::string> &expected) {
    check::equal(label + " size", queue.size(), expected.size());
    check::equal(label + " empty", queue.empty(), expected.empty());
    check::equal(label + " to_vector", queue.to_vector(), expected);

    if (expected.empty()) {
        throws_out_of_range(label + " top on empty", [&queue]() { queue.top(); });
        throws_out_of_range(label + " top_priority on empty",
                            [&queue]() { queue.top_priority(); });
    } else {
        check::equal(label + " top", queue.top(), expected.front());
    }
}

/// The model the mixed-traffic case runs against: the same triples in a plain vector,
/// answering every question by sorting. Obviously correct, and O(n log n) per query --
/// which is the work this whole chapter exists to avoid.
struct ModelEntry {
    int priority;
    int arrival;
    std::string value;
};

bool model_precedes(const ModelEntry &a, const ModelEntry &b) {
    if (a.priority != b.priority) return a.priority < b.priority;
    return a.arrival < b.arrival;
}

std::vector<std::string> in_service_order(std::vector<ModelEntry> model) {
    std::sort(model.begin(), model.end(), model_precedes);

    std::vector<std::string> values;
    values.reserve(model.size());
    for (const ModelEntry &entry : model) values.push_back(entry.value);
    return values;
}

} // namespace

// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
//
// Worth a sanitized build once the sift loops compile: the entries hold std::strings,
// so an out-of-bounds read here is not a stale number but a string built from
// whatever was in memory.
//
//   clang++ -std=c++20 -Wall -Wextra -fsanitize=address 07-heaps\priority-queue.test.cpp -o t.exe
int main() {
    try {
        // ---------------- empty queue ----------------
        {
            dsa::PriorityQueue queue;
            serves("pq: fresh", queue, {});
            check::is_true("pq: fresh contains", !queue.contains("anything"));
        }

        {
            dsa::PriorityQueue queue;
            throws_out_of_range("pq: dequeue on empty", [&queue]() { queue.dequeue(); });
            throws_out_of_range("pq: top on empty", [&queue]() { queue.top(); });
            throws_out_of_range("pq: top_priority on empty",
                                [&queue]() { queue.top_priority(); });
        }

        {
            dsa::PriorityQueue queue;
            fill(queue, {{"a", 1}, {"b", 2}});
            queue.dequeue();
            queue.dequeue();
            serves("pq: drained", queue, {});
            throws_out_of_range("pq: dequeue after drain", [&queue]() { queue.dequeue(); });
        }

        // ---------------- priority order ----------------
        {
            // Lower number = more urgent. Enqueued deliberately out of order so that
            // no arrangement of the array accidentally gives the right answer.
            dsa::PriorityQueue queue;
            fill(queue, {{"medium", 5}, {"urgent", 1}, {"low", 9}, {"high", 2}});

            check::equal("pq: top is the most urgent", queue.top(), std::string("urgent"));
            check::equal("pq: top_priority", queue.top_priority(), 1);
            check::equal("pq: drains in priority order", drain(queue),
                         std::vector<std::string>({"urgent", "high", "medium", "low"}));
        }

        {
            dsa::PriorityQueue queue;

            queue.enqueue("five", 5);
            check::equal("pq: head after five", queue.top(), std::string("five"));
            queue.enqueue("nine", 9);
            check::equal("pq: head after nine", queue.top(), std::string("five"));
            queue.enqueue("two", 2);
            check::equal("pq: head after two", queue.top(), std::string("two"));
            queue.enqueue("seven", 7);
            check::equal("pq: head after seven", queue.top(), std::string("two"));
            check::equal("pq: head priority after seven", queue.top_priority(), 2);
        }

        {
            dsa::PriorityQueue queue;
            fill(queue, {{"a", 3}, {"b", 1}, {"c", 2}});
            check::equal("pq: top is not destructive (1)", queue.top(), std::string("b"));
            check::equal("pq: top is not destructive (2)", queue.top(), std::string("b"));
            check::equal("pq: top_priority is not destructive", queue.top_priority(), 1);
            serves("pq: unchanged by top", queue, {"b", "c", "a"});
        }

        {
            // The line separating this from chapter 4's queue. "last" arrives last and
            // leaves first, and the FIFO queue would have done the exact opposite.
            dsa::PriorityQueue queue;
            fill(queue, {{"first", 9}, {"second", 8}, {"last", 0}});
            check::equal("pq: priority beats arrival", drain(queue),
                         std::vector<std::string>({"last", "second", "first"}));
        }

        {
            // No sentinel value is allowed to mean anything. If INT_MIN or 0 has been
            // pressed into service as "empty" or "unset", this is where it shows.
            const int lo = std::numeric_limits<int>::min();
            const int hi = std::numeric_limits<int>::max();

            dsa::PriorityQueue queue;
            fill(queue, {{"zero", 0}, {"min", lo}, {"neg", -5}, {"max", hi}, {"pos", 5}});
            check::equal("pq: extreme priorities order normally", drain(queue),
                         std::vector<std::string>({"min", "neg", "zero", "pos", "max"}));
        }

        {
            // A comparison written as `above.priority - below.priority < 0` is wrong
            // on exactly this pair: the subtraction overflows, which is undefined
            // behaviour, and in practice reports INT_MIN as the less urgent of the two.
            const int lo = std::numeric_limits<int>::min();
            const int hi = std::numeric_limits<int>::max();

            dsa::PriorityQueue queue;
            fill(queue, {{"late", hi}, {"now", lo}});
            check::equal("pq: far apart priorities do not overflow", queue.top(),
                         std::string("now"));
            check::equal("pq: and drain correctly", drain(queue),
                         std::vector<std::string>({"now", "late"}));
        }

        // ---------------- stability ----------------
        {
            // The headline case. Five items, one priority, so the priority comparison
            // can decide nothing at all and the arrival stamp has to decide everything.
            //
            // The payloads are enqueued in an order that is neither alphabetical nor
            // its reverse, so a tie-break that compares the strings instead of the
            // stamps gives a different -- and wrong -- answer here rather than an
            // accidentally correct one.
            dsa::PriorityQueue queue;
            fill(queue, {{"delta", 1}, {"alpha", 1}, {"echo", 1}, {"bravo", 1},
                         {"charlie", 1}});
            check::equal("pq: equal priorities come out in arrival order", drain(queue),
                         std::vector<std::string>(
                             {"delta", "alpha", "echo", "bravo", "charlie"}));
        }

        {
            // Stability must not become the primary rule. Interleave two priorities so
            // that arrival order and service order disagree in both directions, and
            // neither ordering alone produces this answer.
            dsa::PriorityQueue queue;
            fill(queue, {{"a1", 1}, {"b2", 2}, {"c1", 1}, {"d2", 2}, {"e1", 1}, {"f2", 2}});
            check::equal("pq: arrival order is only the tie-break", drain(queue),
                         std::vector<std::string>({"a1", "c1", "e1", "b2", "d2", "f2"}));
        }

        {
            // Stability that only works while nothing else is happening is not
            // stability. Twenty items at one priority, half dequeued mid-flight --
            // which drags the last-enqueued entry to the root and sifts it down
            // through the others, the exact operation that scrambles an unstable queue
            // -- and then the remainder must still come out in arrival order.
            dsa::PriorityQueue queue;
            for (int i = 0; i < 20; ++i) {
                queue.enqueue("item" + std::to_string(100 + i), 3);
            }

            bool ok = true;
            for (int i = 0; i < 20; ++i) {
                if (queue.dequeue() != "item" + std::to_string(100 + i)) ok = false;
            }
            check::is_true("pq: stability holds across grows and interleaved dequeues", ok);
            serves("pq: after the stable drain", queue, {});
        }

        {
            // If the stamp is derived from the current size, or reset when the queue
            // empties, two live entries can end up sharing one -- and a shared stamp is
            // a tie the comparison cannot break, which is the state this whole
            // mechanism exists to prevent.
            dsa::PriorityQueue queue;
            fill(queue, {{"old1", 1}, {"old2", 1}, {"old3", 1}});
            drain(queue);

            fill(queue, {{"new1", 1}, {"new2", 1}, {"new3", 1}});
            check::equal("pq: stamps are not reused after draining", drain(queue),
                         std::vector<std::string>({"new1", "new2", "new3"}));
        }

        {
            // Same idea reached through clear rather than through draining. Whether
            // the stamp counter is reset there is a free choice -- the queue is empty,
            // so nothing can collide -- but whatever the choice is, the items enqueued
            // next must still be ordered among themselves.
            dsa::PriorityQueue queue;
            fill(queue, {{"x", 1}, {"y", 1}, {"z", 1}});
            queue.clear();
            fill(queue, {{"p", 2}, {"q", 2}, {"r", 1}});
            check::equal("pq: clear does not disturb stability", drain(queue),
                         std::vector<std::string>({"r", "p", "q"}));
        }

        {
            // The queue is not a set and does not deduplicate. Three "retry" items at
            // three priorities are three items.
            dsa::PriorityQueue queue;
            fill(queue, {{"retry", 5}, {"retry", 1}, {"retry", 3}});
            check::equal("pq: duplicate payloads size", queue.size(), std::size_t{3});
            check::equal("pq: duplicate payloads head priority", queue.top_priority(), 1);
            check::equal("pq: duplicate payloads all come back", drain(queue),
                         std::vector<std::string>({"retry", "retry", "retry"}));
        }

        // ---------------- dequeue, drain, refill ----------------
        {
            // Same shape as the heap's version, and the same underlying bug: sifting
            // before shrinking reinstates the entry just handed out.
            dsa::PriorityQueue queue;
            fill(queue, {{"a", 1}, {"b", 2}, {"c", 3}});
            check::equal("pq: drains", drain(queue),
                         std::vector<std::string>({"a", "b", "c"}));
            serves("pq: emptied", queue, {});
            check::is_true("pq: dequeued payload is gone", !queue.contains("a"));

            queue.enqueue("d", 4);
            serves("pq: refilled once", queue, {"d"});
            queue.enqueue("e", 1);
            serves("pq: refilled twice", queue, {"e", "d"});
            check::equal("pq: refilled drains", drain(queue),
                         std::vector<std::string>({"e", "d"}));
        }

        {
            // Priorities descend as items arrive, so every single enqueue in the round
            // becomes the new head and sift_up travels the full height.
            dsa::PriorityQueue queue;
            bool ok = true;
            for (int round = 1; round <= 8; ++round) {
                for (int i = 0; i < round; ++i) {
                    queue.enqueue("r" + std::to_string(round) + "i" + std::to_string(i),
                                  round * 100 - i);
                }
                if (queue.size() != static_cast<std::size_t>(round)) ok = false;

                for (int i = round - 1; i >= 0; --i) {
                    if (queue.dequeue() !=
                        "r" + std::to_string(round) + "i" + std::to_string(i)) {
                        ok = false;
                    }
                }
                if (!queue.empty()) ok = false;
            }
            check::is_true("pq: drain and refill at eight depths", ok);
        }

        // ---------------- to_vector ----------------
        {
            // Unlike BinaryHeap::to_vector, which reports level order, this one
            // promises the order items will actually be served -- tie-break included.
            dsa::PriorityQueue queue;
            fill(queue, {{"c", 3}, {"a", 1}, {"d", 4}, {"b", 2}});
            check::equal("pq: to_vector is in dequeue order", queue.to_vector(),
                         std::vector<std::string>({"a", "b", "c", "d"}));
        }

        {
            // The obvious implementation -- drain into a vector -- empties the queue.
            // The next obvious one sorts the live array in place, which happens to
            // leave a valid heap and so passes everything except being called twice on
            // a queue that is still being used.
            dsa::PriorityQueue queue;
            fill(queue, {{"c", 3}, {"a", 1}, {"b", 2}});

            check::equal("pq: to_vector once", queue.to_vector(),
                         std::vector<std::string>({"a", "b", "c"}));
            check::equal("pq: to_vector did not consume", queue.size(), std::size_t{3});
            check::equal("pq: to_vector twice", queue.to_vector(),
                         std::vector<std::string>({"a", "b", "c"}));

            queue.enqueue("aa", 0);
            check::equal("pq: to_vector after a later enqueue", queue.to_vector(),
                         std::vector<std::string>({"aa", "a", "b", "c"}));
            check::equal("pq: and the drain agrees with it", drain(queue),
                         std::vector<std::string>({"aa", "a", "b", "c"}));
        }

        {
            dsa::PriorityQueue queue;
            fill(queue, {{"second", 1}, {"first", 1}, {"third", 1}});
            check::equal("pq: to_vector shows the arrival tie-break", queue.to_vector(),
                         std::vector<std::string>({"second", "first", "third"}));
        }

        {
            dsa::PriorityQueue queue;
            for (int i = 0; i < 10; ++i) queue.enqueue("item" + std::to_string(i), i);
            for (int i = 0; i < 6; ++i) queue.dequeue();

            check::equal("pq: size after six dequeues", queue.size(), std::size_t{4});
            check::equal("pq: to_vector reports only the live entries", queue.to_vector(),
                         std::vector<std::string>({"item6", "item7", "item8", "item9"}));
        }

        // ---------------- contains and clear ----------------
        {
            dsa::PriorityQueue queue;
            fill(queue, {{"a", 5}, {"b", 1}, {"c", 9}, {"d", 3}, {"e", 7}});

            bool ok = true;
            for (const std::string &value : {"a", "b", "c", "d", "e"}) {
                if (!queue.contains(value)) ok = false;
            }
            check::is_true("pq: contains finds every payload", ok);
            check::is_true("pq: does not contain absent", !queue.contains("f"));
        }

        {
            // Two distinct string objects with the same contents. std::string's
            // operator== compares contents, so the straightforward implementation is
            // already right -- this case is here so that a comparison of pointers or
            // of .c_str() gets caught.
            dsa::PriorityQueue queue;
            queue.enqueue("deploy-service", 1);

            std::string built = "deploy";
            built += "-";
            built += "service";
            check::is_true("pq: contains compares contents not addresses",
                           queue.contains(built));
        }

        {
            dsa::PriorityQueue queue;
            fill(queue, {{"a", 1}, {"b", 2}, {"c", 3}});
            queue.dequeue();
            check::is_true("pq: dequeued payload is gone", !queue.contains("a"));
            check::is_true("pq: surviving payload is not", queue.contains("b"));
            serves("pq: after one dequeue", queue, {"b", "c"});
        }

        {
            dsa::PriorityQueue queue;
            fill(queue, {{"a", 1}, {"b", 2}, {"c", 3}});
            queue.clear();
            serves("pq: cleared", queue, {});
            check::is_true("pq: cleared contains", !queue.contains("b"));
            throws_out_of_range("pq: dequeue after clear", [&queue]() { queue.dequeue(); });

            fill(queue, {{"d", 2}, {"e", 1}});
            serves("pq: reused after clear", queue, {"e", "d"});
            check::equal("pq: dequeue after reuse", queue.dequeue(), std::string("e"));
        }

        {
            dsa::PriorityQueue queue;
            queue.clear();
            serves("pq: clear on empty", queue, {});
        }

        // ---------------- volume ----------------
        {
            // Ten thousand items with pseudo-shuffled priorities. Also a check that
            // nothing is accidentally quadratic: at O(n) per enqueue this is fifty
            // million comparisons instead of a hundred and thirty thousand.
            const int n = 10000;
            dsa::PriorityQueue queue;
            for (int i = 0; i < n; ++i) {
                queue.enqueue("task" + std::to_string(i), (i * 7919) % n);
            }
            check::equal("pq: bulk size", queue.size(), static_cast<std::size_t>(n));

            bool ok = true;
            int previous = std::numeric_limits<int>::min();
            for (int i = 0; i < n; ++i) {
                const int priority = queue.top_priority();
                if (priority < previous) ok = false;
                previous = priority;
                queue.dequeue();
            }
            check::is_true("pq: bulk drains in priority order", ok);
            check::is_true("pq: bulk is empty afterwards", queue.empty());
        }

        {
            // Five thousand items across ten priorities, so each band holds five
            // hundred items whose only distinguishing feature is when they arrived. An
            // unstable queue scrambles the bands and fails within the first few
            // hundred.
            const int n = 5000;
            dsa::PriorityQueue queue;
            for (int i = 0; i < n; ++i) {
                queue.enqueue("item" + std::to_string(10000 + i), i % 10);
            }

            bool ok = true;
            std::string previous;
            int previous_priority = -1;

            for (int i = 0; i < n; ++i) {
                const int priority = queue.top_priority();
                const std::string value = queue.dequeue();

                if (priority == previous_priority) {
                    // Within a band the payload names increase, because they were
                    // generated in arrival order and arrival order is the tie-break.
                    if (!(previous < value)) ok = false;
                } else if (priority <= previous_priority) {
                    ok = false;
                }

                previous = value;
                previous_priority = priority;
            }
            check::is_true("pq: stability holds at volume", ok);
            serves("pq: empty after the volume drain", queue, {});
        }

        // ---------------- mixed traffic ----------------
        {
            // The most useful case in the file: 2000 pseudo-random operations against
            // the model above, which keeps the same triples in a plain vector and
            // answers every question by sorting. Any disagreement about urgency, any
            // mishandled tie, any sift that loses an entry, surfaces here in a case
            // nobody thought to write by hand. The seed is fixed, so a failure is
            // reproducible.
            //
            // The priority range is deliberately tiny (0..4) so that ties are the
            // common case rather than the exception -- which is the opposite of how a
            // careless test would be written, and the reason this one is worth having.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> op(0, 5);
            std::uniform_int_distribution<int> prio(0, 4);

            dsa::PriorityQueue queue;
            std::vector<ModelEntry> model;
            int arrivals = 0;
            bool agreed = true;

            for (int step = 0; step < 2000 && agreed; ++step) {
                switch (op(rng)) {
                case 0:
                case 1:
                case 2: {
                    const int priority = prio(rng);
                    const std::string value = "v" + std::to_string(arrivals);
                    queue.enqueue(value, priority);
                    model.push_back(ModelEntry{priority, arrivals, value});
                    ++arrivals;
                    break;
                }
                case 3:
                    if (!model.empty()) {
                        const auto head =
                            std::min_element(model.begin(), model.end(), model_precedes);
                        if (queue.dequeue() != head->value) agreed = false;
                        model.erase(head);
                    }
                    break;
                case 4:
                    if (!model.empty()) {
                        const auto head =
                            std::min_element(model.begin(), model.end(), model_precedes);
                        if (queue.top() != head->value) agreed = false;
                        if (queue.top_priority() != head->priority) agreed = false;
                    }
                    break;
                case 5:
                    if (model.size() > 40) {
                        queue.clear();
                        model.clear();
                    }
                    break;
                }

                if (queue.size() != model.size()) agreed = false;
            }

            check::is_true("pq: mixed traffic agrees with the model", agreed);
            serves("pq: final state after mixed traffic", queue, in_service_order(model));
            check::equal("pq: final drain after mixed traffic", drain(queue),
                         in_service_order(model));
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and
        // look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
