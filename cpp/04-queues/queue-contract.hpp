// Every behaviour all three queues must share, written once.
//
// circular-queue.test.cpp, linked-queue.test.cpp and deque.test.cpp each call
// contract::run<TheQueue>(...) and get the whole suite. C# needed an interface
// (IQueue) before its test base could say "any queue"; a function template needs
// nothing -- it just uses the members it uses, and fails to compile if the type does
// not have them.
//
// The `match` callback is the second half of the trick: the deque test passes one
// that also drives pop_back and push_front, so every case below doubles as a check
// on the two ends a queue does not have -- with no duplicated cases. Same shape as
// stack-contract.hpp in the previous chapter.
//
// Note how many cases here drain the queue completely and then keep using it. That
// is not padding. Every implementation in this chapter has its own way of going
// wrong at exactly that moment -- LinkedQueue leaves a dangling tail_ pointing at a
// node it has already deleted, CircularQueue leaves head_ somewhere that only works
// while something is still in front of it -- and a queue that is never fully drained
// will not show you either.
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

/// Checks the queue holds exactly `expected` -- front first -- through every read
/// path there is: size, empty, to_vector, front.
template <typename QueueT>
inline void forward_match(const std::string &label, QueueT &queue, const std::vector<int> &expected) {
    check::equal(label + " size", queue.size(), expected.size());
    check::equal(label + " empty", queue.empty(), expected.empty());
    check::equal(label + " to_vector", queue.to_vector(), expected);

    if (expected.empty()) {
        throws_out_of_range(label + " front on empty", [&queue]() { queue.front(); });
    } else {
        // The front is the FIRST element of `expected`. This is the line that reads
        // differently from the stack suite, and it is the chapter.
        check::equal(label + " front", queue.front(), expected.front());
    }
}

/// Fills `queue` with `values` using enqueue, so the first one ends up at the front.
template <typename QueueT>
inline void fill(QueueT &queue, const std::vector<int> &values) {
    for (int value : values) queue.enqueue(value);
}

