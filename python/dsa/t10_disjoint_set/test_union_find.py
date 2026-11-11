import random
import unittest

from dsa.t10_disjoint_set.union_find import UnionFind


def quick_find_groups(labels: list[int]) -> list[list[int]]:
    """The model's groups, in the same shape UnionFind.groups() returns."""
    by_label: dict[int, list[int]] = {}
    for x, label in enumerate(labels):
        by_label.setdefault(label, []).append(x)
    return list(by_label.values())


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
@unittest.skip("union_find.py is not implemented yet")
# One item in this chapter, so there is no shared contract to inherit -- everything
# is here. The comments say what bug each case catches, not what the case does.
class UnionFindTest(unittest.TestCase):
    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------

    def height(self, uf: UnionFind, x: int) -> int:
        """Hops from x to its root, read straight off _parent.

        Deliberately not via find(): find compresses the path it walks, so asking
        it would change the very thing being measured.
        """
        hops = 0
        while uf._parent[x] != x:
            x = uf._parent[x]
            hops += 1
        return hops

    def assert_groups(self, uf: UnionFind, expected: list[list[int]]) -> None:
        """Checks the partition through every read path, then behind the API.

        Every case below goes through this. The second half is the hook that makes
        the file pull its weight: it checks the two internal rules on every case,
        including the 3000-step random run, where a public-API-only suite would
        never notice them break.
        """
        expected = sorted(sorted(g) for g in expected)
        n = sum(len(g) for g in expected)

        self.assertEqual(n, len(uf))
        self.assertEqual(len(expected), uf.component_count)
        self.assertEqual(expected, uf.groups())

        for group in expected:
            root = uf.find(group[0])
            for x in group:
                self.assertEqual(root, uf.find(x), f"find({x})")
                self.assertEqual(len(group), uf.size_of(x), f"size_of({x})")
                self.assertTrue(uf.connected(x, group[0]))

        # Different groups never share a root. Checked pairwise on the roots only,
        # so it stays cheap even when there are many groups.
        roots = [uf.find(g[0]) for g in expected]
        self.assertEqual(len(roots), len(set(roots)), "two groups share a root")

        for group in expected:
            root = uf.find(group[0])
            # The root's _size is the group's size. A union that adds into the
            # wrong root, or forgets to, passes size_of only until that root
            # gets merged again.
            self.assertEqual(len(group), uf._size[root], f"_size[{root}]")
            # Union by size keeps every tree no taller than log2 of its size.
            # A union that ignores size builds chains, and this fails on the first
            # unlucky merge instead of only in the volume test.
            limit = len(group).bit_length() - 1
            for x in group:
                self.assertLessEqual(self.height(uf, x), limit, f"height of {x}")

    # ------------------------------------------------------------------
    # Fresh
    # ------------------------------------------------------------------

    def test_an_empty_structure(self):
        uf = UnionFind()
        self.assert_groups(uf, [])
        with self.assertRaises(IndexError):
            uf.find(0)

    def test_every_element_starts_alone(self):
        uf = UnionFind(5)
        self.assert_groups(uf, [[0], [1], [2], [3], [4]])
        for x in range(5):
            self.assertEqual(x, uf.find(x), "a fresh element is its own root")
            self.assertEqual(1, uf.size_of(x))
        self.assertFalse(uf.connected(0, 1))

    def test_every_method_rejects_an_element_that_does_not_exist(self):
        uf = UnionFind(3)
        for bad in (3, 99, -1):
            with self.assertRaises(IndexError):
                uf.find(bad)
            with self.assertRaises(IndexError):
                uf.size_of(bad)
            with self.assertRaises(IndexError):
                uf.union(0, bad)
            with self.assertRaises(IndexError):
                uf.union(bad, 0)
            with self.assertRaises(IndexError):
                uf.connected(bad, 0)

    def test_a_rejected_union_changes_nothing(self):
        # union(0, 99) must fail before writing anything. A union that finds the
        # first root, then trips on the second, must not have half-merged.
        uf = UnionFind(3)
        with self.assertRaises(IndexError):
            uf.union(0, 99)
        self.assert_groups(uf, [[0], [1], [2]])

    # ------------------------------------------------------------------
    # Merging
    # ------------------------------------------------------------------

    def test_union_reports_whether_anything_merged(self):
        uf = UnionFind(3)
        self.assertTrue(uf.union(0, 1))
        self.assertFalse(uf.union(0, 1))
        self.assertFalse(uf.union(1, 0))
        # And a self-union is the same group, not an error.
        self.assertFalse(uf.union(2, 2))
        self.assert_groups(uf, [[0, 1], [2]])

    def test_contents_after_every_union(self):
        uf = UnionFind(6)
        steps = [
            ((0, 1), [[0, 1], [2], [3], [4], [5]]),
            ((2, 3), [[0, 1], [2, 3], [4], [5]]),
            ((1, 3), [[0, 1, 2, 3], [4], [5]]),
            ((5, 4), [[0, 1, 2, 3], [4, 5]]),
            ((4, 0), [[0, 1, 2, 3, 4, 5]]),
        ]
        for (a, b), expected in steps:
            self.assertTrue(uf.union(a, b))
            self.assert_groups(uf, expected)

    def test_connection_is_transitive(self):
        # The question the structure exists to answer: 0 and 3 were never named
        # together, and they are still one group.
        uf = UnionFind(4)
        uf.union(0, 1)
        uf.union(1, 2)
        uf.union(2, 3)
        self.assertTrue(uf.connected(0, 3))
        self.assertTrue(uf.connected(3, 0))

    def test_union_of_two_non_roots_merges_the_whole_groups(self):
        # The classic bug: _parent[a] = b on the elements instead of the roots.
        # Here a=3 and b=7 are both deep in their groups, so writing a's parent
        # would carry 3 out of {0..3} and leave 0, 1, 2 behind.
        uf = UnionFind(8)
        for x in (1, 2, 3):
            uf.union(0, x)
        for x in (5, 6, 7):
            uf.union(4, x)
        self.assertTrue(uf.union(3, 7))
        self.assert_groups(uf, [list(range(8))])

    def test_union_already_connected_through_others_is_false(self):
        # Neither element is the other's root, they were never named together,
        # and the union must still see that they are one group.
        uf = UnionFind(5)
        uf.union(0, 1)
        uf.union(2, 1)
        uf.union(3, 2)
        self.assertFalse(uf.union(0, 3))
        self.assertEqual(2, uf.component_count)

    def test_the_smaller_tree_goes_under_the_larger(self):
        # Union by size, observed directly: {0,1,2} is bigger than {3}, so whichever
        # order the two are named in, the old big root must still be the root
        # afterwards. Both orders, because a size-blind union always hangs the
        # first argument under the second (or always the reverse) and so gets
        # exactly one of them right.
        for small_first in (True, False):
            uf = UnionFind(4)
            uf.union(0, 1)
            uf.union(0, 2)
            big_root = uf.find(0)
            if small_first:
                uf.union(3, 0)
            else:
                uf.union(0, 3)
            self.assertEqual(big_root, uf._parent[big_root], f"small_first={small_first}")
            self.assertEqual(big_root, uf.find(3))

    # ------------------------------------------------------------------
    # Path compression
    # ------------------------------------------------------------------

    def test_find_compresses_the_path(self):
        # Build a tree of height 2 by merging two height-1 trees, then find the
        # deepest element. Afterwards it, and everything it passed, must point
        # straight at the root. The answers are identical without compression,
        # which is why nothing else in this file can catch it missing.
        uf = UnionFind(4)
        uf.union(0, 1)
        uf.union(2, 3)
        uf.union(0, 2)
        # Located by walking _parent, not by calling find -- find would compress
        # the very path this test is about to measure.
        deep = max(range(4), key=lambda x: self.height(uf, x))
        self.assertEqual(2, self.height(uf, deep), "setup: expected a height-2 tree")
        root = deep
        while uf._parent[root] != root:
            root = uf._parent[root]

        self.assertEqual(root, uf.find(deep))
        for x in range(4):
            self.assertLessEqual(self.height(uf, x), 1, f"{x} after find({deep})")
        self.assertEqual(root, uf._parent[deep])

    # ------------------------------------------------------------------
    # Growing
    # ------------------------------------------------------------------

    def test_add_returns_the_new_number_and_it_is_alone(self):
        uf = UnionFind()
        for expected in range(4):
            self.assertEqual(expected, uf.add())
        self.assert_groups(uf, [[0], [1], [2], [3]])

    def test_add_after_unions_leaves_the_groups_alone(self):
        uf = UnionFind(3)
        uf.union(0, 2)
        self.assertEqual(3, uf.add())
        self.assert_groups(uf, [[0, 2], [1], [3]])
        self.assertTrue(uf.union(3, 1))
        self.assert_groups(uf, [[0, 2], [1, 3]])

    # ------------------------------------------------------------------
    # Volume
    # ------------------------------------------------------------------

    def test_a_hundred_thousand_element_chain(self):
        # union(i, i+1) all the way along. Without union by size this builds one
        # path 100,000 long; a recursive find then dies on the recursion limit,
        # and a loop find without compression goes quadratic. Either way it fails
        # or times out here rather than passing slowly.
        n = 100_000
        uf = UnionFind(n)
        for i in range(n - 1):
            self.assertTrue(uf.union(i, i + 1))

        # Measured before anything calls find(0), which would compress the path
        # and hide how tall the tree was built. With union by size every new
        # element hangs directly under the big root; without it, 0 sits at the
        # bottom of a chain n long.
        self.assertLessEqual(self.height(uf, 0), n.bit_length(), "the unions built a chain")

        self.assertEqual(1, uf.component_count)
        self.assertEqual(n, uf.size_of(0))
        self.assertTrue(uf.connected(0, n - 1))

    def test_a_hundred_thousand_random_unions(self):
        rng = random.Random(1964)
        n = 100_000
        uf = UnionFind(n)
        merges = 0
        for _ in range(n):
            if uf.union(rng.randrange(n), rng.randrange(n)):
                merges += 1
        self.assertEqual(n - merges, uf.component_count)
        self.assertEqual(n, sum(len(g) for g in uf.groups()))

    # ------------------------------------------------------------------
    # Mixed traffic
    # ------------------------------------------------------------------

    def test_mixed_traffic_matches_quick_find(self):
        # The most useful test in the file: 3000 random operations in lockstep
        # with quick-find -- one label per element, relabel the whole group on
        # every merge. That is the slow design from the header, and it is slow
        # *and obviously right*, which is what a model is for. Twenty elements, so
        # groups merge into one quickly and repeated unions of the same group come
        # up constantly. Elements are added along the way to exercise add().
        rng = random.Random(19640501)
        uf = UnionFind(20)
        labels = list(range(20))

        for step in range(3000):
            n = len(labels)
            a, b = rng.randrange(n), rng.randrange(n)
            roll = rng.randint(0, 9)

            if roll <= 3:
                merged = labels[a] != labels[b]
                self.assertEqual(merged, uf.union(a, b), f"union at step {step}")
                old, new = labels[a], labels[b]
                labels = [new if label == old else label for label in labels]
            elif roll <= 6:
                self.assertEqual(labels[a] == labels[b], uf.connected(a, b))
            elif roll <= 8:
                self.assertEqual(labels.count(labels[a]), uf.size_of(a))
            elif n < 60:
                self.assertEqual(n, uf.add())
                labels.append(max(labels) + 1)

            self.assertEqual(len(set(labels)), uf.component_count, f"step {step}")
            if step % 100 == 0:
                self.assert_groups(uf, quick_find_groups(labels))

        self.assert_groups(uf, quick_find_groups(labels))


if __name__ == "__main__":
    unittest.main()
