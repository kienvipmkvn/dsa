"""What linear search and binary search must both do, written once.

Same mixin pattern as t09_graphs and t11_sorting: `class XTest(SearchContract,
unittest.TestCase)` with `search = staticmethod(x_search)` inherits every case.

The contract
------------
    x_search(a, target) -> int

Returns an index i with `a[i] == target`, or -1 if there is none. The input is
always sorted ascending in these shared cases -- binary search requires it, and
linear search does not care -- so one suite covers both. (linear_search's own test
file adds the unsorted inputs that only it can handle.)

The hook that makes this pull its weight
----------------------------------------
Every search runs on a `ProbeList`, a list that counts how many elements were read,
and every case asserts through `assert_found(a, target, got, probes)`. Here it
checks the answer: -1 exactly when the target is absent, and otherwise an index that
really holds the target.

The two subclasses override it with the one thing each of them promises on top:

  * linear search must return the **first** occurrence -- `list.index`'s answer --
    which binary search cannot promise without extra work (that is
    binary_search_bounds.py's job).
  * binary search must read at most about 2 log2(n) elements. That turns every
    inherited case, including the 2000 random queries at the bottom, into a check
    that the search really halves -- a linear scan dressed up as a binary search
    gets every answer right and fails here.

Not a catalogue item and never run on its own.
"""

import random


class ProbeList(list):
    """A list that counts element reads -- one per `a[i]`, n per slice of length n.

    Overriding `__getitem__` catches every indexed read the search makes. Slices are
    counted by their length because slicing *is* reading that many elements: a
    "binary search" that recurses on `a[mid:]` copies half the list at every step,
    which is O(n), and the count says so.
    """

    def __init__(self, items) -> None:
        super().__init__(items)
        self.probes = 0

    def __getitem__(self, index):
        result = super().__getitem__(index)
        self.probes += len(result) if isinstance(index, slice) else 1
        return result

    def __iter__(self):
        # `for x in a` does not go through __getitem__ for a list, so count it here:
        # iterating reads every element it yields.
        for x in super().__iter__():
            self.probes += 1
            yield x


class SearchContract:
    search = None

    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------

    def assert_found(self, items: list, target, got: int, probes: int) -> None:
        """A correct answer for `target` in `items`. Overridden to check more."""
        self.assertIsInstance(got, int, "the result is an index or -1")
        if target in items:
            self.assertTrue(0 <= got < len(items), f"{target!r} is present, got {got}")
            self.assertEqual(target, items[got], f"items[{got}] is not {target!r}")
        else:
            self.assertEqual(-1, got, f"{target!r} is absent")

    def check(self, items: list, target) -> None:
        a = ProbeList(items)
        got = self.search(a, target)
        probes = a.probes  # captured first: the comparison below reads `a` too
        self.assertEqual(items, list(a), "the search must not modify the list")
        self.assert_found(items, target, got, probes)

    # ------------------------------------------------------------------
    # Empty and tiny
    # ------------------------------------------------------------------

    def test_empty(self):
        # The loop that runs zero times. A binary search that computes mid before
        # checking for an empty range reads a[0] here and raises IndexError.
        self.check([], 5)

    def test_one_element(self):
        self.check([5], 5)
        self.check([5], 4)
        self.check([5], 6)

    def test_two_elements(self):
        for target in (0, 1, 2, 3, 4):
            self.check([1, 3], target)

    # ------------------------------------------------------------------
    # Every position, every gap
    # ------------------------------------------------------------------

    def test_every_element_and_every_gap_for_small_sizes(self):
        # Even numbers 0, 2, ..., 2(n-1), for every n from 0 to 33. Every even
        # target is present at a known index; every odd one, and -1 and 2n, falls in
        # a gap. Exhaustive at these sizes, so the off-by-ones -- the first element,
        # the last, a gap at either end, a length one short of a power of two --
        # have nowhere to hide.
        for n in range(34):
            items = list(range(0, 2 * n, 2))
            for target in range(-1, 2 * n + 1):
                self.check(items, target)

    # ------------------------------------------------------------------
    # Duplicates
    # ------------------------------------------------------------------

    def test_duplicates(self):
        items = [1, 2, 2, 2, 2, 3, 5, 5]
        for target in range(7):
            self.check(items, target)

    def test_all_equal(self):
        self.check([7] * 50, 7)
        self.check([7] * 50, 6)
        self.check([7] * 50, 8)

    # ------------------------------------------------------------------
    # Other values
    # ------------------------------------------------------------------

    def test_negatives(self):
        items = [-50, -7, -3, 0, 4, 9]
        for target in (-50, -7, -4, 0, 9, 10, -51):
            self.check(items, target)

    def test_strings(self):
        # Nothing here is specific to ints: anything with == and < works.
        items = ["apple", "banana", "cherry", "fig", "kiwi"]
        for target in items + ["avocado", "zucchini", "", "aardvark"]:
            self.check(items, target)

    # ------------------------------------------------------------------
    # Volume
    # ------------------------------------------------------------------

    def test_a_hundred_thousand_elements(self):
        rng = random.Random(1946)
        n = 100_000
        items = list(range(0, 2 * n, 2))
        targets = [0, 2 * (n - 1), -1, 2 * n]
        targets += [rng.randrange(-5, 2 * n + 5) for _ in range(20)]
        for target in targets:
            self.check(items, target)

    # ------------------------------------------------------------------
    # Mixed traffic
    # ------------------------------------------------------------------

    def test_two_thousand_random_queries(self):
        # The most useful test in the file: random sorted lists of length 0..40 with
        # values from 0..19 -- so duplicates are everywhere and some lists are all
        # one value -- and a random target from just outside that range. Seeded, so
        # a failure reproduces.
        rng = random.Random(1960)
        for _ in range(2000):
            items = sorted(rng.randint(0, 19) for _ in range(rng.randint(0, 40)))
            self.check(items, rng.randint(-1, 20))
