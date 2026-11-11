"""Selection Sort  [algorithm]

The problem
-----------
Bubble sort's cost is not really the comparisons. It is the *swaps*: a large element
near the front gets swapped one place right, then one more, then one more, n times
over, to reach a slot that was knowable from the start. Every one of those swaps is
a write. Now make writes expensive -- sorting records on a flash chip where each
write wears out a cell, or sorting large structs where a "swap" is copying hundreds
of bytes three times -- and bubble sort's O(n^2) *writes* is the number that kills
it, not its comparisons.

The observation: the element that belongs in slot 0 is the smallest one, and you can
find it by looking -- looking is free, it is a read. So look first, then move once.
Scan the whole unsorted part for its minimum, and swap that one element into place.
Every slot is filled by exactly one swap.

What it costs: the looking. Finding the minimum of what is left takes a full scan
every time, whether the list is sorted, reversed or random -- this sort learns
nothing from the input's order, so it is n^2/2 comparisons *always*, with no good
case at all. And the long-distance swap that makes it cheap breaks stability: moving
the minimum into slot i flings whatever was in slot i to somewhere far right, past
any equal keys in between.

What it is
----------
    [ 3  1  4  1  5 ]    minimum of all five is 1 (the first one, at index 1)
      ^-----^            swap slot 0 with it
    [ 1 | 3  4  1  5 ]   minimum of the rest is 1 (at index 3)
          ^-----^        swap slot 1 with it
    [ 1  1 | 4  3  5 ]   ...
    sorted part | unsorted part

The left part is sorted and *final* -- unlike insertion sort, nothing in it will
ever move again.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  at most n-1 swaps, so at most 2(n-1) writes, regardless of input. That is the
       minimum of any sort in this chapter and the only reason to use this one.
Costs: n(n-1)/2 comparisons, every time. Not stable.

The classic bug is swapping inside the scan -- swapping every time you meet a new
smaller element instead of remembering its index and swapping once at the end. It
still sorts, and it throws away the one property this sort has.
`test_writes_are_linear` counts writes through a list subclass and catches it.

Time:  O(n^2) always -- best, average and worst are the same
Space: O(1) extra
Writes: at most 2(n-1)
Stable: no

Where this shows up
-------------------
Rarely as a whole sort. Its idea -- find the extreme of what remains, take it --
is the skeleton of heap sort later in this chapter (which replaces the O(n) scan
with an O(log n) heap) and of every "top k" query. Where writes are genuinely
expensive (EEPROM, some embedded flash) the minimum-writes property is still a
real reason to pick it. There is no single inventor to name; it is the method
people use to sort a hand of cards face up on a table.

Python syntax this file needs
-----------------------------
**Remember the index, not the value.** `best = i` then `if key(a[j]) < key(a[best]):
best = j` -- you need the position to swap, and the value alone does not tell you
where it was.

**`range(i + 1, n)`** is the unsorted part to the right of slot i.

**`min(range(i, n), key=lambda j: key(a[j]))`** is the whole scan in one line, and
it is correct: `min` returns the first of equal minima. Write the loop first; the
one-liner is worth knowing afterwards, and it shows that `key=` is how `min`,
`max` and `sorted` all take the same idea.
"""


def selection_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element). Not stable. O(n^2), at most n-1 swaps."""
    if key is None:
        key = _identity

    # TODO: implement. For each slot i from the left: find the index of the smallest
    # key in a[i:] -- the first one, if several tie -- by scanning and remembering
    # the best index so far. Then swap a[i] with a[best], once, and only if best
    # differs from i (a swap of a slot with itself is two wasted writes).
    #
    # The last slot needs no pass of its own: when one element is left, it is the
    # largest.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
