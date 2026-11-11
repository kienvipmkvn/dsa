"""Linear Search  [algorithm]

The problem
-----------
Find one thing in a pile: the customer whose email is "ana@example.com" in a list
of 50,000 sign-ups, in the order they signed up. Is it there, and where?

There is no trick available, and it is worth being precise about why. The list is
in arrival order, so the position of one email says nothing about the position of
any other. Look at 49,999 of them and miss one, and the one you skipped could be the
answer -- whoever arranged the list could have put it there. So for an *unordered*
list, every correct search has to be prepared to read every element. n reads is not
the cost of a bad algorithm here, it is the cost of the problem.

The observation is therefore not a trick but a decision about when to stop: walk
from the front, compare each element with the target, and **stop at the first
match**. That makes the cost depend on where the target is -- 1 read if it is first,
n if it is last or absent -- and it fixes *which* match you report: the first one,
which is the one callers almost always want.

What it costs: O(n) per question, every question. Ask it once, fine. Ask it a
million times against the same list and you have paid n a million times over for
something you could have paid for once -- by sorting (chapter 11) and using
binary_search.py, or by building a hash set (chapter 5). The break-even is quick:
sorting costs about log2(n) linear searches' worth of work.

What it is
----------
    target 9

    [ 4  7  9  2  9 ]
      ^                 4 != 9
         ^              7 != 9
            ^           9 == 9  -> return 2. The 9 at index 4 is never looked at.

    target 5:  every element read, no match  -> return -1

What it buys, what it costs, and the bug
----------------------------------------
Buys:  works on anything you can walk -- unsorted lists, linked lists, files,
       generators -- with no setup and no extra memory. For small n it is often
       the *fastest* search there is: it reads memory front to back, which the CPU
       prefetches, and makes no unpredictable branches. Below a few dozen elements
       it routinely beats binary search in compiled languages.
Costs: O(n) per query, and it learns nothing from one query for the next.

The classic bug is reporting the last match instead of the first: a loop that keeps
going after a hit and overwrites the answer. It returns a valid index, so a test
that only checks `a[got] == target` passes it. The contract's hook for this file is
stricter -- it demands exactly `list.index`'s answer -- and `test_duplicates`
catches it.

Time:  O(n) worst and average; O(1) best (target at index 0)
Space: O(1)

Where this shows up
-------------------
Everywhere, mostly unnamed: Python's `x in a_list` and `a_list.index(x)`, C++'s
`std::find`, `str.find` for a single character. Every hash table's bucket scan in
chapter 5 is one, over a short chain. The question worth asking of any `in` on a
list inside a loop is whether it should have been a set.

Python syntax this file needs
-----------------------------
**`for i, x in enumerate(a)`** gives you the index and the element together. It is
the idiomatic way to walk a list when you need positions, instead of
`for i in range(len(a))` followed by `a[i]`.

**Returning from inside the loop** is the early exit -- `return i` stops the
function on the spot. If the loop finishes, nothing matched; the line after the loop
is the "not found" answer.

**`-1` as "not found"** is the convention this repo uses in every language. Python's
own `list.index` raises ValueError instead, and `str.find` returns -1 -- the
standard library uses both, which is worth noticing.
"""


def linear_search(a, target) -> int:
    """Index of the first element equal to `target`, or -1. O(n).

    `a` can be any sequence, sorted or not.
    """
    # TODO: implement. Walk a from the front, comparing each element with target
    # using ==, and return the index of the first one that matches. If the walk
    # finishes without a match, return -1.
    raise NotImplementedError("TODO: implement")