/// The shared suite. `match(label, queue, expected)` is how each case checks the
/// contents -- pass contract::forward_match for a plain queue, or something stricter
/// for one with more ends.
template <typename QueueT, typename MatchFn>
inline void run(const std::string &prefix, MatchFn match) {
    const std::string p = prefix + ": ";

    // ---------------- empty queue ----------------
    {
        QueueT queue;
        match(p + "fresh", queue, {});
        check::is_true(p + "fresh contains", !queue.contains(1));
    }

    {
        QueueT queue;
        throws_out_of_range(p + "dequeue on empty", [&queue]() { queue.dequeue(); });
        throws_out_of_range(p + "front on empty", [&queue]() { queue.front(); });
    }

    {
        // The head -- index or pointer -- has to end up back at a genuinely empty
        // state, not merely at one that looks empty from size().
        QueueT queue;
        fill(queue, {1, 2, 3});
        queue.dequeue();
        queue.dequeue();
        queue.dequeue();
        match(p + "drained", queue, {});
        throws_out_of_range(p + "dequeue after drain", [&queue]() { queue.dequeue(); });
        throws_out_of_range(p + "front after drain", [&queue]() { queue.front(); });
    }

    // ---------------- enqueue and front ----------------
    {
        // The whole difference from a stack in one case: three enqueues, and front()
        // answers 10 every time. push would have moved the answer each time.
        QueueT queue;
        queue.enqueue(10);
        match(p + "enqueue 1", queue, {10});
        queue.enqueue(20);
        match(p + "enqueue 2", queue, {10, 20});
        queue.enqueue(30);
        match(p + "enqueue 3", queue, {10, 20, 30});
        check::equal(p + "front never moved", queue.front(), 10);
    }

    {
        QueueT queue;
        fill(queue, {1, 2, 3});
        check::equal(p + "front is not destructive (1)", queue.front(), 1);
        check::equal(p + "front is not destructive (2)", queue.front(), 1);
        match(p + "unchanged by front", queue, {1, 2, 3});
    }

    {
        // A queue is not a set. Three 7s are three elements.
        QueueT queue;
        fill(queue, {7, 7, 7});
        match(p + "duplicates", queue, {7, 7, 7});
        check::equal(p + "dequeue one duplicate", queue.dequeue(), 7);
        match(p + "duplicates after dequeue", queue, {7, 7});
        check::is_true(p + "duplicate still present", queue.contains(7));
    }

    // ---------------- dequeue order: the point of the structure ----------------
    {
        QueueT queue;
        fill(queue, {1, 2, 3});

        check::equal(p + "dequeue 1st", queue.dequeue(), 1);
        match(p + "after dequeue 1", queue, {2, 3});

        check::equal(p + "dequeue 2nd", queue.dequeue(), 2);
        match(p + "after dequeue 2", queue, {3});

        check::equal(p + "dequeue 3rd", queue.dequeue(), 3);
        match(p + "after dequeue 3", queue, {});
    }

    {
        // Adding at one end while removing at the other is the pattern a stack never
        // produces, and it is where an implementation that confuses its two ends
        // falls over. It also walks the head forward, which is what starts a ring
        // buffer wrapping.
        QueueT queue;
        queue.enqueue(1);
        queue.enqueue(2);
        check::equal(p + "interleave dequeue a", queue.dequeue(), 1);
        match(p + "interleave a", queue, {2});

        queue.enqueue(3);
        match(p + "interleave b", queue, {2, 3});

        queue.enqueue(4);
        check::equal(p + "interleave dequeue b", queue.dequeue(), 2);
        check::equal(p + "interleave dequeue c", queue.dequeue(), 3);
        match(p + "interleave c", queue, {4});
    }

    {
        // The single most valuable case in the file for this chapter. A LinkedQueue
        // that forgets to null tail_ on the emptying dequeue passes everything above
        // and fails right here -- and in C++ it does not merely lose the element, it
        // writes through a pointer to a node that has already been deleted.
        QueueT queue;
        fill(queue, {1, 2, 3});
        queue.dequeue();
        queue.dequeue();
        queue.dequeue();
        match(p + "emptied", queue, {});

        queue.enqueue(9);
        match(p + "refilled 1", queue, {9});
        queue.enqueue(8);
        match(p + "refilled 2", queue, {9, 8});
        check::equal(p + "refilled dequeue", queue.dequeue(), 9);
        match(p + "refilled 3", queue, {8});
    }

    {
        // The same idea at varying depths, because a stale pointer or a mis-reset
        // index sometimes survives one round trip and not the next. Also the case
        // that walks a ring buffer's head right around the buffer more than once.
        QueueT queue;
        bool ok = true;
        for (int round = 1; round <= 8; ++round) {
            for (int i = 0; i < round; ++i) queue.enqueue(round * 100 + i);
            if (queue.size() != static_cast<std::size_t>(round)) ok = false;
            if (queue.front() != round * 100) ok = false;
            for (int i = 0; i < round; ++i) {
                if (queue.dequeue() != round * 100 + i) ok = false;
            }
            if (!queue.empty()) ok = false;
        }
        check::is_true(p + "drain and refill at eight depths", ok);
        match(p + "after the rounds", queue, {});
    }

    // ---------------- to_vector ordering ----------------
    {
        // Documented on each implementation, and worth one dedicated case rather than
        // only being implied by `match`: index 0 is what front() returns and what
        // dequeue will hand back next.
        //
        // There is no "does it alias the buffer?" case here, unlike the C# suite --
        // to_vector returns a std::vector by value, so a copy is the only thing it
        // can return. The C# version hands back an int[], which is a reference, and
        // handing out the internal one is a real mistake to make there.
        QueueT queue;
        fill(queue, {10, 20, 30});
        check::equal(p + "to_vector is front first", queue.to_vector(), std::vector<int>({10, 20, 30}));
        check::equal(p + "first entry is the front", queue.to_vector().front(), queue.front());
    }

    {
        // to_vector on a queue that has never been dequeued reads straight out of the
        // buffer from slot 0, and so does a completely broken implementation. This
        // moves the front along first, so anything that ignores head_ -- or reads
        // capacity_ elements instead of size_ -- is exposed.
        QueueT queue;
        fill(queue, {1, 2, 3, 4, 5});
        queue.dequeue();
        queue.dequeue();
        queue.enqueue(6);
        check::equal(p + "to_vector after the front moved", queue.to_vector(),
                     std::vector<int>({3, 4, 5, 6}));
        match(p + "state after the front moved", queue, {3, 4, 5, 6});
    }

    // ---------------- contains and clear ----------------
    {
        QueueT queue;
        fill(queue, {10, 20, 30});
        check::is_true(p + "contains front", queue.contains(10));
        check::is_true(p + "contains middle", queue.contains(20));
        check::is_true(p + "contains back", queue.contains(30));
        check::is_true(p + "does not contain absent", !queue.contains(0));
    }

    {
        // On a ring buffer the dequeued value is still sitting in the slot the head
        // just left. contains has to scan the live range only, or it reports elements
        // that were removed long ago.
        QueueT queue;
        fill(queue, {1, 2, 3});
        queue.dequeue();
        check::is_true(p + "dequeued value is gone", !queue.contains(1));
        check::is_true(p + "surviving value is not", queue.contains(2));
        match(p + "after dequeuing the front", queue, {2, 3});
    }

    {
        QueueT queue;
        fill(queue, {1, 2, 3});
        queue.clear();
        match(p + "cleared", queue, {});
        check::is_true(p + "cleared contains", !queue.contains(2));
        throws_out_of_range(p + "dequeue after clear", [&queue]() { queue.dequeue(); });

        queue.enqueue(4);
        queue.enqueue(5);
        match(p + "reused after clear", queue, {4, 5});
        check::equal(p + "dequeue after reuse", queue.dequeue(), 4);
    }

    {
        // clear reached from a state where the head has already moved. A ring buffer
        // that zeroes the size but leaves the head, then refills, has to still be
        // consistent -- and a linked queue that clears head_ but not tail_ is in the
        // dangling-tail state again, by a different route.
        QueueT queue;
        fill(queue, {1, 2, 3, 4});
        queue.dequeue();
        queue.dequeue();
        queue.clear();
        match(p + "cleared from a moved front", queue, {});

        queue.enqueue(7);
        queue.enqueue(8);
        match(p + "reused after that clear", queue, {7, 8});
        check::equal(p + "dequeue 7", queue.dequeue(), 7);
        check::equal(p + "dequeue 8", queue.dequeue(), 8);
        match(p + "drained again", queue, {});
    }

    {
        QueueT queue;
        queue.clear();
        match(p + "clear on empty", queue, {});
    }

    // ---------------- volume ----------------
    {
        QueueT queue;
        for (int i = 0; i < 1000; ++i) queue.enqueue(i);

        check::equal(p + "bulk size", queue.size(), std::size_t{1000});
        check::equal(p + "bulk front", queue.front(), 0);

        bool in_order = true;
        const std::vector<int> contents = queue.to_vector();
        for (int i = 0; i < 1000; ++i) {
            if (contents[static_cast<std::size_t>(i)] != i) in_order = false;
        }
        check::is_true(p + "bulk to_vector is front first", in_order);

        bool drained_in_order = true;
        for (int i = 0; i < 1000; ++i) {
            if (queue.dequeue() != i) drained_in_order = false;
        }
        check::is_true(p + "bulk drains in order", drained_in_order);
        match(p + "after bulk drain", queue, {});
    }

    {
        // A queue held at a constant small depth while 50000 elements pass through
        // it. This is the shape real queues actually run at -- producers and
        // consumers roughly in balance -- and it separates a real implementation from
        // one that merely passes the small cases:
        //
        //   * a ring buffer wraps its head around the buffer thousands of times;
        //   * a queue that shifts on dequeue, or that never reuses a vacated slot, is
        //     O(n) per element or unbounded in memory, and this takes visibly long.
        QueueT queue;
        for (int i = 0; i < 5; ++i) queue.enqueue(i);

        bool ok = true;
        for (int i = 5; i < 50000; ++i) {
            if (queue.dequeue() != i - 5) ok = false;
            queue.enqueue(i);
            if (queue.size() != std::size_t{5}) ok = false;
        }
        check::is_true(p + "steady state traffic stays correct", ok);
        match(p + "after steady state", queue, {49995, 49996, 49997, 49998, 49999});

        for (int i = 0; i < 5; ++i) queue.dequeue();
        match(p + "drained after steady state", queue, {});
    }

    // ---------------- mixed traffic ----------------
    {
        // The most useful case in the file: 2000 pseudo-random operations run against
        // a std::vector in lockstep. Any disagreement about ordering, either end, a
        // wrap, or -- through the deque's stricter `match` -- the back-end
        // arithmetic, surfaces here in a case no one thought to write by hand. The
        // seed is fixed, so a failure is reproducible.
        //
        // The value range is deliberately narrow (0..19) so duplicates come up
        // constantly, and enqueue outweighs dequeue so the queue spends its time at a
        // real depth rather than hovering around empty.
        //
        // The model is a std::vector, whose erase(begin()) is the O(n) operation this
        // entire chapter exists to avoid. That is fine: a model only has to be
        // obviously correct.
        std::mt19937 rng(20260826);
        std::uniform_int_distribution<int> op(0, 5);
        std::uniform_int_distribution<int> val(0, 19);

        QueueT queue;
        std::vector<int> model;
        bool agreed = true;

        for (int step = 0; step < 2000 && agreed; ++step) {
            switch (op(rng)) {
            case 0:
            case 1:
            case 2: {
                const int v = val(rng);
                queue.enqueue(v);
                model.push_back(v);
                break;
            }
            case 3:
                if (!model.empty()) {
                    if (queue.dequeue() != model.front()) agreed = false;
                    model.erase(model.begin());
                }
                break;
            case 4:
                if (!model.empty()) {
                    if (queue.front() != model.front()) agreed = false;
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

        check::is_true(p + "mixed traffic agrees with std::vector", agreed);
        match(p + "final state after mixed traffic", queue, model);
    }
}

} // namespace contract
