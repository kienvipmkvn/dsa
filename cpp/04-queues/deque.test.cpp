#include "deque.hpp"
#include "queue-contract.hpp"

#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// The same shared suite the other two queues run -- a deque really is a queue with
// two extra operations, so every case applies unchanged -- but with a stricter
// `match`: this one takes an element off each end and puts it straight back.
//
// That single lambda is what makes every shared case -- the interleaved enqueues,
// the drain-and-refill rounds, the 50000-element steady state, the 2000-step random
// run -- also prove that pop_back finds the right slot and that push_front wraps the
// head backwards correctly. Those are the two pieces of arithmetic no queue case can
// reach, and they go wrong in opposite directions, so testing them only in dedicated
// cases tests them only at the head positions those cases happen to produce.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
int main() {
    try {
        contract::run<dsa::Deque>(
            "deque",
            [](const std::string &label, dsa::Deque &deque, const std::vector<int> &expected) {
                contract::forward_match(label, deque, expected);

                if (expected.empty()) {
                    // All four removals have to agree that there is nothing there.
                    contract::throws_out_of_range(label + " back on empty",
                                                  [&deque]() { deque.back(); });
                    contract::throws_out_of_range(label + " pop_front on empty",
                                                  [&deque]() { deque.pop_front(); });
                    contract::throws_out_of_range(label + " pop_back on empty",
                                                  [&deque]() { deque.pop_back(); });
                    return;
                }

                check::equal(label + " back", deque.back(), expected.back());

                // Take the back element off and put it straight back. The net effect
                // is nothing, so the check afterwards is that the deque is untouched
                // -- but getting there ran the back-index arithmetic twice, at
                // whatever head position and wrap state the calling case produced.
                check::equal(label + " pop_back", deque.pop_back(), expected.back());
                deque.push_back(expected.back());
                contract::forward_match(label + " after a back round trip", deque, expected);
                check::equal(label + " back restored", deque.back(), expected.back());

                // The same at the front, which moves the head backwards and is the
                // only operation in the chapter that does.
                check::equal(label + " pop_front", deque.pop_front(), expected.front());
                deque.push_front(expected.front());
                contract::forward_match(label + " after a front round trip", deque, expected);
            });

        // ---------------- the two new ends ----------------
        {
            dsa::Deque deque;

            deque.push_back(2);
            check::equal("deque: push_back 1", deque.to_vector(), std::vector<int>({2}));

            deque.push_back(3);
            check::equal("deque: push_back 2", deque.to_vector(), std::vector<int>({2, 3}));

            deque.push_front(1);
            check::equal("deque: push_front 1", deque.to_vector(), std::vector<int>({1, 2, 3}));

            deque.push_front(0);
            check::equal("deque: push_front 2", deque.to_vector(), std::vector<int>({0, 1, 2, 3}));

            check::equal("deque: front", deque.front(), 0);
            check::equal("deque: back", deque.back(), 3);
        }

        {
            // The head is at slot 0 with room to spare, and the element has to go
            // *before* it -- which means the last slot in the buffer. This is the
            // case that catches the unsigned trap: head_ - 1 at head_ == 0 is not -1,
            // it is 18446744073709551615, and indexing with it is a segfault rather
            // than an exception.
            dsa::Deque deque;
            deque.push_back(1);
            deque.push_back(2);
            deque.push_back(3);
            check::equal("deque: three back, one slot spare", deque.capacity(), std::size_t{4});

            deque.push_front(0);

            // No grow, so the wrap really happened rather than being papered over by
            // a fresh buffer with the head back at 0.
            check::equal("deque: push_front did not grow", deque.capacity(), std::size_t{4});
            check::equal("deque: head wrapped past zero", deque.to_vector(),
                         std::vector<int>({0, 1, 2, 3}));
            check::equal("deque: front after the wrap", deque.front(), 0);
            check::equal("deque: back after the wrap", deque.back(), 3);
        }

        {
            dsa::Deque deque;
            for (int i = 1; i <= 3; ++i) deque.push_back(i);

            check::equal("deque: pop_back 3", deque.pop_back(), 3);
            check::equal("deque: after pop_back 3", deque.to_vector(), std::vector<int>({1, 2}));

            check::equal("deque: pop_back 2", deque.pop_back(), 2);
            check::equal("deque: after pop_back 2", deque.to_vector(), std::vector<int>({1}));

            check::equal("deque: pop_back 1", deque.pop_back(), 1);
            check::is_true("deque: empty after popping the back", deque.empty());
        }

        {
            // Removing from both ends at once, which nothing else in the suite does.
            // An implementation that lets the two ends cross -- because pop_back
            // forgot to decrement size_, say -- ends up reading slots that are not
            // part of the run any more, and the last check catches it.
            dsa::Deque deque;
            for (int i = 1; i <= 6; ++i) deque.push_back(i);

            check::equal("deque: meet, pop_front 1", deque.pop_front(), 1);
            check::equal("deque: meet, pop_back 6", deque.pop_back(), 6);
            check::equal("deque: meet, four left", deque.to_vector(), std::vector<int>({2, 3, 4, 5}));

            check::equal("deque: meet, pop_front 2", deque.pop_front(), 2);
            check::equal("deque: meet, pop_back 5", deque.pop_back(), 5);
            check::equal("deque: meet, two left", deque.to_vector(), std::vector<int>({3, 4}));

            check::equal("deque: meet, pop_front 3", deque.pop_front(), 3);
            check::equal("deque: meet, pop_back 4", deque.pop_back(), 4);
            check::is_true("deque: the ends met exactly", deque.empty());
        }

        // ---------------- the two structures a deque contains ----------------
        {
            // Use one end for both operations and the deque is a stack -- which is
            // not a trick, it is why std::stack is an adaptor over std::deque rather
            // than a class of its own.
            dsa::Deque deque;
            for (int i = 1; i <= 100; ++i) deque.push_back(i);

            bool ok = true;
            for (int i = 100; i >= 1; --i) {
                if (deque.back() != i) ok = false;
                if (deque.pop_back() != i) ok = false;
            }
            check::is_true("deque: one end makes a stack", ok);
            check::is_true("deque: stack drained", deque.empty());
        }

        {
            // The mirror image of enqueue/dequeue: add at the front, remove at the
            // back, and it is still first in, first out -- running the ring the other
            // way round. Everything that can be off by one gets the opposite sign
            // here, and the head crosses slot 0 backwards repeatedly on the way.
            dsa::Deque deque;
            for (int i = 1; i <= 100; ++i) deque.push_front(i);

            check::equal("deque: reversed front", deque.front(), 100);
            check::equal("deque: reversed back", deque.back(), 1);

            bool ok = true;
            for (int i = 1; i <= 100; ++i) {
                if (deque.pop_back() != i) ok = false;
            }
            check::is_true("deque: the other pairing is also a queue", ok);
            check::is_true("deque: reversed queue drained", deque.empty());
        }

        {
            // enqueue and dequeue are one-line delegations, and this is the case that
            // says which line each one delegates to. Pointing dequeue at pop_back
            // would turn the deque into a stack and quietly break the entire shared
            // suite; here it breaks one obvious check.
            dsa::Deque deque;
            deque.enqueue(1);
            deque.enqueue(2);

            check::equal("deque: enqueue went to the back", deque.to_vector(),
                         std::vector<int>({1, 2}));
            check::equal("deque: front is the adaptor's peek", deque.front(), 1);
            check::equal("deque: back is the other end", deque.back(), 2);

            deque.push_front(0);
            check::equal("deque: front follows the front", deque.front(), 0);

            check::equal("deque: dequeue takes the front", deque.dequeue(), 0);
            check::equal("deque: dequeue again", deque.dequeue(), 1);
            check::equal("deque: one left", deque.to_vector(), std::vector<int>({2}));
        }

        // ---------------- capacity, wrapping and growth ----------------
        {
            dsa::Deque deque;
            check::equal("deque: capacity starts at 0", deque.capacity(), std::size_t{0});

            deque.push_front(1);
            check::equal("deque: capacity after a front push", deque.capacity(), std::size_t{1});

            deque.push_back(2);
            check::equal("deque: capacity after a back push", deque.capacity(), std::size_t{2});

            deque.push_front(0);
            check::equal("deque: capacity after 3", deque.capacity(), std::size_t{4});

            deque.push_back(3);
            check::equal("deque: capacity holds at 4", deque.capacity(), std::size_t{4});

            deque.push_front(-1);
            check::equal("deque: capacity after 5", deque.capacity(), std::size_t{8});

            check::equal("deque: contents survived the grows", deque.to_vector(),
                         std::vector<int>({-1, 0, 1, 2, 3}));
        }

        {
            // A deque reaches the wrapped-grow case far sooner than a queue does: the
            // second push_front into a fresh deque already has the run split across
            // the end of the buffer. Every push here grows or writes from a wrapped
            // state, so a grow() that copies slot for slot fails on the third element
            // rather than needing a carefully constructed setup.
            dsa::Deque deque;
            bool ok = true;
            for (int i = 20; i >= 1; --i) {
                deque.push_front(i);
                if (deque.front() != i) ok = false;
                if (deque.back() != 20) ok = false;
            }
            check::is_true("deque: growing from push_front keeps the order", ok);

            std::vector<int> expected;
            for (int i = 1; i <= 20; ++i) expected.push_back(i);
            check::equal("deque: and the contents are right", deque.to_vector(), expected);
        }

        {
            // The circular promise again, driven from the ends a queue cannot reach.
            // Four elements go round and round the ring in the other direction --
            // push_front walking the head backwards through slot 0 thousands of times
            // -- and the buffer allocated at the start is the one still in use at the
            // end.
            dsa::Deque deque;
            for (int i = 0; i < 4; ++i) deque.push_front(i);

            const std::size_t settled = deque.capacity();
            check::equal("deque: settled capacity", settled, std::size_t{4});

            bool ok = true;
            for (int i = 4; i < 50000; ++i) {
                if (deque.pop_back() != i - 4) ok = false;
                deque.push_front(i);
                if (deque.size() != std::size_t{4}) ok = false;
            }

            check::is_true("deque: backwards steady state stayed in order", ok);
            check::equal("deque: backwards steady state never grew", deque.capacity(), settled);
            check::equal("deque: backwards steady state contents", deque.to_vector(),
                         std::vector<int>({49999, 49998, 49997, 49996}));
        }

        {
            // The strongest case in the chapter: 5000 pseudo-random operations across
            // all four ends, checked against a std::vector after every one. The model
            // is deliberately the slow-but-obviously-correct structure -- insert at
            // begin() and erase at begin() are the O(n) operations this whole chapter
            // exists to avoid -- because being obviously correct is the only property
            // a model needs.
            //
            // The seed is fixed, so a failure is reproducible. Pushes outnumber pops
            // so the deque spends its time at a real depth, and the value range is
            // narrow so duplicates come up constantly.
            std::mt19937 rng(20260826);
            std::uniform_int_distribution<int> op(0, 7);
            std::uniform_int_distribution<int> val(0, 19);

            dsa::Deque deque;
            std::vector<int> model;
            bool agreed = true;

            for (int step = 0; step < 5000 && agreed; ++step) {
                switch (op(rng)) {
                case 0:
                case 1:
                case 2: {
                    const int v = val(rng);
                    deque.push_back(v);
                    model.push_back(v);
                    break;
                }
                case 3:
                case 4: {
                    const int v = val(rng);
                    deque.push_front(v);
                    model.insert(model.begin(), v);
                    break;
                }
                case 5:
                    if (!model.empty()) {
                        if (deque.pop_front() != model.front()) agreed = false;
                        model.erase(model.begin());
                    }
                    break;
                case 6:
                    if (!model.empty()) {
                        if (deque.pop_back() != model.back()) agreed = false;
                        model.pop_back();
                    }
                    break;
                case 7:
                    if (model.size() > 60) {
                        deque.clear();
                        model.clear();
                    }
                    break;
                }

                if (deque.size() != model.size()) agreed = false;

                if (!model.empty()) {
                    if (deque.front() != model.front()) agreed = false;
                    if (deque.back() != model.back()) agreed = false;
                }
            }

            check::is_true("deque: four-ended traffic agrees with std::vector", agreed);
            check::equal("deque: final state after four-ended traffic", deque.to_vector(), model);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
