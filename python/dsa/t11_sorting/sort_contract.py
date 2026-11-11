"""Every behaviour all eight sorts must share, written once.

Each sort's test file is `class XTest(SortContract, unittest.TestCase)` with
`sort = staticmethod(x_sort)`, and inherits every case below. Same mixin pattern as
t09_graphs/graph_contract.py: the contract is not itself a TestCase, so unittest
never runs it on its own against a `sort` that is None.

Why `staticmethod`
------------------
A plain function stored as a class attribute becomes a *method* when read through
an instance: `self.sort(a)` would call `bubble_sort(self, a)` and try to sort the
test case. `staticmethod(...)` switches that binding off, so `self.sort(a)` is
`bubble_sort(a)`. It is the one line in each test file that is easy to get wrong.

The contract
------------
Every sort here has the shape of `list.sort`:

    x_sort(a, key=None) -> None

It reorders `a` **in place** and returns None. `key`, when given, is a function
from element to the value to order by; None means "the element itself". Ties keep
whatever order the algorithm leaves them in -- unless the sort is stable, see below.

The hook that makes this pull its weight
----------------------------------------
Every case asserts through `assert_sorted(before, after, key)`. Here it checks the
two things every sort promises: the output is a permutation of the input, and it is
in non-decreasing key order.

`StableSortContract` overrides it to demand one thing more: the output must equal
`sorted(before, key=key)` exactly. Python's built-in sort is stable, so that single
comparison checks that every pair of equal keys kept its original relative order.
The five stable sorts (bubble, insertion, merge, counting, radix) inherit from it,
and every inherited case -- including the 1000 random lists at the bottom -- then
silently proves stability too. The three unstable ones (selection, quick, heap)
stay on the plain contract, and the class each test file inherits from is the
chapter's stable/unstable table, written as code.

Most cases sort *records*, `(key, serial)` pairs ordered by `key=first`, rather than
bare ints. Bare ints cannot show stability -- two 5s are indistinguishable -- and a
sort that compares whole records instead of calling `key` would quietly use the
serial as a tie-breaker and look stable when it is not.

Not a catalogue item and never run on its own.
"""

import itertools
import random


def first(record):
    """The key for (key, serial) records."""
    return record[0]


def records(keys) -> list[tuple[int, int]]:
    """Tag each key with its position, so equal keys stay distinguishable."""
    return [(k, i) for i, k in enumerate(keys)]


class CountingKey:
    """A key function that counts how often it is called.

    Every comparison a sort makes costs it two calls, so the count is a
    deterministic stand-in for running time -- a quadratic sort fails a bound
    check here instead of making the suite slow and passing anyway.
    """

    def __init__(self, key=None) -> None:
        self.calls = 0
        self._key = key if key is not None else (lambda x: x)

    def __call__(self, x):
        self.calls += 1
        return self._key(x)


class WriteCountingList(list):
    """A list that counts element writes -- `a[i] = x`, one per index.

    Subclassing `list` and overriding `__setitem__` is enough: every `a[i] = x`
    and both halves of `a[i], a[j] = a[j], a[i]` go through it. A slice
    assignment counts one per element written.
    """

    def __init__(self, items) -> None:
        super().__init__(items)
        self.writes = 0

    def __setitem__(self, index, value) -> None:
        if isinstance(index, slice):
            self.writes += len(range(*index.indices(len(self))))
        else:
            self.writes += 1
        super().__setitem__(index, value)


