"""Every behaviour both graph representations must share, written once.

Each implementation gets a `class XTest(GraphContract, unittest.TestCase)` that
sets `graph_type` and inherits every case below, so one edit here retests both.

Why a mixin and not a base TestCase
-----------------------------------
`GraphContract` deliberately does **not** inherit from `unittest.TestCase`. If it
did, unittest would discover it as a test class in its own right and run every case
against a `graph_type` that is None. Mixed in on the left of a real TestCase, its
methods are inherited and its `self.assertEqual` resolves through the TestCase --
the standard Python spelling of C#'s `abstract class ContractTests<T>`.

Note what is missing compared with the C# version: there is no `IGraph`. Nothing
here declares what a graph is; these methods call `add_edge`, `neighbors` and the
rest, and any object with those names satisfies the suite. That is duck typing --
the contract is the test file, and there is no compiler to check it against.

The hook that makes this pull its weight
----------------------------------------
`assert_graph` is the single assertion every case goes through. Both subclasses
override it to also check their own internal invariant -- the adjacency list that
its two rows agree and hold no duplicates, the matrix that the whole grid is
symmetric with a zero diagonal and no phantom cells anywhere. So the 3000-step
random run at the bottom silently verifies those too, without one duplicated test.

Not a catalogue item and never run on its own.
"""

import random

# Vertex counts above this get the cheap check rather than the full V^2 sweep over
# every pair. Below it, every absent edge is verified absent, which is what catches
# a write landing in the wrong cell or row.
EXHAUSTIVE_LIMIT = 32


def normalize(pairs) -> set:
    """Undirected edges as a canonical set of (low, high) tuples.

    The model in every test below is a set of these, so "the same edge added the
    other way round" is the same element and the test does not have to care which
    order it was written in.
    """
    return {(min(u, v), max(u, v)) for u, v in pairs}


