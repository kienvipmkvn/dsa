"""Merge Sort  [algorithm]

The problem
-----------
Sort a million records. The three sorts before this one are all quadratic on
random input: at n = 10^6, n^2/4 is 250 billion steps. Insertion sort's good case
-- nearly sorted -- is not something you get to choose. What is needed is a sort
whose *worst* case is fine, on any input at all.

Here is a half-good idea. Split the list in two, insertion-sort each half, then
combine them. Each half costs (n/2)^2/4, so the two halves together are half the
work of sorting the whole -- *if* combining two sorted halves is cheap.

And it is, which is the observation that makes this chapter: **two sorted lists
merge into one sorted list in a single left-to-right pass.** Look at the front of
each; the smaller of the two fronts is the smallest element overall; take it,
advance that side, repeat. n steps, no backtracking, because each list's front is
already its minimum.

So halving once halves the work. Then do not stop: the halves are themselves lists
to sort, so split *them*, and their halves, until a piece is one element long --
which is sorted already. Every level of splitting does n steps of merging in total,
and there are log2(n) levels. n log n: at n = 10^6, about 20 million steps against
250 billion.

What it costs: the merge cannot happen in place, at least not simply -- two runs
interleave into the same slots they are being read from. So merging needs a second
buffer, O(n) extra memory, and every element is copied out and back on every level.
That memory is the trade, and it is why quick sort (next file) exists.

What it is
----------
    [ 38 27 43  3  9 82 10 ]
    [ 38 27 43 ] [ 3  9 82 10 ]            split
    [38] [27 43]  [3  9] [82 10]           split
    ...                                    down to single elements
    [27 38 43]   [3  9 10 82]              merged back up
    [ 3  9 10 27 38 43 82 ]                one last merge

    merge, one step:
        left  [27 38 43]  right [3 9 10 82]
               ^                 ^          3 < 27, take 3 from right
        out   [3 ...]

The recursion works on index ranges [lo, hi) of the one list -- it never slices,
because a slice is a copy, and copying at every level would add n log n allocations
on top of the n log n work.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(n log n) on every input. Stable. Predictable to the point of being boring:
       the comparison count barely changes between best and worst case.
Costs: O(n) extra memory and all that copying. No early finish on sorted input
       (unless you add the check described below).

The classic bug is the tie in the merge: when the two fronts have equal keys, take
from the **left** run. Taking from the right puts a later element in front of an
earlier equal one and breaks stability. Whether the comparison is `<=` or `<`, and
which side it favours, is the entire difference -- StableSortContract catches it.

The second is forgetting the leftovers. When one run is exhausted, the rest of the
other run is still unmerged and must be copied over. Missing that drops elements:
the permutation check in assert_sorted fails at once.

Time:  O(n log n) best, average and worst
Space: O(n) for the buffer, plus O(log n) recursion
Stable: yes

Where this shows up
-------------------
Python's own `list.sort` and Java's `Arrays.sort` for objects are merge sorts
(Timsort, and its descendants) -- chosen because they must be stable. External
sorting -- sorting data bigger than memory, the way databases and `sort(1)` do --
is merge sort over files: sort chunks that fit, then merge the chunks. Merging
sorted streams also shows up on its own in log aggregation and LSM-tree databases.
See STDLIB.md for how Timsort improves on this file.

John von Neumann described it in 1945, for the EDVAC.

Python syntax this file needs
-----------------------------
**Ranges, not slices.** `a[lo:hi]` makes a new list. Pass `lo` and `hi` down the
recursion instead, half-open: the range is lo, lo+1, ..., hi-1, so its length is
`hi - lo`, an empty range is `lo == hi`, and splitting at `mid` gives [lo, mid) and
[mid, hi) with no +1 or -1 anywhere.

**`mid = (lo + hi) // 2`** -- `//` is floor division and gives an int. `/` gives a
float even for 6 / 2, and a float is not a list index.

**One buffer, allocated once**, passed down and reused by every merge. Allocating a
fresh list inside every merge is correct and costs n log n allocations.

**Writing back into the caller's list.** Copy the merged run into `a` slot by slot,
or with a slice assignment: `a[lo:hi] = buf[lo:hi]` replaces those slots in place.
What does *not* work is `a = merged`, which only rebinds the local name;
`test_sorts_the_callers_list_not_a_copy` is there for exactly that.

**Recursion depth is fine here.** Python stops at about 1000 frames, and this
recursion is log2(n) deep -- 17 for 100,000 elements. Compare quick_sort.py, where
that is not automatic.
"""


def merge_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element). Stable. O(n log n) always, O(n) extra."""
    if key is None:
        key = _identity
    buf = [None] * len(a)
    _sort(a, 0, len(a), key, buf)


def _sort(a: list, lo: int, hi: int, key, buf: list) -> None:
    """Sort the range a[lo:hi] in place."""
    # TODO: implement. A range of fewer than two elements is sorted already -- that
    # is the base case, and it has to come first. Otherwise split at the midpoint,
    # sort each half with a recursive call, and _merge them.
    #
    # Optional, once it passes: if the last key of the left half is <= the first
    # key of the right half, the two halves are already in order and the merge can
    # be skipped. That one check makes already-sorted input O(n).
    raise NotImplementedError("TODO: implement")


def _merge(a: list, lo: int, mid: int, hi: int, key, buf: list) -> None:
    """Merge the sorted runs a[lo:mid] and a[mid:hi] into one sorted run a[lo:hi]."""
    # TODO: implement. Keep an index into each run, starting at lo and mid. While
    # both runs still have elements, compare the two fronts' keys and copy the
    # smaller into buf, advancing that run's index -- and on a tie take the *left*
    # one, which is what makes the sort stable. When one run runs out, copy the
    # rest of the other. Then copy buf[lo:hi] back into a[lo:hi].
    #
    # Fill buf at the same positions lo..hi-1 that you are merging, so one buffer
    # of length n serves every merge at every level without any offset arithmetic.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
