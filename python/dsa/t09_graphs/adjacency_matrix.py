"""Graph (adjacency matrix)  [structure]

The problem
-----------
Read the problem section in adjacency_list.py first -- the workload is the same one
and this file is the other answer to it. The short version: n things related in
pairs, every question is about one vertex, so index by vertex. The adjacency list
puts the *list of neighbours* at index u and pays O(deg(u)) to answer "is u joined
to v?".

This file asks what happens if that last query has to be O(1), because something
asks it constantly. Not a traversal -- a traversal wants neighbours -- but the
algorithms that probe pairs: Floyd-Warshall (chapter 14) asks "is there an edge
i->j?" V^3 times, transitive closure the same, and a dense-graph matching or
colouring routine spends its whole life on that question.

If the answer has to be a lookup with no scan in it, then the thing at index u
cannot be a list of the neighbours that exist -- it has to have a slot for *every
possible* neighbour, present or not. That is a second index, and the structure
becomes a V x V grid where cell (u, v) says yes or no. There is nothing to search
because the question is the address.

What it costs is the honest headline of this chapter: V^2 cells whether or not the
edges exist. A road network with a million junctions needs 10^12 cells to record
three million roads, which is not a trade-off, it is a refusal. The matrix is for
the other case -- V small, or E close to V^2, where the grid was going to be full
anyway and the list's per-entry overhead is the thing being wasted. Under a few
thousand vertices, a dense matrix is also *fast* in a way the asymptotics do not
show: a row is contiguous, which is one cache line per eight cells and no pointer
chasing at all.

What it is
----------
A V x V grid of 0/1. Row u is "everything about u", and column v is the same thing
read the other way.

    0 --- 1              v: 0  1  2  3  4
    |    /            u  0 [ 0  1  0  0  1 ]      _cells[0][1] == 1, so 0-1 exists
    |   /                1 [ 1  0  0  0  1 ]      _cells[2][4] == 0, so no 2-4
    4 -'                 2 [ 0  0  0  1  0 ]
                         3 [ 0  0  1  0  0 ]
    2 --- 3              4 [ 1  1  0  0  0 ]

Two invariants fall out of the graph being undirected and simple, and both are
worth stating because the tests check them directly:

  * **the grid is symmetric** -- `_cells[u][v] == _cells[v][u]`, always. Writing
    one cell and not the other is the same bug as the half-written edge in the
    list version, wearing different clothes.
  * **the diagonal is zero** -- `_cells[u][u] == 0` for every u, because
    self-loops are rejected.

That symmetry means half the grid is redundant. Storing only the lower triangle
halves the memory and costs you an `if u > v: swap` on every access -- a real
technique, and skipped here because the symmetric grid is what makes the
invariants visible.

The cells are ints rather than bools on purpose. Both cost the same in Python (a
`bool` is an `int` subclass and the grid holds pointers to the interned 0 and 1
either way, about 8 bytes a cell), and ints make the row sum the degree. The
memory-serious version of this structure is one bit per cell -- a `bytearray` per
row and a shift, or a single Python int used as a bit set -- which is 64x smaller
and the reason the matrix stays practical at a few thousand vertices.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  has_edge, add_edge and remove_edge are all O(1) -- two index reads and a
       write. No searching, ever. And the whole structure is one flat rectangle,
       so the memory layout is exactly what the cache wants.
Costs: V^2 memory. `neighbors(u)` and `degree(u)` are O(V) even when u has one
       edge, because the only way to find the 1s is to look at every cell in the
       row. Adding a vertex is O(V^2) -- every row has to grow and a new row has
       to be built. The list does all four of those better.

The classic bug is in the constructor and it is a Python-specific one:
`[[0] * n] * n` builds n references to a *single* row. Set one cell and the whole
column of the picture above lights up, because there is no column -- there is one
row with n names. `test_rows_are_distinct_objects` in test_adjacency_matrix.py
catches it directly, and `assert_grid` in the same file re-checks the whole grid
after every operation the shared suite runs.

Time:  has_edge / add_edge / remove_edge   O(1)
       neighbors / degree                  O(V)   -- even for an isolated vertex
       add_vertex                          O(V^2)
       edges                               O(V^2)
Space: O(V^2), one cell per ordered pair, edge or not

Where this shows up
-------------------
Floyd-Warshall and transitive closure, which are written as triple loops over a
matrix and have no adjacency-list form worth writing. Anything that treats the
graph as linear algebra: PageRank, spectral clustering and graph neural networks
all want the adjacency matrix because they want to multiply by it, and A^k's (i,j)
entry is famously the number of k-step walks from i to j. Circuit and mesh tools
where V is fixed and small. See STDLIB.md for the chapter's library survey.

Porting from adjacency_list.py -- what changes
----------------------------------------------
  list[list[int]] of         -> list[list[int]] of *cells*, indexed [u][v], and
  neighbours, indexed [u]       always exactly vertex_count long
  `v in self._adj[u]`        -> `self._cells[u][v] == 1`      (a scan becomes an
                                                               address)
  `len(self._adj[u])`        -> a scan of the row             (a length becomes a
                                                               count)
  append a row               -> append a cell to every row, then append a row

Python syntax this file needs
-----------------------------
On top of adjacency_list.py.

**`[[0] * n for _ in range(n)]` is the grid.** The inner `[0] * n` is fine -- ints
are immutable, so copying the reference n times copies the value in every way that
matters. The *outer* one is the trap: `[[0] * n] * n` shares one row. This is the
same rule as chapter 1's `[[]] * 3` note, and it is the single most common Python
bug in this whole file.

**`sum(row)` adds a list of ints**, so degree is a one-liner over 0/1 cells. So is
`row.count(1)`. Either is O(V), which is the point.

**A list comprehension with a condition filters**::

    [v for v, cell in enumerate(row) if cell]

is "every index whose cell is truthy" -- `enumerate` supplies the index alongside
the value, and `if cell` treats 0 as False and 1 as True. That expression is
`neighbors` in one line, and it comes out ascending for free because the row is
walked left to right. The list version has to sort to get the same guarantee.

**`for row in self._cells: row.append(0)`** mutates each row in place. Rebinding
inside the loop (`row = row + [0]`) makes a new list and throws it away -- the
classic "my loop did nothing" in any language with reference semantics.
"""


