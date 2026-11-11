import random
import unittest

from dsa.t12_searching.linear_search import linear_search
from dsa.t12_searching.search_contract import SearchContract


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("linear_search.py is not implemented yet")
# The shared contract, strengthened to demand the *first* match, plus the unsorted
# inputs that only a linear search can handle.
class LinearSearchTest(SearchContract, unittest.TestCase):
    search = staticmethod(linear_search)

    def assert_found(self, items, target, got, probes):
        """The shared checks, plus: exactly list.index's answer, and early exit.

        Every inherited case now checks both -- the duplicates cases are where a
        loop that keeps going and reports the last match fails.
        """
        super().assert_found(items, target, got, probes)
        if target in items:
            first = items.index(target)
            self.assertEqual(first, got, "not the first occurrence")
            # Stopping at the first match: it reads exactly first + 1 elements.
            self.assertLessEqual(probes, first + 1, "kept reading after a match")
        else:
            self.assertLessEqual(probes, len(items), "read past the end")

    def test_unsorted(self):
        items = [9, 4, 7, 1, 9, 3, 0]
        for target in range(-1, 11):
            self.check(items, target)

    def test_random_unsorted_lists(self):
        rng = random.Random(2006)
        for _ in range(1000):
            items = [rng.randint(0, 9) for _ in range(rng.randint(0, 25))]
            self.check(items, rng.randint(-1, 10))

    def test_works_on_any_sequence(self):
        # Nothing list-specific: a tuple, a string, a range.
        self.assertEqual(2, linear_search((5, 6, 7), 7))
        self.assertEqual(1, linear_search("hello", "e"))
        self.assertEqual(-1, linear_search("hello", "z"))
        self.assertEqual(40, linear_search(range(100), 40))

    def test_compares_with_equality_not_identity(self):
        # `is` checks whether two names are the *same object*; `==` checks whether
        # two values are equal. A search that uses `is` finds small ints by accident
        # (CPython caches -5..256) and misses these.
        items = [[1, 2], [3, 4]]
        self.assertEqual(1, linear_search(items, [3, 4]))
        big = 10**20
        self.assertEqual(0, linear_search([big + 0], int("1" + "0" * 20)))


if __name__ == "__main__":
    unittest.main()
