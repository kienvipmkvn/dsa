"""Binary Search Bounds (lower/upper)  [algorithm]

The problem
-----------
A sorted log of 10 million timestamped requests. The questions anyone actually asks
of it:

    "the first request at or after 09:00"            -- where does a range start?
    "every request between 09:00 and 09:15"           -- where do both ends fall?
    "how many requests at exactly 09:00:00?"          -- how wide is a run of equals?
    "where does this new request go, to keep it sorted?"

binary_search.py answers none of them. It answers "is this exact value here?" and,
when there are duplicates, returns whichever copy it happened to land on -- not the
first, not the last, just one. For 09:00:00 with 4,000 requests on it, that is an
index somewhere in the middle of the run. And when the value is absent, -1 throws
away the one fact the search actually found: *where it would have been*.

The obvious repair is to find any match with binary search, then walk left to the
start of the run. That is O(log n + run length) -- and a run can be the whole list.

The observation: stop asking "is a[mid] equal to x?" and ask a yes/no question that
is **false for a while and then true for the rest of the list** -- "is a[mid] >= x?".
In a sorted list it is: every element before some point answers no, every element
from it on answers yes. The answer is that point, the boundary. Binary search finds
a boundary just as well as it finds a value -- each probe tells you which side of
the boundary mid is on -- and it never exits early, because "equal" is not a special
case any more. So it is always exactly log2(n) steps, and it always returns an
index, never -1.

    lower_bound(a, x)  = first index whose element is >= x
    upper_bound(a, x)  = first index whose element is >  x

and everything above falls out of those two:

    first occurrence of x         lower_bound, if that slot holds x
    how many copies of x          upper_bound - lower_bound
    everything in [x, y)          a[lower_bound(x) : lower_bound(y)]
    where to insert x             lower_bound (before equals) or upper_bound (after)

What it costs: nothing beyond binary search's own costs -- sorted input and random
access. The one thing you lose is the early exit on a hit; the bounds always run all
log2(n) steps. That is cheap, and it is why some libraries (C++'s
`std::binary_search`, for one) do not bother with a separate equality search at all.

What it is
----------
    a = [ 1  3  3  3  5  8 ]      x = 3
          F  T  T  T  T  T        a[i] >= 3?   boundary at 1  -> lower_bound = 1
          F  F  F  F  T  T        a[i] >  3?   boundary at 4  -> upper_bound = 4
    copies of 3: 4 - 1 = 3

    x = 4 (absent): both bounds are 4 -- the slot where 4 would go. Equal bounds
    are how "absent" is spelled here.

The loop keeps a half-open bracket [lo, hi) that always contains the boundary:
everything left of lo is known false, everything from hi on is known true. When the
bracket closes, lo == hi is the boundary.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  every question above in O(log n), duplicates and absent values included, with
       one loop that has no equality case to get wrong.
Costs: sorted input and random access, as always.

The classic bug is in the update when the predicate is true. a[mid] answering yes
means mid *might be* the boundary, so mid has to stay a candidate: hi = mid, not
mid - 1. Throw it away and the answer is off by one whenever mid was exactly the
boundary -- `test_every_x_against_bisect` checks every x around every list up to
length 12, which leaves no boundary untested.

The second is that the two functions differ by **one character**: `<` versus `<=` in
the comparison that decides which way to go. Writing them as copies, getting one
right and one wrong, is the usual result; `test_count_of_each_value` notices,
because a count of 0 or a negative count is wrong in a way no single bound is.

Time:  O(log n), always -- there is no early exit
Space: O(1)

Where this shows up
-------------------
Python's `bisect.bisect_left` and `bisect_right` *are* these two functions, and
the tests use them as the model. C++ ships `std::lower_bound`, `upper_bound` and
`equal_range`; Rust has `partition_point`, which takes the predicate directly; Go's
`sort.Search(n, f)` is the same idea. Range queries on any sorted index (database
range scans, time-series windows), and the "where does it go" half of insertion sort
and of every sorted container's insert. See STDLIB.md for how C# and Java spell it.

Python syntax this file needs
-----------------------------
**`hi=None` as a default**, replaced with `len(a)` inside -- the same idiom as
`key=None` in chapter 11, and for the same reason: the default has to depend on the
argument, and a default is evaluated once at `def` time. Written out below.

**Raising for a bad lo.** `bisect` raises `ValueError` for a negative lo; so does
this. Written out below too -- it is the precondition, not the exercise.

**One function body, two predicates.** Once both pass, it is natural to want one
private helper that takes the comparison as a parameter. Fine -- but write both out
first. Seeing the two loops side by side, identical but for one character, is the
lesson of the file.
"""


def lower_bound(a, x, lo: int = 0, hi: int | None = None) -> int:
    """First index i in [lo, hi) with a[i] >= x, or hi if there is none.

    `a[lo:hi]` must be sorted. Same answer as `bisect.bisect_left`. O(log n).
    """
    if lo < 0:
        raise ValueError("lo must be non-negative")
    if hi is None:
        hi = len(a)

    # TODO: implement. While the bracket [lo, hi) is not empty: look at the middle
    # element. If it is *less than* x, the boundary is strictly to its right, so
    # move lo past mid. Otherwise mid is a candidate for the boundary itself, so it
    # stays: pull hi in to mid. When lo meets hi, that index is the answer.
    #
    # No equality check, no early return, no -1.
    raise NotImplementedError("TODO: implement")


def upper_bound(a, x, lo: int = 0, hi: int | None = None) -> int:
    """First index i in [lo, hi) with a[i] > x, or hi if there is none.

    `a[lo:hi]` must be sorted. Same answer as `bisect.bisect_right`. O(log n).
    """
    if lo < 0:
        raise ValueError("lo must be non-negative")
    if hi is None:
        hi = len(a)

    # TODO: implement. The same loop as lower_bound, with one change: an element
    # *equal* to x now belongs to the left, false side too -- move lo past mid when
    # the middle element is less than or equal to x.
    raise NotImplementedError("TODO: implement")


def count_equal(a, x) -> int:
    """How many elements of the sorted `a` equal x. O(log n), however many there are."""
    # Composition, not an exercise -- the run of x's is exactly [lower, upper).
    return upper_bound(a, x) - lower_bound(a, x)
