import random
import unittest

from dsa.t11_sorting.radix_sort import radix_sort
from dsa.t11_sorting.sort_contract import CountingKey, StableSortContract, first, records


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet. radix_sort calls counting_sort, so write that one first.
@unittest.skip("radix_sort.py is not implemented yet")
# The whole stable contract, minus negative keys, plus the cases where radix sort
# and counting sort part ways.
class RadixSortTest(StableSortContract, unittest.TestCase):
    sort = staticmethod(radix_sort)
    comparison_based = False
    supports_negatives = False
    volume = 100_000

    def test_keys_of_different_lengths(self):
        # One- to seven-digit keys in one list. A fixed number of passes sorts every
        # key shorter than that and leaves the longer ones ordered by their low
        # digits only.
        self.check([1_000_000, 5, 99, 1000, 7, 123_456, 10, 0, 999_999])

    def test_a_huge_key_does_not_need_huge_memory(self):
        # The case counting sort cannot do: keys up to 10^15 would mean 10^15
        # counters. Here it is 16 passes of 10 counters each.
        self.check([10**15, 3, 10**15 - 1, 42, 0, 10**12])

    def test_one_pass_per_digit_of_the_largest_key(self):
        # Keys below 1000 in base 10 are three passes. Each pass reads every key a
        # small constant number of times, so the count stays a small multiple of
        # 3n -- far under what a fixed "enough passes, say 15" would cost.
        n = 10_000
        rng = random.Random(1890)
        k = CountingKey()
        a = [rng.randrange(1000) for _ in range(n)]
        radix_sort(a, key=k)
        self.assertEqual(sorted(a), a)
        self.assertLessEqual(k.calls, 3 * 4 * n + 2 * n)

    def test_other_bases_give_the_same_answer(self):
        # The base is a speed knob, never a correctness one: base 2 is many cheap
        # passes, base 256 is a few with more counters each.
        rng = random.Random(256)
        items = records(rng.randrange(100_000) for _ in range(2000))
        for base in (2, 16, 256, 1000):
            a = list(items)
            radix_sort(a, key=first, base=base)
            self.assertEqual(sorted(items, key=first), a, f"base {base}")

    def test_negative_keys_are_rejected(self):
        # Rejected before anything moves: after the ValueError the list must be
        # exactly as it was.
        a = [5, 3, -1, 2]
        with self.assertRaises(ValueError):
            radix_sort(a)
        self.assertEqual([5, 3, -1, 2], a)


if __name__ == "__main__":
    unittest.main()
