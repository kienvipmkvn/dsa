import unittest

from dsa.t01_arrays.dynamic_array import DynamicArray


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
# @unittest.skip("dynamic_array.py is not implemented yet")
# Mirrors cpp/01-arrays/dynamic-array.test.cpp case for case, so this port has the
# same target to hit as the C# and C++ ones.
class DynamicArrayTest(unittest.TestCase):
    def test_fresh_array_is_empty(self):
        a = DynamicArray()
        self.assertEqual(0, len(a))
        self.assertEqual(0, a.capacity)
        self.assertTrue(a.is_empty())

    def test_capacity_doubles_and_len_tracks_every_push(self):
        # Capacity must follow 0 -> 1 -> 2 -> 4 -> 4 -> 8, and len must track
        # every push exactly.
        a = DynamicArray()
        expected_capacity = [1, 2, 4, 4, 8]

        for i in range(5):
            a.push_back(i * 10)
            self.assertEqual(i + 1, len(a))
            self.assertEqual(expected_capacity[i], a.capacity)

        self.assertFalse(a.is_empty())

        # Everything survived the reallocations.
        for i in range(5):
            self.assertEqual(i * 10, a[i])

    def test_writing_through_the_index_sticks(self):
        a = DynamicArray()
        a.push_back(1)
        a.push_back(2)

        a[0] = 99

        self.assertEqual(99, a[0])
        self.assertEqual(2, a[1])

    def test_pop_back_returns_the_last_element_and_keeps_capacity(self):
        a = DynamicArray()
        a.push_back(7)
        a.push_back(8)
        a.push_back(9)
        capacity_before = a.capacity

        self.assertEqual(9, a.pop_back())
        self.assertEqual(2, len(a))
        self.assertEqual(capacity_before, a.capacity)

        self.assertEqual(8, a.pop_back())
        self.assertEqual(7, a.pop_back())
        self.assertTrue(a.is_empty())

    def test_pop_back_on_empty_raises(self):
        a = DynamicArray()
        with self.assertRaises(IndexError):
            a.pop_back()

        # And again after it has been filled and drained.
        a.push_back(1)
        a.pop_back()
        with self.assertRaises(IndexError):
            a.pop_back()

    def test_at_is_bounds_checked_against_len(self):
        a = DynamicArray()
        a.push_back(5)

        self.assertEqual(5, a.at(0))
        with self.assertRaises(IndexError):
            a.at(1)
        with self.assertRaises(IndexError):
            a.at(99)

        # Slot 3 exists in the buffer after a grow, but is not a live element.
        a.push_back(6)
        a.push_back(7)  # capacity is now 4, len is 3
        self.assertEqual(4, a.capacity)
        with self.assertRaises(IndexError):
            a.at(3)

    def test_at_rejects_negative_indexes(self):
        # No C++ counterpart: size_t is unsigned, so this cannot arise there. And
        # unlike C#, the underlying list would *accept* -1 and wrap to the end, so
        # at() has to reject it itself.
        a = DynamicArray()
        a.push_back(5)
        with self.assertRaises(IndexError):
            a.at(-1)

    def test_bulk_pushes_survive_every_grow(self):
        a = DynamicArray()
        for i in range(1000):
            a.push_back(i)

        self.assertEqual(1000, len(a))
        self.assertEqual(1024, a.capacity)

        for i in range(1000):
            self.assertEqual(i, a[i])


if __name__ == "__main__":
    unittest.main()