class AdjacencyMatrix:
    def __init__(self, vertex_count: int = 0) -> None:
        # A row per vertex, a cell per vertex in each row. The outer comprehension
        # is what keeps the rows distinct -- see the header. Every cell starts 0:
        # no edges, and a zero diagonal.
        self._cells: list[list[int]] = [[0] * vertex_count for _ in range(vertex_count)]
        # Maintained, not derived -- deriving it means summing V^2 cells and
        # halving, which is the operation this representation is worst at.
        self._edge_count: int = 0

    @property
    def vertex_count(self) -> int:
        """How many vertices exist. They are numbered 0..vertex_count-1."""
        return len(self._cells)

    @property
    def edge_count(self) -> int:
        """How many undirected edges exist -- each counted once, not twice."""
        return self._edge_count

    def _check_vertex(self, u: int) -> None:
        """Raises IndexError unless `u` is a vertex of this graph.

        The precondition for everything below, and the `u < 0` half matters more
        here than anywhere: `self._cells[-1][-1]` is a perfectly good cell in the
        bottom-right corner, so a negative vertex would not merely read the wrong
        edge -- add_edge would happily *write* one.
        """
        if u < 0 or u >= self.vertex_count:
            raise IndexError(f"no vertex {u} (vertex_count is {self.vertex_count})")

    def add_vertex(self) -> int:
        """Add one isolated vertex and return its number. O(V^2)."""
        # TODO: implement. The grid has to stay square: give every existing row one
        # more cell, then append a new row that is vertex_count-long -- and mind
        # the order, because the new row's length depends on which side of the
        # append you are on. Both halves are zeros; a new vertex has no edges.
        #
        # This is the method that makes the representation's cost concrete. The
        # list version is one append; this one touches every cell in the graph.
        # Build a 1000-vertex graph one add_vertex at a time in both and the
        # difference is not subtle.
        for row in self._cells:
            row.append(0)
        self._cells.append([0] * (len(self._cells) + 1))
        return len(self._cells) - 1

    def add_edge(self, u: int, v: int) -> bool:
        """Join u and v. True if the edge is new, False if it was already there.

        Raises IndexError for a vertex that does not exist, ValueError for a
        self-loop. O(1).
        """
        # TODO: implement. Validate both endpoints, reject u == v, then: if the
        # cell is already set, change nothing and return False. Otherwise set
        # *both* mirrored cells and bump _edge_count by one.
        #
        # The check is not there to avoid duplicate storage the way it is in the
        # list version -- a cell cannot hold an edge twice. It is there so
        # _edge_count does not count the same edge twice, which is the only piece
        # of state a repeated add can corrupt here.
        self._check_vertex(u)
        self._check_vertex(v)
        if u == v: raise ValueError()
        if self._cells[u][v] > 0: return False
        self._cells[u][v] = 1
        self._cells[v][u] = 1
        self._edge_count+=1
        return True

    def remove_edge(self, u: int, v: int) -> bool:
        """Separate u and v. True if there was an edge, False if not. O(1)."""
        # TODO: implement. The mirror of add_edge: clear both cells, drop
        # _edge_count by one, and report False without touching anything when
        # there was no edge to remove.
        self._check_vertex(u)
        self._check_vertex(v)
        if u == v: raise ValueError()
        if self._cells[u][v] == 0: return False

        self._cells[u][v] = 0
        self._cells[v][u] = 0
        self._edge_count-=1
        return True


    def has_edge(self, u: int, v: int) -> bool:
        """Are u and v joined? O(1) -- one cell read, no scan.

        This method is the entire reason to choose this representation over the
        adjacency list. Compare it with the list's version side by side.
        """
        # TODO: implement. Validate both, read one cell, return a bool -- the
        # cells are ints, so say what you mean rather than handing back a 1.
        self._check_vertex(u)
        self._check_vertex(v)
        return self._cells[u][v] > 0

    def neighbors(self, u: int) -> list[int]:
        """u's neighbours, ascending. O(V), even when u has no edges at all."""
        # TODO: implement. Validate, then walk u's row and collect the indexes of
        # the cells that are set. Ascending order is free here -- the row is
        # walked left to right and the index *is* the vertex number -- which the
        # list version has to sort for.
        #
        # The comprehension in the header notes is this method. Writing it with an
        # explicit loop first is fine; then write the comprehension and keep
        # whichever one reads better to you.
        self._check_vertex(u)
        rs: list[int] = []
        i = 0
        for v in self._cells[u]:
            if v == 1: rs.append(i)
            i+=1
        return rs

    def degree(self, u: int) -> int:
        """How many edges touch u. O(V) -- the row has to be counted."""
        # TODO: implement. Validate, then count the set cells in u's row.
        #
        # Stubbed here and written out in AdjacencyList, which is the comparison
        # worth stopping on: the list stores the neighbours and knows how many
        # there are, so degree is a length. The matrix stores every *possible*
        # neighbour, so it has to look at all V of them to find the real ones.
        # Same method, same answer, O(1) against O(V).
        return len(self.neighbors(u))

    def edges(self) -> list[tuple[int, int]]:
        """Every edge once, as (u, v) with u < v, in ascending order."""
        # Composition, not an exercise: identical to the adjacency list's version,
        # which is the point -- above the two representations the API is the same.
        # It costs O(V^2) here and O(V + E) there, and nothing in the signature
        # says so.
        return [(u, v) for u in range(self.vertex_count) for v in self.neighbors(u) if u < v]

    def clear_edges(self) -> None:
        """Remove every edge. The vertices stay, isolated."""
        n = self.vertex_count
        self._cells = [[0] * n for _ in range(n)]
        self._edge_count = 0
