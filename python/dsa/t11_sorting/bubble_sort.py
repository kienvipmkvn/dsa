"""Bubble Sort  [algorithm]

The problem
-----------
Chapter 12 is going to search a list of a million names in 20 steps instead of a
million -- but only if the list is in order. Chapter 9's edge list wants its
duplicates found, and the easy way is to put equal pairs next to each other. A
leaderboard wants its top ten. All of them start from the same task: **here are n
items in whatever order they arrived; rearrange them so each one is no larger than
the next.**

Nothing so far does that. A heap (chapter 7) hands items back in order one at a
time, which is close, and comes back as heap_sort.py later in this chapter. Before
any of that, the question is what the *least* you could possibly know and still
sort is.

The observation: a list is sorted exactly when **no two neighbours are out of
order**. You do not need a global view to fix that. Walk the list, and wherever a
pair is the wrong way round, swap it. One walk is not enough -- but it does carry
the largest element all the way to the end, because every comparison it meets, it
wins. So after pass 1 the last slot is final; after pass 2, the last two. n-1
passes and it is done.

What it costs: up to n^2/2 comparisons and as many swaps. At n = 1000 that is half
a million operations to do what merge sort does in ten thousand. Nothing in
production uses this. It is here because it is the shortest correct sort there is,
because every other sort in the chapter is easiest to understand as "what bubble
sort wastes, and how to stop wasting it", and because its one good property --
finishing in one pass on an already-sorted list -- is worth knowing how to keep.

What it is
----------
    pass 1:  [5 1 4 2 8]  ->  [1 5 4 2 8]  ->  [1 4 5 2 8]  ->  [1 4 2 5 8]  ->  [1 4 2 5 8]
                                                                                       ^ final
    pass 2:  [1 4 2 5 | 8]  ->  ...  ->  [1 2 4 5 | 8]
                                                ^ final
    pass 3:  no swaps at all  ->  stop, the list is sorted

The right-hand side grows by one settled element per pass. Each pass only needs to
walk the unsettled part.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  stable (only *strictly* out-of-order neighbours swap, so equal keys never
       pass each other), in place, and O(n) on input that is already sorted --
       provided it stops early.
Costs: O(n^2) comparisons and O(n^2) swaps on random input. Small elements near the
       end ("turtles") move one step left per pass, which is the worst of it:
       [2, 3, 4, ..., n, 1] needs every one of the n-1 passes.

The classic bug is the swap condition: `>=` instead of `>`. It still sorts, and it
swaps equal neighbours on every pass, which makes the sort unstable.
StableSortContract catches it on the first case with a tie.

The second is the missing early exit. Without "stop when a whole pass made no
swaps" an already-sorted list costs n^2/2 comparisons for nothing.
`test_sorted_input_takes_one_pass` counts the key calls to check it.

Time:  O(n^2) worst and average, O(n) best (already sorted, with the early exit)
Space: O(1) extra
Stable: yes

Where this shows up
-------------------
Almost nowhere, honestly. It appears in graphics code that keeps a nearly-sorted
list of sprites ordered by depth, one pass per frame, where "almost sorted, fix
the few that moved" is the real workload -- and even there insertion sort usually
does it better. Its real home is as the baseline every other sort in this chapter
is measured against. Python's own `list.sort` is in STDLIB.md.

Kenneth Iverson's 1962 "A Programming Language" is the usual source given for the
name; the algorithm itself was analysed earlier under other names ("sorting by
exchange").

Python syntax this file needs
-----------------------------
**`key=None` and the line that follows it.** The signature copies `list.sort`.
`None` cannot be called, so every sort in this chapter starts by replacing it with
an identity function -- that line is written out below. Then every comparison
compares `key(a[i])` with `key(a[j])`, never the elements themselves. Comparing
the elements works on bare ints and silently does the wrong thing on records.

**Swapping is one line**: `a[i], a[j] = a[j], a[i]`. The right side is built as a
tuple first, then unpacked into the two targets, so no temporary is needed.

**`range(n - 1 - p)`** shrinks the walk by one per pass. At n = 0 that is
`range(-1)`, which is empty, not an error -- so the empty list falls out without a
guard.

**There is no `do ... while`.** The early-exit loop is usually `while True:` with a
`swapped = False` at the top of each pass and a `break` when it is still False at
the bottom -- or a `for` over the passes with the same `break`.
"""


def bubble_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element). Stable. O(n^2), O(n) if already sorted."""
    if key is None:
        key = _identity

    # TODO: implement. Repeat passes over the unsettled prefix of the list. In each
    # pass, walk neighbouring pairs left to right and swap any pair whose left key
    # is *strictly* greater than its right key. After pass p (counting from 0), the
    # last p+1 slots are final, so the next pass can stop one earlier.
    #
    # Keep a flag per pass: if a whole pass swaps nothing, the list is sorted and
    # you stop right there. That flag is the only thing standing between this and
    # n^2/2 comparisons on a list that was already in order.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
