"""Counting Sort  [algorithm]

The problem
-----------
Sort a million exam results by score, where a score is an int from 0 to 100. Or a
day's web requests by HTTP status code. Or ten million people by age. Merge sort
does it in n log2 n, about 20 million comparisons for the first one -- and that is
not just merge sort being slow. Any sort that works only by *comparing* two
elements needs at least log2(n!) ~ n log2 n comparisons in the worst case. Each
comparison is a yes/no answer, and there are n! orderings to tell apart. Every sort
so far in this chapter is up against that floor.

The observation: the floor is about comparisons, and nobody said you have to
compare. If the keys are small integers, **a key can be used as an index**. Make
one counter per possible score, walk the list once adding 1 to counter[score], and
now you know exactly how many 0s, 1s, ... 100s there are. You know where every
element goes without ever having compared two of them: all the 0s come first, then
the 1s start right after the last 0.

That last sentence is the step that makes it a real sort rather than a tally. The
running total of the counts (a prefix sum -- chapter 1's) turns "how many have key
k" into "**where the run of key k ends**". Then each element can be dropped
directly into its final slot.

What it costs: one counter per *possible* key, not per element. Sorting 10 numbers
that range from 0 to 10^9 needs a billion counters, which is where this stops being
a sort and becomes a MemoryError. So the cost is O(n + k), with k = max - min + 1,
and it is only worth taking when k is not much larger than n. It needs int keys --
there is no counting sort for strings or floats, which is why it is a separate
column in every sort comparison table. And it needs an output buffer the size of
the input.

What it is
----------
    keys:            [ 3  1  3  0  2  3 ]          k = 0..3
    count:           [ 1  1  1  3 ]                 how many of each key
    running total:   [ 1  2  3  6 ]                 where each key's run *ends*
                                                    (0s end before 1, 1s before 2, ...)
    place, walking the input from the *right*:
        3 -> slot 6-1 = 5, total[3] becomes 5
        2 -> slot 3-1 = 2, total[2] becomes 2
        3 -> slot 5-1 = 4,  ...
    output:          [ 0  1  2  3  3  3 ]

Negative keys work the same way after shifting: counter index = key - min_key.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(n + k) -- linear in n when the key range is small. No comparisons at all.
       Stable, if the placing pass walks right to left.
Costs: O(n + k) extra memory; int keys only; useless when k dwarfs n.

The classic bug is the direction of the placing pass. Walking the input left to
right while taking slots from the *end* of each run puts equal keys in reverse
order: the result is sorted and unstable. Either walk right to left with end
positions (the diagram), or left to right with *start* positions. Mixing the two is
the bug, and StableSortContract catches it. It matters more than usual here:
radix_sort.py calls this function and is only correct if this is stable.

The second is the shortcut version: count the keys, then write `k` out count[k]
times. That sorts bare ints and works on every test that uses them -- and it cannot
sort records at all, because it has thrown the records away and kept only their
keys. Every records test in the contract fails on it.

Time:  O(n + k), k = max_key - min_key + 1
Space: O(n + k)
Stable: yes

Where this shows up
-------------------
As the inner step of radix sort (next file), which is its most important job.
Histogram-based image processing (sorting pixels by an 8-bit intensity is k = 256),
bucketing by small categorical fields in databases, and the "sort by a small int"
problems that show up in every contest. No standard library ships it as a
function; see STDLIB.md.

Harold Seward is credited with it, in a 1954 MIT master's thesis on sorting for
business data processing -- the same work that described radix sorting on a
computer.

Python syntax this file needs
-----------------------------
**`[0] * k`** is k zeros. Safe here, unlike `[[]] * k`: ints are immutable, so
sharing the one 0 object between all k slots cannot go wrong.

**Compute each key once.** `keys = [key(x) for x in a]` up front, then work from
`keys` -- key may be expensive, and this function needs every key at least twice
(min/max, counting, placing).

**`min(keys)` and `max(keys)` raise ValueError on an empty list**, so the empty case
needs to return before they run.

**`for i in range(n - 1, -1, -1)`** walks the indexes right to left, 0 included.
`reversed(range(n))` is the same thing, and reads better.

**Writing the result back:** `a[:] = out` replaces the caller's list contents in
place. `a = out` does not -- it only renames the local variable.

**`isinstance(k, int)`** is how to check a key's type if you want the error for a
non-int key to be clear. Optional: a float key fails anyway, on the list index.
"""


def counting_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element), where every key is an int.

    Stable. O(n + k) time and space, k the range of the keys.
    """
    if key is None:
        key = _identity

    # TODO: implement. Return at once if `a` is empty. Otherwise:
    #   1. compute every key once, and the smallest and largest of them
    #   2. one counter per key in that range; count each key at index key - lo
    #   3. turn the counts into running totals, so total[i] is the number of
    #      elements whose key is <= lo + i -- the slot just past that key's run
    #   4. walk the input from the right; for each element, decrement its key's
    #      total and put the element in an output list at that slot
    #   5. write the output back into a, in place
    #
    # Step 4's direction is what makes it stable; the header has the details.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