class SortContract:
    sort = None
    # Element counts for the volume cases. The quadratic sorts lower this, which is
    # the chapter's complexity table, written as code.
    volume = 50_000
    # Radix sort turns this off: it only handles non-negative keys.
    supports_negatives = True
    # Counting and radix sort turn this off: they need int keys, not just keys that
    # can be compared.
    comparison_based = True

    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------

    def assert_sorted(self, before: list, after: list, key=None) -> None:
        """A permutation of the input, in non-decreasing key order.

        Overridden by StableSortContract to require the stable order exactly.
        """
        k = key if key is not None else (lambda x: x)
        self.assertEqual(len(before), len(after), "length changed")
        # Permutation: the same multiset. Elements here are always comparable, so
        # sorting both and comparing is the cheapest check that nothing was
        # duplicated, dropped or overwritten.
        self.assertEqual(sorted(before), sorted(after), "not a permutation of the input")
        for i in range(1, len(after)):
            if k(after[i - 1]) > k(after[i]):
                self.fail(f"out of order at {i - 1}..{i}: {after[i - 1]!r} > {after[i]!r}")

    def check(self, items: list, key=None) -> None:
        """Sort a copy of `items` and assert on it, including the return value."""
        a = list(items)
        result = self.sort(a) if key is None else self.sort(a, key=key)
        # The `sorted()` vs `.sort()` distinction: these sort in place, so they
        # return None. Returning the list invites `a = x_sort(a)`, and returning a
        # *new* list means the caller's list was never touched.
        self.assertIsNone(result, "sorts in place, so it returns None")
        self.assert_sorted(items, a, key)

    # ------------------------------------------------------------------
    # Tiny inputs
    # ------------------------------------------------------------------

    def test_empty(self):
        # The loop bounds that go wrong first: range(n - 1) at n = 0, a pivot
        # chosen from an empty range, a max() of nothing.
        self.check([])

    def test_one_element(self):
        self.check([7])

    def test_two_elements_both_ways(self):
        self.check([1, 2])
        self.check([2, 1])
        self.check([3, 3])

    def test_every_permutation_of_six(self):
        # All 720 orderings. Exhaustive at this size, so an off-by-one at either end
        # of a range -- the last element never compared, the first never moved --
        # cannot hide behind a lucky input.
        for p in itertools.permutations(range(6)):
            self.check(list(p))

    def test_every_arrangement_with_duplicates(self):
        # Every distinct ordering of a multiset, as records so stable sorts are held
        # to the exact order. Duplicates are where partition schemes and merge
        # tie-breaks go wrong.
        for p in set(itertools.permutations([1, 1, 2, 2, 2, 3])):
            self.check(records(p), key=first)

    # ------------------------------------------------------------------
    # In place
    # ------------------------------------------------------------------

    def test_sorts_the_callers_list_not_a_copy(self):
        # The Python-specific bug. Inside the function, `a = merged` rebinds the
        # local name and leaves the caller's list exactly as it was; `a[:] = merged`
        # writes into it. The first passes every test that inspects the return
        # value and fails this one.
        a = [3, 1, 2]
        alias = a
        self.assertIsNone(self.sort(a))
        self.assertIs(alias, a)
        self.assertEqual([1, 2, 3], alias)

    # ------------------------------------------------------------------
    # Shapes
    # ------------------------------------------------------------------

    def test_already_sorted(self):
        self.check(list(range(50)))

    def test_reversed(self):
        self.check(list(range(50, 0, -1)))

    def test_all_equal(self):
        # As records: every key ties, so a stable sort must change nothing at all.
        self.check(records([4] * 40), key=first)

    def test_few_distinct_values(self):
        rng = random.Random(11)
        self.check(records(rng.randint(0, 2) for _ in range(200)), key=first)

    def test_negative_values(self):
        if not self.supports_negatives:
            self.skipTest("this sort only takes non-negative keys")
        self.check([3, -1, 0, -7, 12, -1, 5, -100, 0])

    # ------------------------------------------------------------------
    # The key
    # ------------------------------------------------------------------

    def test_key_is_used_and_not_the_whole_element(self):
        # Records whose serials run *against* the keys. A sort that compares whole
        # tuples instead of calling key would still put them in key order -- and
        # would order the ties by serial, which the stable contract catches.
        items = [(2, 9), (1, 8), (2, 7), (0, 6), (1, 5), (2, 4)]
        self.check(items, key=first)

    def test_key_can_reverse_the_order(self):
        # Descending via the key, with keys that stay non-negative for radix sort.
        self.check(list(range(30)), key=lambda x: 100 - x)

    def test_strings(self):
        if not self.comparison_based:
            self.skipTest("this sort needs int keys")
        self.check(["pear", "apple", "fig", "banana", "apple", "cherry"])
        self.check(["pear", "apple", "fig", "banana", "kiwi"], key=len)

    # ------------------------------------------------------------------
    # Volume
    # ------------------------------------------------------------------

    def test_volume_random(self):
        rng = random.Random(2026)
        self.check([rng.randrange(-1000, 1000) if self.supports_negatives
                    else rng.randrange(2000) for _ in range(self.volume)])

    def test_volume_sorted(self):
        # The input that turns a first-element-pivot quicksort quadratic -- and,
        # in Python, kills it on the recursion limit long before it gets slow.
        self.check(list(range(self.volume)))

    def test_volume_reversed(self):
        self.check(list(range(self.volume, 0, -1)))

    # ------------------------------------------------------------------
    # Mixed traffic
    # ------------------------------------------------------------------

    def test_a_thousand_random_lists(self):
        # The most useful test in the file. 1000 lists, lengths 0..30, keys from a
        # range of ten so ties are everywhere -- about 15,000 elements placed, each
        # list checked against sorted() through the hook. Seeded, so a failure
        # reproduces: print `items` at the failing iteration to get the input.
        rng = random.Random(1945)
        lo = -5 if self.supports_negatives else 0
        for _ in range(1000):
            items = records(rng.randint(lo, lo + 9) for _ in range(rng.randint(0, 30)))
            self.check(items, key=first)


class StableSortContract(SortContract):
    """The contract, plus: equal keys keep their original relative order."""

    def assert_sorted(self, before: list, after: list, key=None) -> None:
        super().assert_sorted(before, after, key)
        # sorted() is stable, so for any input there is exactly one stable result
        # and this is it. A sort that is correct but unstable fails here, on
        # whichever inherited case first has a tie whose order it swapped.
        self.assertEqual(sorted(before, key=key), after, "equal keys changed order")
