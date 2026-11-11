import math
import random
import unittest

from dsa.t11_sorting.heap_sort import _sift_down, heap_sort
from dsa.t11_sorting.sort_contract import CountingKey, SortContract


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("heap_sort.py is not implemented yet")
# The plain contract -- heap sort is not stable -- plus its guarantee: n log n on
# every input, the ones that hurt quick sort included.
class HeapSortTest(SortContract, unittest.TestCase):
    sort = staticmethod(heap_sort)

    def assert_n_log_n(self, items: list) -> None:
        # Sift down makes two comparisons per level -- larger child, then child
        # against parent -- so about 2 n log2 n comparisons, two key calls each. The
        # bound has room for that, the O(n) heapify, and some slack; a quadratic
        # selection-style scan needs n^2/2.
        n = len(items)
        k = CountingKey()
        a = list(items)
        heap_sort(a, key=k)
        self.assertEqual(sorted(items), a)
        self.assertLessEqual(k.calls, 6 * n * math.log2(n))

    def test_n_log_n_on_every_shape(self):
        rng = random.Random(1964)
        n = 4000
        self.assert_n_log_n([rng.randrange(n) for _ in range(n)])
        self.assert_n_log_n(list(range(n)))
        self.assert_n_log_n(list(range(n, 0, -1)))
        self.assert_n_log_n([5] * n)

    def test_sift_down_restores_a_max_heap(self):
        # _sift_down on its own, inside a boundary shorter than the list. The slots
        # at and past `end` stand for the sorted maxima and must not be touched --
        # the classic phase 2 bug is a sift that looks past end.
        a = [1, 9, 8, 5, 6, 7, 4, 100, 200]
        end = 7
        _sift_down(a, 0, end, lambda x: x)

        self.assertEqual([100, 200], a[end:], "sift_down reached past end")
        self.assertEqual(9, a[0])
        for i in range(end):
            for c in (2 * i + 1, 2 * i + 2):
                if c < end:
                    self.assertGreaterEqual(a[i], a[c], f"a[{i}] < a[{c}] in {a}")


if __name__ == "__main__":
    unittest.main()
