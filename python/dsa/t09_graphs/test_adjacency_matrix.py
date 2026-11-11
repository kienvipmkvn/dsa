import unittest

from dsa.t09_graphs.adjacency_matrix import AdjacencyMatrix
from dsa.t09_graphs.graph_contract import GraphContract, normalize


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
# @unittest.skip("adjacency_matrix.py is not implemented yet")
# Runs the whole shared contract against AdjacencyMatrix -- every case in
# GraphContract is inherited here -- plus the cases that only mean anything when
# the edges are stored as a V x V grid.
class AdjacencyMatrixTest(GraphContract, unittest.TestCase):
    graph_type = AdjacencyMatrix

    def assert_graph(self, g, vertex_count: int, edges=()) -> None:
        """The shared checks, strengthened with the grid's own three rules.

        Every inherited case now proves these as well, including the 3000-step
        random run. This is the stronger of the two hooks in the chapter: it
        checks *every* cell, so a write that lands in the wrong row or the wrong
        column is caught at the step it happens, not whenever some later test
        thinks to ask about that pair.
        """
        super().assert_graph(g, vertex_count, edges)

        expected = normalize(edges)
        cells = g._cells

        # Square, always. A regrow that adds a row without widening the others
        # fails here first.
        self.assertEqual(vertex_count, len(cells))
        for u, row in enumerate(cells):
            self.assertEqual(vertex_count, len(row), f"row {u} is the wrong length")

        for u in range(vertex_count):
            # The diagonal is zero: self-loops are rejected, so nothing may ever
            # write one.
            self.assertEqual(0, cells[u][u], f"self-loop at {u}")
            for v in range(vertex_count):
                # Symmetric, and exactly the expected edges -- no phantom cells
                # anywhere in the grid.
                self.assertEqual(
                    cells[u][v], cells[v][u], f"grid is not symmetric at ({u}, {v})"
                )
                want = 1 if (min(u, v), max(u, v)) in expected and u != v else 0
                self.assertEqual(want, cells[u][v], f"cell ({u}, {v})")

    def test_rows_are_distinct_objects(self):
        # `[[0] * n] * n` builds n references to one row, so setting (0, 1) would
        # light up column 1 for every vertex. The single most common Python bug
        # in this file, and the public API hides it well -- has_edge is still
        # "correct", it just answers for a graph nobody built.
        g = self.graph_type(4)
        g.add_edge(0, 1)

        self.assertEqual(4, len({id(row) for row in g._cells}))
        self.assertFalse(g.has_edge(2, 1))
        self.assertFalse(g.has_edge(3, 1))
        self.assertEqual(1, g.edge_count)

    def test_the_grid_is_square_after_growing(self):
        # add_vertex has to widen every existing row *and* append a full-length
        # one. Getting the order wrong gives the new row the old width, which is
        # an IndexError on the first edge to the new vertex -- or worse, a silent
        # read of the wrong cell.
        g = self.graph_type(2)
        g.add_edge(0, 1)
        for expected in range(2, 6):
            self.assertEqual(expected, g.add_vertex())
            self.assertTrue(all(len(row) == expected + 1 for row in g._cells))

        self.assert_graph(g, 6, [(0, 1)])
        self.assertTrue(g.add_edge(5, 0))
        self.assert_graph(g, 6, [(0, 1), (0, 5)])

    def test_a_cell_read_is_the_whole_of_has_edge(self):
        # Reaching past the API to prove the O(1) claim: a hand-written cell is
        # immediately visible to has_edge, so nothing is being cached or scanned
        # alongside the grid. (Writing one cell like this breaks the symmetry
        # invariant on purpose -- hence the repair before assert_graph runs
        # again.)
        g = self.graph_type(3)
        g._cells[0][2] = 1
        self.assertTrue(g.has_edge(0, 2))
        self.assertFalse(g.has_edge(2, 0))

        g._cells[0][2] = 0
        self.assert_graph(g, 3)

    def test_degree_and_neighbors_cost_a_row_even_when_it_is_empty(self):
        # Not a performance assertion -- there is nothing to assert -- but the
        # behaviour that follows from it: an isolated vertex in a 500-wide graph
        # still answers, and answers 0 and []. A degree that tries to be clever
        # by tracking counts must still agree with the grid.
        g = self.graph_type(500)
        g.add_edge(0, 499)

        self.assertEqual(0, g.degree(250))
        self.assertEqual([], g.neighbors(250))
        self.assertEqual([499], g.neighbors(0))
        self.assertEqual([0], g.neighbors(499))
        self.assertEqual(1, g.edge_count)

    def test_a_dense_graph_is_where_this_representation_wins(self):
        # 80 vertices, 3160 edges: the grid is 6400 cells and would have been
        # allocated whether or not the edges existed, so at this density it is
        # carrying almost no waste -- while the adjacency list is paying a list
        # object per vertex plus 6320 entries for the same information.
        n = 80
        g = self.graph_type(n)
        for u in range(n):
            for v in range(u + 1, n):
                g.add_edge(u, v)

        self.assertEqual(n * (n - 1) // 2, g.edge_count)
        self.assertEqual(n * n, sum(len(row) for row in g._cells))
        self.assertEqual(2 * g.edge_count, sum(sum(row) for row in g._cells))

        # Removing the diagonal-adjacent band leaves the rest untouched.
        for u in range(n - 1):
            self.assertTrue(g.remove_edge(u, u + 1))
        self.assertEqual(n * (n - 1) // 2 - (n - 1), g.edge_count)
        self.assertEqual([v for v in range(2, n)], g.neighbors(0))


if __name__ == "__main__":
    unittest.main()
