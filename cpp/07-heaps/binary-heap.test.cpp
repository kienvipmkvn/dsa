#include "binary-heap.hpp"
#include "heap-contract.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

/// Ascending: the smallest value comes out first. Negative when `a` pops before `b`.
///
/// Written as two comparisons rather than as `a - b`, which is the same bug this file
/// tests for further down: a - b overflows for values far apart in sign and comes back
/// with the wrong sign. In C++ that is not merely a wrong answer, it is undefined
/// behaviour, and an optimiser is entitled to assume it cannot happen.
int min_first_order(int a, int b) {
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

/// Descending: the largest value comes out first.
int max_first_order(int a, int b) { return min_first_order(b, a); }

} // namespace

// The whole shared suite runs twice -- once for MinHeap and once for MaxHeap, with
// the ordering reversed the second time -- and then the cases that only mean anything
// for one of the two, or that need both at once.
//
// That is the argument for the shared-suite architecture in its purest form. There
// are around forty checks in heap-contract.hpp, MaxHeap gets all of them for one
// extra call, and the parent-child walk inside them is now verifying that every
// parent is greater than or equal to its children without a word of that file having
// changed.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of
// calling std::terminate, and still exits non-zero. An out_of_range from a finished
// method is a real result and is not caught here.
//
// Worth a sanitized build once the sift loops compile, because the unsigned index
// arithmetic in this chapter fails by reading far out of bounds rather than by
// returning a wrong answer:
//
//   clang++ -std=c++20 -Wall -Wextra -fsanitize=address 07-heaps\binary-heap.test.cpp -o t.exe
int main() {
    try {
        contract::run<dsa::MinHeap>(
            "min",
            [](const std::string &label, dsa::MinHeap &heap, const std::vector<int> &expected) {
                contract::heap_match(label, heap, expected, min_first_order);
            },
            min_first_order);

        contract::run<dsa::MaxHeap>(
            "max",
            [](const std::string &label, dsa::MaxHeap &heap, const std::vector<int> &expected) {
                contract::heap_match(label, heap, expected, max_first_order);
            },
            max_first_order);

        {
            // The root of a min-heap is the smallest element, re-checked after every
            // push. A heap that only repairs itself on pop passes its drain cases and
            // fails on the push that should have displaced the root.
            dsa::MinHeap heap;
            heap.push(50);
            check::equal("min: root after 50", heap.top(), 50);
            heap.push(80);
            check::equal("min: root after 80", heap.top(), 50);
            heap.push(20);
            check::equal("min: root after 20", heap.top(), 20);
            heap.push(90);
            check::equal("min: root after 90", heap.top(), 20);
            heap.push(10);
            check::equal("min: root after 10", heap.top(), 10);
        }

        {
            dsa::MinHeap heap;
            contract::fill(heap, {5, 1, 4, 2, 3});
            check::equal("min: drains ascending", contract::drain(heap),
                         std::vector<int>({1, 2, 3, 4, 5}));
        }

        {
            // sift_up must stop immediately here: the parent already precedes the new
            // element, so nothing moves and top() is unchanged. A sift_up that swaps
            // unconditionally, or whose comparison is the wrong way round, drags the
            // largest value in the heap to the root.
            dsa::MinHeap heap;
            contract::fill(heap, {1, 2, 3});
            heap.push(1000);
            check::equal("min: a large value stays out of the way", heap.top(), 1);
            check::equal("min: and is not at the root of the array", heap.to_vector().front(), 1);
        }

        {
            // Nothing in the implementation should be treating a value as a magnitude
            // or using a sentinel like 0 to mean "empty". If any of that has crept in,
            // negatives are where it shows.
            dsa::MinHeap heap;
            contract::fill(heap, {3, -7, 0, -1});
            check::equal("min: negatives order normally", contract::drain(heap),
                         std::vector<int>({-7, -1, 0, 3}));
        }

        {
            // A comparison written as `above - below <= 0` looks equivalent and is
            // not: INT_MIN - 1 overflows -- undefined behaviour in C++, and in
            // practice a positive result -- so the smallest int in the heap is
            // declared the largest. This heap holds exactly the pair that triggers it.
            const int lo = std::numeric_limits<int>::min();
            const int hi = std::numeric_limits<int>::max();

            dsa::MinHeap heap;
            contract::fill(heap, {hi, lo});
            check::equal("min: extremes do not overflow the comparison", heap.top(), lo);
            check::equal("min: extremes drain", contract::drain(heap), std::vector<int>({lo, hi}));

            dsa::MaxHeap max_heap;
            contract::fill(max_heap, {lo, hi});
            check::equal("max: extremes do not overflow the comparison", max_heap.top(), hi);
            check::equal("max: extremes drain", contract::drain(max_heap),
                         std::vector<int>({hi, lo}));
        }

        {
            dsa::MaxHeap heap;
            heap.push(50);
            check::equal("max: root after 50", heap.top(), 50);
            heap.push(20);
            check::equal("max: root after 20", heap.top(), 50);
            heap.push(80);
            check::equal("max: root after 80", heap.top(), 80);
            heap.push(10);
            check::equal("max: root after 10", heap.top(), 80);
            heap.push(90);
            check::equal("max: root after 90", heap.top(), 90);
        }

        {
            dsa::MaxHeap heap;
            contract::fill(heap, {5, 1, 4, 2, 3});
            check::equal("max: drains descending", contract::drain(heap),
                         std::vector<int>({5, 4, 3, 2, 1}));
        }

        {
            // The one case that has to touch both classes at once. Same input, and
            // the two drains must be exact reverses of each other. A MaxFirst that
            // quietly kept MinFirst's comparison -- the easiest possible mistake in a
            // chapter where the two structs differ by one character -- passes its own
            // half of the suite and fails here.
            const std::vector<int> values = {5, 3, 9, 1, 7, 2, 8};

            dsa::MinHeap min_heap;
            dsa::MaxHeap max_heap;
            contract::fill(min_heap, values);
            contract::fill(max_heap, values);

            std::vector<int> ascending = contract::drain(min_heap);
            std::vector<int> descending = contract::drain(max_heap);
            std::reverse(descending.begin(), descending.end());

            check::equal("both: min and max drain in opposite orders", ascending, descending);
            check::equal("both: and the order is the sorted one", ascending,
                         std::vector<int>({1, 2, 3, 5, 7, 8, 9}));
        }

        {
            // New in this chapter, and worth one case of its own: this heap is
            // copyable. Every structure since chapter 2 owned a raw pointer and had
            // to delete its copy constructor to avoid a double free. data_ is a
            // std::vector, which knows how to copy itself, so the compiler-generated
            // copy is correct and there was nothing to write.
            //
            // What this checks is that the copy is a real one -- two independent
            // heaps, not two names for the same buffer.
            dsa::MinHeap original;
            contract::fill(original, {5, 3, 9, 1});

            dsa::MinHeap copy = original;
            check::equal("copy: same size", copy.size(), original.size());
            check::equal("copy: same root", copy.top(), original.top());

            copy.push(-1);
            copy.pop();
            copy.pop();

            check::equal("copy: original size is untouched", original.size(), std::size_t{4});
            check::equal("copy: original root is untouched", original.top(), 1);
            check::equal("copy: original drains normally", contract::drain(original),
                         std::vector<int>({1, 3, 5, 9}));
            check::equal("copy: the copy drains its own contents", contract::drain(copy),
                         std::vector<int>({3, 5, 9}));
        }

        {
            // A hundred thousand pushes is seventeen vector reallocations and about
            // 1.7 million comparisons. Not a timing test, but a sift_up that failed to
            // stop early, or a push that rebuilt the heap, would take visibly long.
            dsa::MinHeap heap;
            for (int i = 100000; i > 0; --i) heap.push(i);

            check::equal("min: deep size", heap.size(), std::size_t{100000});
            check::equal("min: deep root", heap.top(), 1);

            bool ok = true;
            for (int i = 1; i <= 100000; ++i) {
                if (heap.pop() != i) ok = false;
            }
            check::is_true("min: a deep heap drains in order", ok);
            check::is_true("min: and is empty afterwards", heap.empty());
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0
        // and look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
