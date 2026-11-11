import unittest

from dsa.t09_graphs.adjacency_list import AdjacencyList
from dsa.t09_graphs.graph_contract import GraphContract, normalize


# Delete this decorator when you start implementing. Until then the suite stays
# green instead of reporting a screenful of failures for a file you have not
# written yet.
# @unittest.skip("adjacency_list.py is not implemented yet")
# Runs the whole shared contract against AdjacencyList -- every case in
# GraphContract is inherited here -- plus the cases that only mean anything when
# the edges are stored as rows of neighbours.
class AdjacencyListTest(GraphContract, unittest.TestCase):
    graph_type = AdjacencyList

    def assert_graph(self, g, vertex_count: int, edges=()) -> None:
        """The shared checks, strengthened with the two rules `_adj` itself has.

        Every inherited case now proves these as well, including the 3000-step
        random run -- which is the entire point of the hook. The public API cannot
        see either one: a graph with a duplicate entry in a row still answers
        `has_edge` correctly right up until the first remove.
        """
        super().assert_graph(g, vertex_count, edges)

        rows = g._adj
        self.assertEqual(vertex_count, len(rows))

        for u, row in enumerate(rows):
            # No duplicates. An add_edge that appends without checking passes
            # every public read and then leaves half an edge behind on remove.
            self.assertEqual(len(set(row)), len(row), f"row {u} has duplicates: {row}")
            # No self-loops stored, whatever add_edge was asked for.
            self.assertNotIn(u, row, f"row {u} contains itself")
            # Both halves of every edge. This is the check that makes a
            # one-directional add_edge fail immediately rather than three tests
            # later.
            for v in row:
                self.assertIn(u, rows[v], f"edge {u}-{v} is in row {u} but not row {v}")

        # And the rows agree with the count: 2 entries per edge, exactly.
        self.assertEqual(2 * len(normalize(edges)), sum(len(row) for row in rows))

    def test_rows_are_distinct_objects(self):
        # `[[]] * n` gives n names for one list, so an edge on vertex 0 would
        # appear on every vertex. The constructor is written out, so this is here
        # to catch add_vertex reusing a row -- and because it is the one Python
        # trap in the file worth failing loudly.
        g = self.graph_type(3)
        g.add_vertex()
        g.add_edge(0, 1)
        self.assertEqual([], g.neighbors(2))
        self.assertEqual([], g.neighbors(3))
        self.assertEqual(4, len({id(row) for row in g._adj}))

    def test_neighbors_returns_a_copy(self):
        # Handing back the live row lets a caller push edges into the graph
        # without going through add_edge, and edge_count never hears about it.
        # Chapter 14's traversals iterate this while the graph is being edited.
        g = self.graph_of(3, (0, 1))
        got = g.neighbors(0)
        got.append(2)
        self.assertEqual([1], g.neighbors(0))
        self.assertFalse(g.has_edge(0, 2))

    def test_neighbors_sorts_what_insertion_order_scrambled(self):
        # Rows are in insertion order, so this is the case that fails if
        # neighbors just returns the row. The matrix cannot fail it -- its row is
        # walked by index -- which is why it lives here and not in the contract.
        g = self.graph_of(6, (0, 5), (0, 2), (0, 4), (0, 1))
        self.assertEqual([1, 2, 4, 5], g.neighbors(0))

    def test_memory_is_proportional_to_the_edges_not_the_vertices(self):
        # The representation's whole argument, asserted: 5000 vertices and 4
        # edges cost 8 entries, where the matrix would need 25 million cells.
        g = self.graph_type(5000)
        for u, v in [(0, 1), (1, 2), (2, 3), (4999, 0)]:
            g.add_edge(u, v)

        self.assertEqual(8, sum(len(row) for row in g._adj))
        self.assertEqual(4, g.edge_count)

    def test_add_vertex_is_cheap_enough_to_do_ten_thousand_times(self):
        # One append each. The same loop against the matrix moves 10^8 cells --
        # run both and time them once you have the two files passing.
        g = self.graph_type()
        for expected in range(10_000):
            self.assertEqual(expected, g.add_vertex())

        self.assertEqual(10_000, g.vertex_count)
        self.assertEqual(0, g.edge_count)
        g.add_edge(0, 9_999)
        self.assertEqual([9_999], g.neighbors(0))


if __name__ == "__main__":
    unittest.main()
