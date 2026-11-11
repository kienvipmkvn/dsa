import random
import unittest

from dsa.t11_sorting.insertion_sort import insertion_sort
from dsa.t11_sorting.sort_contract import CountingKey, StableSortContract, WriteCountingList


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("insertion_sort.py is not implemented yet")
# The whole stable contract, plus the property that makes insertion sort worth
# having: cost proportional to how unsorted the input is.
class InsertionSortTest(StableSortContract, unittest.TestCase):
    sort = staticmethod(insertion_sort)
    volume = 1500

    def test_sorted_input_is_linear(self):
        # One comparison per element and no shifts. A version that recomputes x's
        # key on every step of the walk, or keeps walking after it has found the
        # place, fails this bound.
        n = 2000
        k = CountingKey()
        insertion_sort(list(range(n)), key=k)
        self.assertLessEqual(k.calls, 3 * n)

    def test_nearly_sorted_input_is_nearly_linear(self):
        # Every element at most 3 places from home: about n inversions, so about n
        # steps -- where a random list of the same length needs n^2/4.
        rng = random.Random(7)
        n = 3000
        items = list(range(n))
        for i in range(0, n - 3, 4):
            j = i + rng.randint(1, 3)
            items[i], items[j] = items[j], items[i]
        k = CountingKey()
        a = list(items)
        insertion_sort(a, key=k)
        self.assertEqual(list(range(n)), a)
        self.assertLessEqual(k.calls, 12 * n)

    def test_shifts_rather_than_swaps(self):
        # Moving an element k places left: k shifts plus one write of x, k+1 writes.
        # Swapping it left a step at a time is 2k. A reversed list makes every
        # element travel, so the two come out at about n^2/2 against n^2.
        n = 100
        a = WriteCountingList(range(n, 0, -1))
        insertion_sort(a)
        self.assertEqual(list(range(1, n + 1)), a)
        inversions = n * (n - 1) // 2
        self.assertLessEqual(a.writes, inversions + n)


if __name__ == "__main__":
    unittest.main()
