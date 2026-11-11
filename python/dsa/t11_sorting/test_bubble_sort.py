import unittest

from dsa.t11_sorting.bubble_sort import bubble_sort
from dsa.t11_sorting.sort_contract import CountingKey, StableSortContract


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("bubble_sort.py is not implemented yet")
# The whole stable contract, plus what only bubble sort promises: that a sorted list
# costs one pass.
class BubbleSortTest(StableSortContract, unittest.TestCase):
    sort = staticmethod(bubble_sort)
    # Quadratic: 1500 elements is already a million comparisons.
    volume = 1500

    def test_sorted_input_takes_one_pass(self):
        # Without the early exit, a sorted list of 1000 costs n^2/2 = 500,000
        # comparisons -- a million key calls -- for no swaps at all. With it, one
        # pass: n-1 comparisons, 2(n-1) key calls.
        n = 1000
        k = CountingKey()
        bubble_sort(list(range(n)), key=k)
        self.assertLessEqual(k.calls, 2 * n, "a sorted list should take one pass")

    def test_one_large_element_at_the_front(self):
        # A large element at the front is a "rabbit": it bubbles to the end in a
        # single pass, so this costs two passes, not n.
        n = 1000
        k = CountingKey()
        a = [n] + list(range(n - 1))
        bubble_sort(a, key=k)
        self.assertEqual(list(range(n - 1)) + [n], a)
        self.assertLessEqual(k.calls, 4 * n)


if __name__ == "__main__":
    unittest.main()
