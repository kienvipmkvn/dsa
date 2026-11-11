import unittest

from dsa.t11_sorting.selection_sort import selection_sort
from dsa.t11_sorting.sort_contract import SortContract, WriteCountingList


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("selection_sort.py is not implemented yet")
# The plain contract -- selection sort is not stable, so it does not get the
# stable one -- plus the one property it exists for: few writes.
class SelectionSortTest(SortContract, unittest.TestCase):
    sort = staticmethod(selection_sort)
    volume = 1500

    def test_writes_are_linear(self):
        # At most one swap per slot, so at most 2(n-1) element writes, on any input.
        # Swapping every time the scan finds a new minimum still sorts, and on a
        # reversed list does about n^2/4 swaps -- this is the test that notices.
        for items in (list(range(300, 0, -1)), [5, 3, 9, 1, 7] * 60):
            a = WriteCountingList(items)
            selection_sort(a)
            self.assertEqual(sorted(items), a)
            self.assertLessEqual(a.writes, 2 * (len(items) - 1))

    def test_sorted_input_writes_nothing(self):
        # Every minimum is already in its slot. A swap of a slot with itself is two
        # wasted writes -- on a flash chip, two wasted erase cycles.
        a = WriteCountingList(range(100))
        selection_sort(a)
        self.assertEqual(0, a.writes)


if __name__ == "__main__":
    unittest.main()
