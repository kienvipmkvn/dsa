import unittest

from dsa.t12_searching.binary_search import binary_search
from dsa.t12_searching.search_contract import SearchContract


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("binary_search.py is not implemented yet")
# The shared contract, strengthened to prove the search halves, plus inputs no
# linear search could finish.
class BinarySearchTest(SearchContract, unittest.TestCase):
    search = staticmethod(binary_search)

    def assert_found(self, items, target, got, probes):
        """The shared checks, plus a read budget of about 2 log2(n).

        At most n.bit_length() halvings, and at most two reads of a[mid] per step
        (one is the target -- see the header). A linear scan gets every answer right
        and fails this on any list longer than a few elements; so does recursing on
        slices, which the probe counter charges for every element copied.
        """
        super().assert_found(items, target, got, probes)
        budget = 2 * len(items).bit_length()
        self.assertLessEqual(probes, budget,
                             f"{probes} reads for n={len(items)} -- is it halving?")

    def test_a_trillion_elements_that_do_not_exist(self):
        # `range(10**12)` holds no elements; it computes a[i] on request. Binary
        # search reads about 40 of them. This is also the test that catches using
        # list methods on the input instead of just len() and [].
        r = range(10**12)
        self.assertEqual(10**12 - 7, binary_search(r, 10**12 - 7))
        self.assertEqual(0, binary_search(r, 0))
        self.assertEqual(-1, binary_search(r, 10**12))
        self.assertEqual(-1, binary_search(range(0, 10**12, 2), 777_777))
        self.assertEqual(388_888, binary_search(range(0, 10**12, 2), 777_776))

    def test_a_length_that_is_a_power_of_two(self):
        # Lengths 2^k and 2^k - 1 split differently at every level; the contract
        # covers up to 33, this goes further.
        for n in (1023, 1024, 1025, 4096):
            items = list(range(n))
            for target in (0, 1, n // 2, n - 2, n - 1, n, -1):
                self.check(items, target)


if __name__ == "__main__":
    unittest.main()
