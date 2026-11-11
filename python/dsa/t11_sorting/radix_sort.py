"""Radix Sort  [algorithm]

The problem
-----------
Sort ten million 64-bit IDs, or phone numbers, or IPv4 addresses. Merge sort pays
n log2 n ~ 230 million comparisons for the first. Counting sort, which beat that
floor in the last file, is no help: its cost is one counter per *possible* key, and
there are 2^64 possible IDs.

But counting sort was perfectly happy with keys from 0 to 9. And a big number is
just a short sequence of small ones -- its digits.

The observation, and it is the one that sounds wrong at first: **sort by the last
digit first.** Sort the whole list by the ones digit, then by the tens digit, then
the hundreds, each time with a *stable* sort. After the tens pass, two numbers with
different tens digits are in tens order -- and two with the *same* tens digit are
still in the order the ones pass left them, which is ones order, because the sort
was stable. So after the tens pass the list is sorted by its last two digits. After
the last pass, by all of them.

Sorting most-significant digit first sounds more natural and is much harder: after
sorting by the first digit, the next pass must not mix up the groups it made, so it
has to recurse into each group separately. Least-significant first gets that for
free from stability. Which is why this file is three lines on top of the last one.

What it costs: one counting-sort pass per digit -- d passes of O(n + base) each, so
O(d(n + base)). Linear in n for a fixed key width, but d is not free: it depends on
the *largest* key, so one huge key makes every element pay for its digits. The keys
must be non-negative ints in this version (negatives need their own trick, see
below). And it is only correct because counting sort is stable -- a bug in
counting_sort.py's stability is a bug here, on inputs where the first file passes.

What it is
----------
Least-significant digit first, base 10, built on counting_sort:

    input        [ 170   45   75   90  802   24    2   66 ]
    by ones      [ 170   90  802    2   24   45   75   66 ]
    by tens      [ 802    2   24   45   66  170   75   90 ]
    by hundreds  [   2   24   45   66   75   90  170  802 ]

    digit d of x is  (x // base**d) % base

Each line is a stable sort of the line above by one digit. Look at 802 and 2 in
the "by tens" line: both have tens digit 0, and they kept the order "by ones" put
them in.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(d(n + base)) -- linear in n for keys of bounded size, with no comparisons
       between elements. Stable.
Costs: d passes, decided by the largest key; non-negative int keys only here; an
       O(n) buffer per pass.

The classic bug is the late-binding lambda. The natural way to give each pass its
digit key is a lambda that reads the loop variable. A Python lambda captures the
*variable*, not its value at the moment the lambda was made:

    fs = [lambda: i for i in range(3)]
    [f() for f in fs]        # [2, 2, 2], not [0, 1, 2]

Here each pass's lambda is called immediately, inside the same iteration, so it
does not bite -- it bites the first time someone builds all the digit keys first
and runs the passes afterwards. Know why it is safe before relying on it. (The fix,
when it is needed, is a default argument: `lambda i=i: i` freezes the value.)

The second is the stopping rule. Keep going while the largest key still has a
nonzero digit at or above the current position, not for a fixed number of passes.
A fixed 3 passes sorts every test whose keys are under 1000 and silently stops
sorting at 1000. `test_keys_of_different_lengths` is that case.

Time:  O(d (n + base)), d = number of digits in the largest key
Space: O(n + base)
Stable: yes

Where this shows up
-------------------
Sorting fixed-width integer keys at scale: GPU sorting libraries (CUB's radix sort
is the standard way to sort on a GPU), suffix-array construction, and database
engines sorting on integer columns. In production the base is 256 (one pass per
byte) or 2^11 to 2^16, not 10 -- fewer passes at the price of more counters.
Negative ints are handled by flipping the sign bit so that two's complement sorts
in the right order. See STDLIB.md.

It is older than computers: Herman Hollerith's punched-card tabulators for the 1890
US census sorted cards one column at a time, and card sorters through the 1950s did
least-significant digit first for exactly the reason above. Seward's 1954 thesis
(see counting_sort.py) put it on a computer.

Python syntax this file needs
-----------------------------
**Building on the previous file.** `from dsa.t11_sorting.counting_sort import
counting_sort` -- this file's import line, already written below. Radix sort is
not a different algorithm to counting sort, it is counting sort run d times with a
different key each time.

**`exp` steps 1, 10, 100, ...** -- `exp *= base` at the bottom of the loop. Python
ints never overflow, so `exp` can pass 10^20 without the wraparound that would end
the loop early in C# or C++.

**Validate before sorting.** A negative key is a ValueError, and it has to be raised
before the first pass changes anything -- `test_negative_keys_are_rejected` checks
that the list is untouched afterwards.
"""

from dsa.t11_sorting.counting_sort import counting_sort


def radix_sort(a: list, key=None, base: int = 10) -> None:
    """Sort `a` in place by key(element), where every key is a non-negative int.

    Stable. O(d(n + base)), d the number of base-`base` digits in the largest key.
    Raises ValueError for a negative key, before changing anything.
    """
    if key is None:
        key = _identity

    # TODO: implement. Return at once for an empty list. Find the largest key, and
    # raise ValueError if any key is negative -- both before touching `a`.
    #
    # Then, with exp starting at 1: while the largest key still has a digit at
    # position exp, counting_sort the list by that digit of each element's key,
    # and multiply exp by base. Use the digit formula from the header diagram.
    raise NotImplementedError("TODO: implement")


def _identity(x):
    return x
