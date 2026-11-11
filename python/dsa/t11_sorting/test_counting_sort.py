import random
import unittest

from dsa.t11_sorting.counting_sort import counting_sort
from dsa.t11_sorting.sort_contract import CountingKey, StableSortContract, first, records


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("counting_sort.py is not implemented yet")
# The whole stable contract -- stability is load-bearing here, radix sort depends on
# it -- plus the linear cost that is the reason a non-comparison sort exists.
class CountingSortTest(StableSortContract, unittest.TestCase):
    sort = staticmethod(counting_sort)
    comparison_based = False
    volume = 100_000

    def test_key_is_called_a_constant_number_of_times_per_element(self):
        # Linear means each element's key is computed a fixed number of times,
        # however large n gets. Computing every key once up front is the target.
        n = 50_000
        rng = random.Random(1954)
        k = CountingKey()
        a = [rng.randint(0, 100) for _ in range(n)]
        counting_sort(a, key=k)
        self.assertEqual(sorted(a), a)
        self.assertLessEqual(k.calls, 4 * n)

    def test_keys_far_from_zero(self):
        # The counters must span min..max, not 0..max. A version that indexes by the
        # raw key needs a billion counters for the first line, and indexes from the
        # end of the list on the second.
        self.check([1_000_000_003, 1_000_000_001, 1_000_000_002, 1_000_000_001])
        self.check([-1_000_000_003, -1_000_000_001, -1_000_000_002])

    def test_sparse_keys_over_a_wide_range(self):
        # Correct, and the honest cost: a million counters for five elements. The
        # header's "when not to use it", passing slowly.
        self.check(records([0, 999_999, 500_000, 0, 999_999]), key=first)

    def test_elements_survive_not_just_their_keys(self):
        # The tally shortcut -- count the keys, then write each key out count times --
        # sorts bare ints and throws everything else away. These elements are
        # strings sorted by an int key, so the shortcut has nothing to write back.
        a = ["pear", "fig", "banana", "kiwi", "apple", "plum"]
        counting_sort(a, key=len)
        self.assertEqual(["fig", "pear", "kiwi", "plum", "apple", "banana"], a)


if __name__ == "__main__":
    unittest.main()
