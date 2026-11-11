import math
import random
import unittest

from dsa.t11_sorting.quick_sort import _partition, quick_sort
from dsa.t11_sorting.sort_contract import CountingKey, SortContract


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("quick_sort.py is not implemented yet")
# The plain contract -- quick sort is not stable -- plus the inputs that turn a
# careless quick sort quadratic. The contract's test_volume_sorted is one more.
class QuickSortTest(SortContract, unittest.TestCase):
    sort = staticmethod(quick_sort)

    def assert_not_quadratic(self, items: list) -> None:
        # Expected comparisons are about 1.39 n log2 n. The bound is generous, so a
        # correct sort with bad luck passes, and a quadratic one -- about n^2/2
        # comparisons, 4.5 million at n = 3000 -- does not come close.
        n = len(items)
        k = CountingKey()
        a = list(items)
        quick_sort(a, key=k)
        self.assertEqual(sorted(items), a)
        self.assertLessEqual(k.calls, 8 * n * math.log2(n))

    def test_all_equal_is_not_quadratic(self):
        # A two-way partition sends every copy of the pivot to one side, so
        # all-equal input splits n-1 / 0 at every level, random pivot or not. The
        # three-way partition is the fix.
        self.assert_not_quadratic([7] * 3000)

    def test_few_distinct_values_is_not_quadratic(self):
        rng = random.Random(3)
        self.assert_not_quadratic([rng.randint(0, 3) for _ in range(3000)])

    def test_sorted_and_reversed_are_not_quadratic(self):
        # A first- or last-element pivot makes both of these quadratic.
        self.assert_not_quadratic(list(range(3000)))
        self.assert_not_quadratic(list(range(3000, 0, -1)))

    def test_partition_leaves_three_regions(self):
        # _partition on its own: whatever pivot it picks, the result must be three
        # contiguous regions around it, and nothing outside [lo, hi) may move. Run
        # it many times so many different pivots get chosen.
        rng = random.Random(1961)
        for _ in range(300):
            a = [rng.randint(0, 5) for _ in range(20)]
            before = list(a)
            lo, hi = 3, 17
            lt, gt = _partition(a, lo, hi, lambda x: x)

            self.assertEqual(before[:lo], a[:lo], "wrote left of lo")
            self.assertEqual(before[hi:], a[hi:], "wrote right of hi")
            self.assertEqual(sorted(before[lo:hi]), sorted(a[lo:hi]))
            self.assertTrue(lo <= lt < gt <= hi, f"bad bounds {(lt, gt)}")

            p = a[lt]
            self.assertTrue(all(x < p for x in a[lo:lt]), f"left region {a[lo:hi]}")
            self.assertTrue(all(x == p for x in a[lt:gt]), f"middle region {a[lo:hi]}")
            self.assertTrue(all(x > p for x in a[gt:hi]), f"right region {a[lo:hi]}")


if __name__ == "__main__":
    unittest.main()