class GraphContract:
    graph_type = None

    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------

    def graph_of(self, vertex_count: int, *edges: tuple):
        g = self.graph_type(vertex_count)
        for u, v in edges:
            g.add_edge(u, v)
        return g

    def assert_graph(self, g, vertex_count: int, edges=()) -> None:
        """Checks the graph through every read path there is.

        Overridden by both subclasses to check more. Everything below asserts
        through this rather than one method at a time, so a bug that makes
        `has_edge` and `neighbors` disagree fails at whichever case reaches it
        first instead of hiding until the one test that happened to ask.
        """
        expected = normalize(edges)

        self.assertEqual(vertex_count, g.vertex_count)
        self.assertEqual(len(expected), g.edge_count)
        self.assertEqual(sorted(expected), g.edges())

        # Per-vertex reads, derived from the same model.
        for u in range(vertex_count):
            neighbours = sorted(
                b if a == u else a for (a, b) in expected if a == u or b == u
            )
            self.assertEqual(neighbours, g.neighbors(u), f"neighbors({u})")
            self.assertEqual(len(neighbours), g.degree(u), f"degree({u})")

        # Both directions of every edge that should exist. An add_edge that writes
        # only one half passes every one-directional check ever written.
        for u, v in expected:
            self.assertTrue(g.has_edge(u, v), f"has_edge({u}, {v})")
            self.assertTrue(g.has_edge(v, u), f"has_edge({v}, {u})")

        if vertex_count <= EXHAUSTIVE_LIMIT:
            for u in range(vertex_count):
                for v in range(vertex_count):
                    want = (min(u, v), max(u, v)) in expected and u != v
                    self.assertEqual(want, g.has_edge(u, v), f"has_edge({u}, {v})")

    # ------------------------------------------------------------------
    # Empty
    # ------------------------------------------------------------------

    def test_a_graph_with_no_vertices(self):
        # The degenerate case that every loop below has to survive: no rows, no
        # cells, and every vertex number is out of range.
        g = self.graph_type()
        self.assert_graph(g, 0)
        with self.assertRaises(IndexError):
            g.neighbors(0)

    def test_a_fresh_graph_has_vertices_and_no_edges(self):
        g = self.graph_type(5)
        self.assert_graph(g, 5)
        for u in range(5):
            self.assertEqual([], g.neighbors(u))
            self.assertEqual(0, g.degree(u))

    def test_removing_an_edge_that_was_never_there(self):
        # Not an error, and it must not move edge_count off zero.
        g = self.graph_type(3)
        self.assertFalse(g.remove_edge(0, 1))
        self.assert_graph(g, 3)

    # ------------------------------------------------------------------
    # Rejected vertices and edges
    # ------------------------------------------------------------------

    def test_every_method_rejects_a_vertex_that_does_not_exist(self):
        g = self.graph_type(3)
        for bad in (3, 99):
            with self.assertRaises(IndexError):
                g.has_edge(0, bad)
            with self.assertRaises(IndexError):
                g.has_edge(bad, 0)
            with self.assertRaises(IndexError):
                g.add_edge(0, bad)
            with self.assertRaises(IndexError):
                g.remove_edge(bad, 0)
            with self.assertRaises(IndexError):
                g.neighbors(bad)
            with self.assertRaises(IndexError):
                g.degree(bad)

    def test_every_method_rejects_a_negative_vertex(self):
        # No C# or C++ counterpart worth writing: there an index that far out of
        # range throws on its own. Here -1 is a legal index that quietly means
        # "the last one", so an unchecked add_edge(0, -1) writes a real edge to
        # the wrong vertex and nothing complains until much later.
        g = self.graph_type(3)
        with self.assertRaises(IndexError):
            g.has_edge(0, -1)
        with self.assertRaises(IndexError):
            g.add_edge(-1, 0)
        with self.assertRaises(IndexError):
            g.neighbors(-1)
        with self.assertRaises(IndexError):
            g.degree(-1)

    def test_self_loops_are_rejected(self):
        # A ValueError, not an IndexError: vertex 1 exists, the *pair* is the
        # problem. And nothing may be written before the check -- a half-applied
        # self-loop would put a 1 on the diagonal or an entry in one row.
        g = self.graph_type(3)
        with self.assertRaises(ValueError):
            g.add_edge(1, 1)
        self.assert_graph(g, 3)

    # ------------------------------------------------------------------
    # Adding
    # ------------------------------------------------------------------

    def test_add_edge_reports_whether_the_edge_was_new(self):
        g = self.graph_type(3)
        self.assertTrue(g.add_edge(0, 1))
        self.assertFalse(g.add_edge(0, 1))
        # And the other way round is the same edge, not a second one.
        self.assertFalse(g.add_edge(1, 0))
        self.assert_graph(g, 3, [(0, 1)])

    def test_contents_after_every_add(self):
        g = self.graph_type(5)
        edges = [(0, 1), (0, 4), (1, 4), (2, 3)]
        for i, (u, v) in enumerate(edges):
            self.assertTrue(g.add_edge(u, v))
            self.assertEqual(i + 1, g.edge_count)
            self.assert_graph(g, 5, edges[: i + 1])

    def test_an_edge_added_backwards_is_the_same_edge(self):
        # The invariant the whole undirected design rests on: (3, 1) and (1, 3)
        # are one edge, stored in both directions, counted once.
        g = self.graph_of(4, (3, 1))
        self.assertTrue(g.has_edge(1, 3))
        self.assertTrue(g.has_edge(3, 1))
        self.assertEqual(1, g.edge_count)
        self.assertEqual([3], g.neighbors(1))
        self.assertEqual([1], g.neighbors(3))

    def test_a_vertex_joined_to_everything_else(self):
        # A star. Catches a neighbours read that stops after the first hit, and
        # gives degree something other than 0 or 1 to get wrong.
        g = self.graph_of(6, (0, 1), (0, 2), (0, 3), (0, 4), (0, 5))
        self.assertEqual([1, 2, 3, 4, 5], g.neighbors(0))
        self.assertEqual(5, g.degree(0))
        for u in range(1, 6):
            self.assertEqual([0], g.neighbors(u))
            self.assertEqual(1, g.degree(u))

    # ------------------------------------------------------------------
    # Growing
    # ------------------------------------------------------------------

    def test_add_vertex_returns_the_new_number_and_it_is_isolated(self):
        g = self.graph_type()
        for expected in range(4):
            self.assertEqual(expected, g.add_vertex())
            self.assertEqual(expected + 1, g.vertex_count)
        self.assert_graph(g, 4)

    def test_add_vertex_keeps_the_edges_that_are_already_there(self):
        # The matrix has to reshape every row to do this, so it is the case that
        # catches a regrow which drops or shifts the existing cells. The list gets
        # it for free, which is exactly the difference being measured.
        g = self.graph_of(3, (0, 1), (1, 2))
        self.assertEqual(3, g.add_vertex())
        self.assert_graph(g, 4, [(0, 1), (1, 2)])

        # ...and the new vertex is usable, not just present.
        self.assertTrue(g.add_edge(3, 0))
        self.assert_graph(g, 4, [(0, 1), (1, 2), (0, 3)])

    def test_building_a_graph_entirely_by_add_vertex(self):
        g = self.graph_type()
        for _ in range(6):
            g.add_vertex()
        for u in range(5):
            g.add_edge(u, u + 1)
        self.assert_graph(g, 6, [(u, u + 1) for u in range(5)])

    # ------------------------------------------------------------------
    # Removing
    # ------------------------------------------------------------------

    def test_remove_edge_reports_whether_the_edge_was_there(self):
        g = self.graph_of(3, (0, 1))
        self.assertTrue(g.remove_edge(0, 1))
        self.assertFalse(g.remove_edge(0, 1))
        self.assert_graph(g, 3)

    def test_remove_edge_undoes_both_directions(self):
        # Removing only u's half leaves v still claiming the edge. has_edge asks
        # one side, so half the tests in a naive suite would still pass.
        g = self.graph_of(4, (0, 1), (1, 2), (1, 3))
        self.assertTrue(g.remove_edge(1, 0))
        self.assertFalse(g.has_edge(0, 1))
        self.assertFalse(g.has_edge(1, 0))
        self.assert_graph(g, 4, [(1, 2), (1, 3)])

    def test_removing_one_edge_leaves_the_neighbours_alone(self):
        g = self.graph_of(5, (0, 1), (0, 2), (0, 3), (0, 4))
        self.assertTrue(g.remove_edge(0, 2))
        self.assertEqual([1, 3, 4], g.neighbors(0))
        self.assert_graph(g, 5, [(0, 1), (0, 3), (0, 4)])

    def test_drain_then_refill(self):
        # A plain drain leaves a graph that looks fine. Refilling is what catches
        # an edge_count that went negative, a row left holding a stale entry, or
        # a cell cleared in one direction only.
        edges = [(0, 1), (0, 2), (1, 2), (2, 3), (3, 4)]
        g = self.graph_of(5, *edges)

        for u, v in edges:
            self.assertTrue(g.remove_edge(u, v))
        self.assert_graph(g, 5)

        for u, v in edges:
            self.assertTrue(g.add_edge(u, v))
        self.assert_graph(g, 5, edges)

    # ------------------------------------------------------------------
    # Clearing
    # ------------------------------------------------------------------

    def test_clear_edges_keeps_the_vertices_and_the_graph_is_reusable(self):
        g = self.graph_of(4, (0, 1), (1, 2), (2, 3))
        g.clear_edges()
        self.assert_graph(g, 4)

        self.assertTrue(g.add_edge(0, 3))
        self.assert_graph(g, 4, [(0, 3)])

    # ------------------------------------------------------------------
    # Volume
    # ------------------------------------------------------------------

    def test_a_thousand_vertex_path(self):
        # Sparse and large: 1000 vertices, 999 edges. Proves nothing is
        # accidentally quadratic *per operation* -- and note the matrix is paying
        # a million cells to hold 999 edges here, which is the chapter's argument
        # in one line.
        n = 1000
        g = self.graph_type(n)
        for u in range(n - 1):
            g.add_edge(u, u + 1)

        self.assertEqual(n - 1, g.edge_count)
        self.assertEqual([1], g.neighbors(0))
        self.assertEqual([n - 2], g.neighbors(n - 1))
        for u in range(1, n - 1):
            self.assertEqual(2, g.degree(u))
            self.assertEqual([u - 1, u + 1], g.neighbors(u))

    def test_a_complete_graph(self):
        # The other extreme: every vertex joined to every other. 60 vertices,
        # 1770 edges, and every degree is n-1.
        n = 60
        g = self.graph_type(n)
        for u in range(n):
            for v in range(u + 1, n):
                self.assertTrue(g.add_edge(u, v))

        self.assertEqual(n * (n - 1) // 2, g.edge_count)
        for u in range(n):
            self.assertEqual(n - 1, g.degree(u))
            self.assertEqual([v for v in range(n) if v != u], g.neighbors(u))

    # ------------------------------------------------------------------
    # Mixed traffic
    # ------------------------------------------------------------------

    def test_mixed_traffic_matches_a_set_of_pairs(self):
        # The most useful test in the file: 3000 pseudo-random operations against
        # a `set` of (low, high) tuples in lockstep. Twelve vertices, so the same
        # edges are added and removed over and over and every degree from 0 to 11
        # comes up. The seed is fixed, so a failure reproduces exactly.
        rng = random.Random(20260910)
        n = 12
        g = self.graph_type(n)
        model = set()

        for step in range(3000):
            u = rng.randrange(n)
            v = rng.randrange(n)
            roll = rng.randint(0, 5)

            if u == v:
                # Every self-loop must bounce off, whatever else was going to
                # happen this step.
                with self.assertRaises(ValueError):
                    g.add_edge(u, u)
            elif roll <= 2:
                pair = (min(u, v), max(u, v))
                self.assertEqual(pair not in model, g.add_edge(u, v))
                model.add(pair)
            elif roll == 3:
                pair = (min(u, v), max(u, v))
                self.assertEqual(pair in model, g.remove_edge(u, v))
                model.discard(pair)
            elif roll == 4:
                pair = (min(u, v), max(u, v))
                self.assertEqual(pair in model, g.has_edge(u, v))
                self.assertEqual(pair in model, g.has_edge(v, u))
            elif len(model) > 20:
                g.clear_edges()
                model.clear()

            self.assertEqual(len(model), g.edge_count, f"edge_count at step {step}")

        self.assert_graph(g, n, model)
