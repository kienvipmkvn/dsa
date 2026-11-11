"""Insertion Sort  [algorithm]

The problem
-----------
Two workloads that bubble and selection sort both handle badly:

  * The list is *almost* sorted already -- a log file where a few lines arrived out
    of order, a leaderboard where three scores changed since the last sort.
    Selection sort cannot tell and still pays n^2/2. Bubble sort's early exit helps
    only if *nothing* is out of place.
  * The items arrive one at a time and the list has to be sorted after each one --
    a sorted list that is being added to, not a pile that is sorted once.

The observation: if the first i items are already sorted, adding item i+1 is not a
sort. It is an insert -- find where it goes in a sorted prefix and open a gap. And
an item that is already in roughly the right place has almost no distance to
travel, so the work is proportional to *how far things are out of place*, not to
n^2.

That is what this is: the left part is always sorted, and each new element walks
left past everything larger than it, which shifts one place right to make room.
It is how most people sort a hand of cards as they pick them up.

What it costs: in the worst case -- reversed input -- every element walks all the
way left, and it is n^2/2 shifts, as bad as bubble sort. The cost is precisely the
number of out-of-order pairs (inversions) in the input, and a random list has about
n^2/4 of those. So this is the right sort for small or nearly-sorted inputs and the
wrong one for big random ones.

What it is
----------
    [ 2  5  8 | 4  1 ]        sorted | unsorted.  Take x = 4.
    [ 2  5  _  8  1 ]         8 > 4, shift it right
    [ 2  _  5  8  1 ]         5 > 4, shift it right
    [ 2  4  5  8 | 1 ]        2 <= 4, stop: drop 4 into the gap

Note the move: not swaps. Take x out, slide the larger elements right one slot
each, and write x once into the gap. That is half the writes of swapping x left
step by step.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(n + inversions) -- linear on sorted input, near-linear on nearly-sorted.
       Stable. In place. Online: it never looks at an element before its turn, so
       it can sort a list that is still arriving. And its constant factor is tiny,
       which is why fast sorts switch to it below about 16-32 elements.
Costs: O(n^2) on random and reversed input.

The classic bug is the stopping condition: walking left past elements that are
*equal* to x (`>=` instead of `>`). It sorts, and it moves x in front of its equals,
which breaks stability. StableSortContract catches it.

The second is an index that walks off the left end: the loop must stop at index 0
as well as at a smaller key. In Python `a[-1]` is a legal read of the *last*
element, so this does not crash -- it compares against the wrong element and
usually still produces a sorted list, just by accident.
`test_every_permutation_of_six` is what gives it nowhere to hide.

Time:  O(n^2) worst and average, O(n) best (sorted), O(n + inversions) in general
Space: O(1) extra
Stable: yes

Where this shows up
-------------------
Inside nearly every production sort: Python's Timsort and Java's object sort use a
binary-insertion sort to extend short runs, and C++'s introsort finishes small
partitions with it. On its own: keeping a short list sorted as items arrive, and
sorting tiny arrays where n log n's overhead costs more than n^2's. See STDLIB.md.

Python syntax this file needs
-----------------------------
**`while j >= 0 and key(a[j]) > kx:`** -- `and` short-circuits, so when j is -1 the
second half is never evaluated. Put the bounds check first. Reversed, it reads
`a[-1]` before noticing j went negative, and Python does not object.

**Hoist the key.** `kx = key(x)` once, before the walk, not on every step of it --
`x` is not changing while it waits.

**`for i in range(1, len(a))`** -- index 0 alone is already a sorted prefix.
"""


def insertion_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element). Stable. O(n^2), O(n) if nearly sorted."""
    if key is None:
        key = _identity

    # TODO: implement. For each i from 1 up: take x = a[i] out (a[i] is now a free
    # slot). Walk j leftwards from i-1 while j is still in the list *and* a[j]'s key
    # is strictly greater than x's, moving each a[j] one slot to the right. When
    # the walk stops, the free slot is at j+1: write x there.
    #
    # Shifting rather than swapping, and strictly greater rather than greater-or-
    # equal -- the header says why for both.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
