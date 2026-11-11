import math
import random
import unittest

from dsa.t11_sorting.merge_sort import merge_sort
from dsa.t11_sorting.sort_contract import CountingKey, StableSortContract


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("merge_sort.py is not implemented yet")
# The whole stable contract, plus the guarantee merge sort exists for: n log n on
# every input, not just on average.
class MergeSortTest(StableSortContract, unittest.TestCase):
    sort = staticmethod(merge_sort)

    def assert_n_log_n(self, items: list) -> None:
        # Merge sort makes at most n*ceil(log2 n) comparisons, two key calls each.
        # A merge that rescans, or a split that is not in the middle, blows through
        # this long before it gets noticeably slow.
        n = len(items)
        k = CountingKey()
        a = list(items)
        merge_sort(a, key=k)
        self.assertEqual(sorted(items), a)
        self.assertLessEqual(k.calls, 2 * n * math.ceil(math.log2(n)) + 2 * n)

    def test_n_log_n_on_random_sorted_reversed_and_equal(self):
        rng = random.Random(1945)
        n = 4096
        self.assert_n_log_n([rng.randrange(n) for _ in range(n)])
        self.assert_n_log_n(list(range(n)))
        self.assert_n_log_n(list(range(n, 0, -1)))
        self.assert_n_log_n([1] * n)

    def test_odd_lengths_split_cleanly(self):
        # Lengths that do not halve evenly, all the way down. Catches a midpoint
        # that leaves one half empty -- infinite recursion -- or a pair of ranges
        # that drops or repeats the element at mid.
        for n in (3, 5, 7, 9, 31, 33, 127, 1001):
            self.check(list(range(n, 0, -1)))


if __name__ == "__main__":
    unittest.main()
