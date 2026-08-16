import random
import unittest

from dsa.t11_sorting.merge_sort import merge, sort


class MergeSortTest(unittest.TestCase):
    def test_sorts_correctly(self):
        cases = [
            ([], []),
            ([1], [1]),
            ([2, 1], [1, 2]),
            ([5, 4, 3, 2, 1], [1, 2, 3, 4, 5]),
            ([1, 2, 3], [1, 2, 3]),
            ([3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5], [1, 1, 2, 3, 3, 4, 5, 5, 5, 6, 9]),
            ([-3, 0, -7, 2], [-7, -3, 0, 2]),
            ([4, 4, 4, 4], [4, 4, 4, 4]),
        ]
        for values, expected in cases:
            with self.subTest(values=values):
                self.assertEqual(sort(values), expected)

    def test_does_not_mutate_the_input(self):
        values = [3, 1, 2]
        sort(values)
        self.assertEqual(values, [3, 1, 2])

    def test_merge_joins_two_sorted_lists(self):
        self.assertEqual(merge([1, 4, 7], [2, 3, 8]), [1, 2, 3, 4, 7, 8])
        self.assertEqual(merge([], [1, 2]), [1, 2])
        self.assertEqual(merge([1, 2], []), [1, 2])

    def test_matches_builtin_sorted_on_random_input(self):
        rng = random.Random(20260817)
        for _ in range(200):
            values = [rng.randint(-100, 99) for _ in range(rng.randint(0, 60))]
            self.assertEqual(sort(values), sorted(values))


if __name__ == "__main__":
    unittest.main()
