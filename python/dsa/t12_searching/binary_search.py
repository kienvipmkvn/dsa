"""Binary Search  [algorithm]

The problem
-----------
A phone book holds a million names, in alphabetical order, and you need one number.
Linear search (the last file) reads up to a million names, and would do exactly the
same on a shuffled phone book -- it pays for the sorting and then ignores it. Nobody
looks up a name that way. You open the book in the middle.

The observation: in a sorted list, **one comparison with the middle element rules
out half the list**. If the middle name comes after the one you want, so does every
name to its right; none of them can be the answer, and you never need to look at
them. Then do it again on the half that is left. A million becomes 500,000, then
250,000 ... and after 20 comparisons there is one name left. log2(n) reads instead of
n -- at n = 10^9 that is 30 against a billion.

Note what made it possible: not anything about the search, but the sort. Every
comparison on a sorted list tells you about every element on one side of it at
once. The search is just collecting on an investment chapter 11 made.

What it costs: the list must be sorted, and kept sorted. An insert into a sorted
list shifts everything after it, O(n), so a list that changes often pays on every
write what it saves on every read -- if it changes as often as it is searched,
that is the trade a hash set or a balanced tree (chapter 6) exists for. It needs
random access, too: "jump to the middle" is one step in a list and n/2 steps in a
linked list, where binary search is slower than linear. And it can only find
*equality* cheaply, plus whatever ordering gives you -- not "the email that contains
'ana'".

What it is
----------
Two indexes bracketing the part of the list where the target could still be.

    target 23
    [ 2  5  8 12 16 23 38 56 72 91 ]
      lo          mid             hi      a[mid]=16 < 23: target is right of mid
                     lo    mid    hi      a[mid]=38 > 23: target is left of mid
                     lo mid hi            a[mid]=23 == 23: found, return 5

Each step either finds the target or makes the bracket strictly smaller -- that
"strictly" is what guarantees the loop ends. When the bracket is empty, the target
is not there.

Pick one bracket convention and keep it everywhere. This repo uses **half-open**
[lo, hi): lo is the first candidate, hi is one past the last. The empty list is
lo == hi == 0 with no special case, the loop runs while lo < hi, and "the right half"
and "the left half" of [lo, hi) around mid are [mid+1, hi) and [lo, mid).

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(log n) per query on any sorted, indexable sequence -- including ones that
       are not stored at all. It only needs `len(a)` and `a[i]`, so `range(10**12)`
       works, and test_binary_search.py checks that it does.
Costs: sorted input; random access; with duplicates it finds *a* match, not the
       first (that is the next file's job).

The classic bug is the bracket update. Mixing conventions -- half-open loop
condition, closed-interval updates -- gives either an infinite loop (setting
`hi = mid` under a convention where the bracket does not shrink when lo and mid
coincide) or a skipped element (setting `hi = mid - 1` when hi is exclusive, which
throws away a[mid - 1] unchecked). The contract's
`test_every_element_and_every_gap_for_small_sizes` tries every position in every
length up to 33, so either one fails there.

The famous second bug cannot happen in Python but can in all the others: computing
`(lo + hi) / 2` in fixed-width ints overflows once lo + hi passes 2^31. Joshua Bloch
found it in 2006, in Java's own `Arrays.binarySearch`, where it had sat for about
nine years; the fix is `lo + (hi - lo) / 2`. Python ints do not overflow, so
`(lo + hi) // 2` is safe here -- and worth writing the other way anyway when porting.

Time:  O(log n); O(1) best case (target in the middle)
Space: O(1) -- written as a loop. A recursive version is O(log n) stack.

Where this shows up
-------------------
Every sorted index: database B-tree pages are searched with it, `git bisect` is it
applied to commit history, and "binary search on the answer" -- find the smallest x
for which some yes/no test passes -- is one of the most reused ideas in algorithm
design. Python's version is the `bisect` module, which only gives the bounds of the
next file; see STDLIB.md for the others.

The idea was mentioned by John Mauchly in the 1946 Moore School Lectures; the usual
account (Knuth's) is that versions working for every n, not only one less than a
power of two, were not published until 1960. Jon Bentley's "Programming Pearls"
reports that most professional programmers he asked could not write a correct one.

Python syntax this file needs
-----------------------------
**`//` for the midpoint.** `(lo + hi) / 2` is a float, and a float is not an index.

**Read `a[mid]` once per step.** Store it in a local and compare the local against
the target -- three-way, ==, then < or >. Reading `a[mid]` again for each comparison
is correct and doubles the work the probe-counting hook measures.

**No slices.** `a[mid + 1:]` is a new list, copied, so a binary search that
recurses on slices is O(n) per call -- correct answers, linear cost, and the
contract's probe counter catches it. Move lo and hi instead.

**`len(a)` and `a[i]` only.** Do not call `list` methods on `a`; it may be a `range`
or any other sequence.
"""


def binary_search(a, target) -> int:
    """Index of *an* element equal to `target` in the sorted sequence `a`, or -1.

    O(log n). With duplicates, which matching index comes back is unspecified --
    use lower_bound in binary_search_bounds.py for the first.
    """
    # TODO: implement. Keep a half-open bracket [lo, hi), starting as the whole
    # sequence. While it is not empty: take the middle index, read that element
    # once, and compare it with target. Equal -- return mid. Smaller than target --
    # the target can only be right of mid, so move lo past it. Larger -- the target
    # can only be left of mid, so pull hi in to mid. If the bracket empties, return
    # -1.
    #
    # Check each update against the convention: after it, is every index that
    # could still hold the target inside [lo, hi), and is mid itself outside it?
    raise NotImplementedError("TODO: implement")
