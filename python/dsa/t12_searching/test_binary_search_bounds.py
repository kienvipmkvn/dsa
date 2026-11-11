import bisect
import random
import unittest

from dsa.t12_searching.binary_search_bounds import count_equal, lower_bound, upper_bound
from dsa.t12_searching.search_contract import ProbeList


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("binary_search_bounds.py is not implemented yet")
# A different signature from the other two files, so no shared contract: these are
# checked against `bisect`, which implements exactly these two functions in C.
class BinarySearchBoundsTest(unittest.TestCase):
    # ------------------------------------------------------------------
    # Helper
    # ------------------------------------------------------------------

    def assert_bounds(self, items: list, x, lo: int = 0, hi=None) -> None:
        """Both bounds equal bisect's, and each read at most log2(n)+1 elements.

        Every case goes through this. The read budget is tighter than binary
        search's: the bounds have no equality test, so one read per step is all a
        correct version needs.
        """
        span = (len(items) if hi is None else hi) - lo
        budget = max(span, 0).bit_length() + 1
        for mine, model in ((lower_bound, bisect.bisect_left),
                            (upper_bound, bisect.bisect_right)):
            a = ProbeList(items)
            args = (lo,) if hi is None else (lo, hi)
            got = mine(a, x, *args)
            expected = model(items, x, *args)
            where = f"{mine.__name__}({items}, {x!r}, lo={lo}, hi={hi})"
            self.assertEqual(expected, got, where)
            self.assertLessEqual(a.probes, budget, f"{where} read {a.probes} elements")

    # ------------------------------------------------------------------
    # Empty and tiny
    # ------------------------------------------------------------------

    def test_empty(self):
        # Both bounds of anything in an empty list are 0 -- an index, not -1.
        self.assert_bounds([], 5)
        self.assertEqual(0, lower_bound([], 5))
        self.assertEqual(0, upper_bound([], 5))

    def test_one_element(self):
        for x in (4, 5, 6):
            self.assert_bounds([5], x)

    # ------------------------------------------------------------------
    # Every boundary
    # ------------------------------------------------------------------

    def test_every_x_against_bisect(self):
        # Every list of length 0..12 drawn from a small alphabet with runs, and every
        # x from below the smallest to above the largest. The off-by-one from
        # throwing mid away has no position left to hide in.
        rng = random.Random(1946)
        for n in range(13):
            for _ in range(20):
                items = sorted(rng.randint(0, 4) for _ in range(n))
                for x in range(-1, 6):
                    self.assert_bounds(items, x)

    def test_the_diagram(self):
        a = [1, 3, 3, 3, 5, 8]
        self.assertEqual(1, lower_bound(a, 3))
        self.assertEqual(4, upper_bound(a, 3))
        self.assertEqual(4, lower_bound(a, 4))
        self.assertEqual(4, upper_bound(a, 4))
        self.assertEqual(0, lower_bound(a, 0))
        self.assertEqual(6, upper_bound(a, 9))

    def test_all_equal(self):
        a = [7] * 40
        self.assertEqual(0, lower_bound(a, 7))
        self.assertEqual(40, upper_bound(a, 7))
        self.assert_bounds(a, 6)
        self.assert_bounds(a, 8)

    # ------------------------------------------------------------------
    # What the bounds are for
    # ------------------------------------------------------------------

    def test_count_of_each_value(self):
        # upper - lower. Gets the "one character" bug: a pair of bounds that agree
        # with each other on the wrong side produces counts of 0, or negative.
        a = [1, 2, 2, 4, 4, 4, 4, 9]
        for x, expected in ((0, 0), (1, 1), (2, 2), (3, 0), (4, 4), (9, 1), (10, 0)):
            self.assertEqual(expected, count_equal(a, x), f"count of {x}")

    def test_inserting_at_either_bound_keeps_the_list_sorted(self):
        rng = random.Random(7)
        a: list[int] = []
        for _ in range(300):
            x = rng.randint(0, 30)
            a.insert(lower_bound(a, x) if rng.random() < 0.5 else upper_bound(a, x), x)
        self.assertEqual(sorted(a), a)

    def test_range_query(self):
        # Everything in [x, y) is a[lower_bound(x) : lower_bound(y)].
        a = list(range(0, 100, 3))
        got = a[lower_bound(a, 10):lower_bound(a, 40)]
        self.assertEqual([x for x in a if 10 <= x < 40], got)

    def test_records_are_ordered_like_tuples(self):
        # Tuples compare element by element, so (5,) sits before every (5, k) and
        # after every (4, k). A sorted list of (key, value) pairs can be
        # range-queried that way with no key function.
        a = [(1, "a"), (3, "b"), (3, "c"), (5, "d")]
        self.assertEqual(1, lower_bound(a, (3,)))
        self.assertEqual(3, lower_bound(a, (4,)))

    # ------------------------------------------------------------------
    # lo and hi
    # ------------------------------------------------------------------

    def test_lo_and_hi_restrict_the_search(self):
        # The answer must land inside [lo, hi] even when the whole-list answer is
        # outside it -- a version that ignores lo or hi returns the latter.
        a = [1, 2, 3, 4, 5, 6, 7, 8, 9]
        for lo in range(0, 10):
            for hi in range(lo, 10):
                for x in (0, 3, 5, 10):
                    self.assert_bounds(a, x, lo, hi)

    def test_negative_lo_is_rejected(self):
        with self.assertRaises(ValueError):
            lower_bound([1, 2], 1, lo=-1)
        with self.assertRaises(ValueError):
            upper_bound([1, 2], 1, lo=-1)

    # ------------------------------------------------------------------
    # Volume
    # ------------------------------------------------------------------

    def test_a_trillion_element_range(self):
        r = range(0, 3 * 10**12, 3)
        self.assertEqual(bisect.bisect_left(r, 10**12), lower_bound(r, 10**12))
        self.assertEqual(bisect.bisect_right(r, 999_999), upper_bound(r, 999_999))

    # ------------------------------------------------------------------
    # Mixed traffic
    # ------------------------------------------------------------------

    def test_three_thousand_random_queries(self):
        # The most useful test in the file: random sorted lists with heavy
        # duplication, random x, random lo and hi, all against bisect.
        rng = random.Random(1960)
        for _ in range(3000):
            items = sorted(rng.randint(0, 9) for _ in range(rng.randint(0, 30)))
            lo = rng.randint(0, len(items))
            hi = rng.randint(lo, len(items))
            x = rng.randint(-1, 10)
            if rng.random() < 0.5:
                self.assert_bounds(items, x)
            else:
                self.assert_bounds(items, x, lo, hi)


if __name__ == "__main__":
    unittest.main()
