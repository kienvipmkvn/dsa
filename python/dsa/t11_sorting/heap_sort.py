"""Heap Sort  [algorithm]

The problem
-----------
Merge sort: n log n guaranteed, O(n) extra memory. Quick sort: in place, n log n on
average -- and n^2 if the pivots go wrong, which an adversary who knows your pivot
rule can arrange on purpose. Some workloads can afford neither: a kernel sorting
inside an interrupt handler with no allocator, or a server sorting input an
attacker controls. They want **in place and guaranteed n log n**, both at once.

Go back to selection sort. Its idea was right: find the largest remaining element,
put it at the end, repeat. What made it n^2 was *finding* the largest -- a fresh
O(n) scan every time, which learns nothing from the scan before.

The observation: chapter 7 already built a structure that hands back its maximum
in O(log n) per removal and costs O(n) to build -- a binary heap. Selection sort
with a heap instead of a scan is n log n. And the heap does not need to live
anywhere else: a heap is an array with an ordering rule on its indexes, and the
list being sorted is an array. Build the heap *in the list*. Then each removal
frees up the last slot of the heap at exactly the moment the removed maximum needs
somewhere to go -- the slot at the end of the list.

What it costs: stability, and speed in practice. Sifting jumps between index i and
2i+1, all over the array, so it uses the CPU cache far worse than quick sort's
linear sweeps and is typically a few times slower on real hardware despite the
better guarantee. Its niche is the guarantee, not the speed.

What it is
----------
A *max*-heap, 0-based: the children of index i are 2i+1 and 2i+2, its parent is
(i-1)//2, and every parent's key is >= its children's.

    phase 1, heapify -- sift down every internal node, from the last one back to 0:
        [ 3  1  4  1  5  9  2 ]  ->  [ 9  5  4  1  1  3  2 ]   max at the front

    phase 2, repeat until one element is left:
        swap the root (the max) with the last heap slot;  the heap shrinks by one
        sift the new root down within the shrunken heap

        [ 9  5  4  1  1  3  2 ]
        [ 2  5  4  1  1  3 | 9 ]   swapped, 9 is final
        [ 5  2  4  1  1  3 | 9 ]   ...sifting 2 down
        [ 5  3  4  1  1  2 | 9 ]
        heap               | sorted, and growing leftwards

Sift down is the one operation: compare a node with its larger child, swap if the
child is bigger, continue from the child's position, stop when it is not.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(n log n) worst case, O(1) extra memory -- the only sort in this chapter
       with both. No recursion needed at all.
Costs: not stable; poor cache behaviour; no fast path for sorted input.

The classic bug is the heap boundary in phase 2. Sift down must only look at
children *inside the shrinking heap* -- index < end, not < len(a). Get it wrong and
the sift pulls a sorted maximum back into the heap; the output usually comes out
nearly sorted with a few large elements in the wrong place.
`test_every_permutation_of_six` catches it within the first dozen inputs.

The second is a min-heap. A min-heap puts the smallest element at the root, and
swapping it to the end sorts the list *descending*. Ascending needs a max-heap.

Time:  O(n log n) best, average and worst. Building the heap bottom-up is O(n).
Space: O(1) extra
Stable: no

Where this shows up
-------------------
Introsort, behind C++'s `std::sort`, falls back to heap sort when quick sort's
recursion gets too deep -- that fallback is what makes `std::sort`'s worst case
n log n. The Linux kernel's generic `sort()` is a heap sort, because it must not
allocate and must not degrade. `heapq.nsmallest` and partial sorts ("top k of n")
use the same half of the idea. See STDLIB.md.

J. W. J. Williams published it in 1964, introducing the binary heap in the same
paper; Robert Floyd gave the O(n) bottom-up heap construction the same year.

Python syntax this file needs
-----------------------------
**`range(n // 2 - 1, -1, -1)`** counts down from the last internal node to 0
inclusive -- the stop value is exclusive, so it is -1 to include 0.
`range(n - 1, 0, -1)` is the phase 2 loop: n-1 down to 1, the heap's last slot.

**Write sift down as a loop.** It is naturally recursive, and log2(n) deep, so
recursion would be safe -- but the loop is just as short and costs no frames.

**`(i - 1) // 2` vs `i // 2`.** With 0-based indexes the children of i are 2i+1 and
2i+2. Many textbooks use 1-based indexing instead (children 2i and 2i+1, parent
i // 2) -- check which one your chapter 7 heap used, because mixing the two
conventions is the most common way to get a heap that is subtly wrong.
"""


def heap_sort(a: list, key=None) -> None:
    """Sort `a` in place by key(element). Not stable. O(n log n) always, O(1) extra."""
    if key is None:
        key = _identity

    # TODO: implement. Phase 1: turn the whole list into a max-heap by sifting down
    # every node that has a child, from the last such node back to the root.
    # Phase 2: for each `end` from the last index down to 1, swap a[0] with a[end]
    # -- the maximum moves to its final slot -- then sift a[0] down within the heap
    # that is now a[0:end].
    #
    # Write _sift_down first; both phases are a short loop around it.
    raise NotImplementedError("TODO: implement")


def _sift_down(a: list, i: int, end: int, key) -> None:
    """Restore the max-heap rule for the subtree at i, within the heap a[0:end].

    Assumes both of i's subtrees are heaps already; only a[i] may be out of place.
    """
    # TODO: implement. Loop: find i's children (2i+1, 2i+2), keeping only those that
    # are < end. If there are none, stop. Otherwise pick the child with the larger
    # key; if its key is greater than a[i]'s, swap them and continue from the
    # child's index; if not, the heap rule holds and you stop.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
