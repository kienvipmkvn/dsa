"""Quick Sort  [algorithm]

The problem
-----------
Merge sort solved the speed problem and created a memory one: a second buffer the
size of the input. Sorting 4 GB of records in 6 GB of RAM, or sorting inside an
embedded device, or just sorting fast enough that the allocation and the copying
are the bottleneck -- all of them want n log n *in place*.

Look at where merge sort's buffer comes from. It splits blindly, at the midpoint,
without looking at the data, and then pays at the end: the two halves overlap in
value, so merging them needs somewhere to interleave into.

The observation: **do the work before the split instead of after it.** Pick any
element -- call it the pivot -- and rearrange the range so everything smaller than
the pivot is on its left and everything larger is on its right. That rearrangement
(partitioning) can be done with swaps, in place. And now the two sides do not
overlap at all: every element on the left belongs left of every element on the
right. Sort each side in place, recursively, and there is nothing to combine. The
pivot is already in its final slot.

What it costs: the split is no longer guaranteed to be even. If the pivot happens to
be the smallest element, one side is empty and the other has n-1 elements, and if
that happens at every level the sort is n^2 -- and on an already-sorted list with
"first element as pivot", it happens at every level. In Python it is worse than
slow: the recursion is n deep, and Python stops at about 1000 frames. So the pivot
choice is not a detail, it is half the algorithm -- and duplicates are the other
half (see the bug below). And the long-distance swaps make it unstable.

What it is
----------
Three-way partition around pivot p, keeping three regions as it goes:

    lo          lt          i           gt          hi
    [  < p      |   == p    |  unseen   |   > p     ]

    look at a[i]:
        key < p   swap it into the < region   (swap a[lt], a[i]; lt += 1; i += 1)
        key == p  leave it, it is already in place                 (i += 1)
        key > p   swap it into the > region   (gt -= 1; swap a[i], a[gt]) -- and do
                  *not* advance i, the element that just arrived is unseen
    stop when i reaches gt. Then recurse on [lo, lt) and [gt, hi) only.

This is Dijkstra's "Dutch national flag" partition. The middle region -- every
element equal to the pivot -- is finished and never looked at again.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(n log n) on average with O(1) extra memory beyond the recursion. In
       practice the fastest comparison sort on random data: the inner loop is one
       comparison and an occasional swap over contiguous memory.
Costs: O(n^2) worst case. Not stable. Sensitive to the pivot and to duplicates.

The classic bug is the pivot: always taking the first (or last) element. Sorted
and reversed input then split n-1 / 0 at every level. Pick it at random -- then no
particular input is bad, only bad luck, and bad luck on every level of a large
input is vanishingly unlikely. `test_volume_sorted` in the contract is the case:
with a fixed pivot, it hits RecursionError.

The second is duplicates. A two-way partition (< p on the left, >= p on the right)
puts every copy of the pivot into one side, so a list of all-equal keys splits
n-1 / 0 at every level -- quadratic again, *with* a random pivot, because no pivot
choice helps when every element is the same. The three-way partition above is the
fix: equal keys gather in the middle and drop out. `test_all_equal_is_not_quadratic`
counts key calls to catch it.

Time:  O(n log n) average, O(n^2) worst (vanishingly unlikely with a random pivot)
Space: O(log n) recursion if you recurse into the smaller side and loop on the
       larger -- O(n) in the worst case if you simply recurse into both
Stable: no

Where this shows up
-------------------
C++'s `std::sort` is introsort -- quick sort that watches its own recursion depth
and switches to heap sort if it gets suspicious. Java's `Arrays.sort` for
primitives is a dual-pivot quick sort; Go's `slices.Sort` is pdqsort, another
quick sort descendant. Primitives can use an unstable sort because two equal ints
are indistinguishable. Also: quickselect, the same partition with only one side
recursed into, finds the median in O(n) average. See STDLIB.md.

Tony Hoare invented it in 1959 and published it in 1961, while working on machine
translation -- he needed to sort the words of a sentence to look them up in a
dictionary held on tape. The three-way partition is from Dijkstra's 1976
"A Discipline of Programming".

Python syntax this file needs
-----------------------------
**`random.randrange(lo, hi)`** is a random int in [lo, hi). Using the module-level
functions is fine here; the tests do not need the pivot sequence to be
reproducible, because the output of a correct sort is the same either way.

**Return two values as a tuple.** `_partition` returns `(lt, gt)`, the bounds of the
middle region; the caller writes `lt, gt = _partition(a, lo, hi, key)`.

**Recursion depth.** Recursing into both sides is the textbook version and it is
O(n) deep in the worst case. The fix that guarantees O(log n): recurse into the
*smaller* side only, then handle the larger side by moving lo or hi and looping
(`while hi - lo > 1:`) instead of calling yourself. The tests pass without it at
these sizes, because a random pivot makes deep recursion improbable, but it is the
difference between improbable and impossible.

**The pivot is a key, not an index.** Swaps move elements around, including the
pivot element itself, so hold on to the pivot's *key* (`p = key(a[r])`) and
compare against that.
"""

import random


def quick_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element). Not stable. O(n log n) average."""
    if key is None:
        key = _identity
    _sort(a, 0, len(a), key)


def _sort(a: list, lo: int, hi: int, key) -> None:
    """Sort the range a[lo:hi] in place."""
    # TODO: implement. A range of fewer than two elements is sorted -- base case
    # first. Otherwise partition it, which leaves a[lt:gt] holding every element
    # equal to the pivot, already in its final place. Sort [lo, lt) and [gt, hi);
    # never include the middle again.
    #
    # Then, once it passes: turn the larger of the two recursive calls into a loop,
    # as described in the header, so the recursion depth is O(log n) by
    # construction.
    raise NotImplementedError("TODO: implement")


def _partition(a: list, lo: int, hi: int, key) -> tuple[int, int]:
    """Three-way partition of a[lo:hi] around a randomly chosen pivot.

    Afterwards a[lo:lt] < pivot, a[lt:gt] == pivot, a[gt:hi] > pivot, by key.
    Returns (lt, gt). The middle region is never empty: it holds the pivot itself.
    """
    # TODO: implement. Choose a random index in [lo, hi) and take its key as p. Then
    # run the three-region loop drawn in the header, with lt = lo, i = lo, gt = hi
    # to start. The two easy-to-miss details: after swapping a larger element to
    # the right you do *not* advance i, and the loop condition is i < gt, not i < hi.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
