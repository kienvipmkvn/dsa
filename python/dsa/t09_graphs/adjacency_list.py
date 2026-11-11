"""Graph (adjacency list)  [structure]

The problem
-----------
You have n things and some of them are related in pairs: 900 airports and the
direct flights between them, users and their friendships, pages and their links.
Nothing so far in this repo can hold that. A list is a sequence, a tree is a
hierarchy -- both of them say every element has exactly one place. Here a thing can
be next to any number of other things, and the relation is the data.

What you would reach for first is a list of the pairs::

    edges = [(0, 1), (0, 4), (2, 3), (1, 4), ...]

which is a fine way to *store* it and a useless way to *use* it. Every question
anyone actually asks is about one vertex -- "is there a flight from 7 to 12?",
"where can I fly from 7?" -- and both of those scan the whole list, O(E). That
sounds survivable until the next chapter, where a traversal asks "who is adjacent
to u?" once per vertex it reaches: BFS over the edge list is O(V * E), and a graph
with a million edges stops being walkable.

The observation is small and settles the whole chapter: since every query is about
one vertex, *index by vertex*. Put the answer for vertex u at position u, and
looking it up stops being a search. That leaves exactly one question -- what to
store at position u -- and there are two answers, which is why this chapter has two
files:

    adjacency list    at u, the list of vertices u is joined to
    adjacency matrix  a full V x V grid of yes/no

This file is the first. Its cost is that `has_edge(u, v)` still scans, but only
u's own neighbours rather than every edge in the graph -- O(deg(u)) instead of
O(E). Its win is memory: it stores something per *edge that exists*, so a road
network with a million junctions and three roads each costs about 3 million
entries, where the matrix would demand a trillion cells. That is not a close call,
and it is why this representation is the default outside of dense graphs.

What it is
----------
One row per vertex, holding that vertex's neighbours. Vertices are the integers
0..vertex_count-1, so the vertex *is* its index -- no name lookup anywhere.

    0 --- 1          _adj = [ [1, 4],     vertex 0 is joined to 1 and 4
    |    /                    [0, 4],     vertex 1 to 0 and 4
    |   /                     [3],        vertex 2 to 3
    4 -'                      [2],        vertex 3 to 2
                              [0, 1] ]    vertex 4 to 0 and 1
    2 --- 3

**Every edge is stored twice**, once in each endpoint's row, because the graph is
undirected and "who is next to 4?" has to be answerable from row 4 alone. So
`edge_count` is not `sum(len(row))` -- that double counts -- and the two halves must
be written and removed together or the rows start disagreeing about the same edge.
A directed graph is this file with the mirror write deleted, and that one deletion
is the entire difference.

The rules this file takes, which are the usual "simple graph" ones:

  * no self-loops -- add_edge(3, 3) is a ValueError, not a silently doubled degree
  * no parallel edges -- adding an edge that exists changes nothing and reports
    False, the same shape `set.add` would have if it reported

Both are choices, not laws. Multigraphs (parallel edges) are real and useful --
two flights between the same pair of airports at different times -- but they make
`remove_edge` ambiguous ("which one?"), which is a distraction from the
representation itself.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  O(V + E) memory, O(deg(u)) has_edge, and neighbours(u) is a row you already
       have. Adding a vertex is appending an empty row.
Costs: has_edge is not O(1), and a dense graph pays a Python list object per
       vertex on top of the entries.

The classic bug is the half-written edge: add_edge appends v to row u and forgets
u to row v. Every test that checks one direction passes, and the graph quietly
becomes directed. `assert_graph` in graph_contract.py checks `has_edge(u, v)` and
`has_edge(v, u)` for every pair in the graph, both directions, on every case --
which is what makes that hook worth its lines. `test_rows_agree_with_each_other`
in test_adjacency_list.py then goes behind the API and checks `_adj` itself.

The second-classic bug is duplicate entries: add_edge that appends without checking
first. `edge_count` drifts, `degree` inflates, and one remove_edge leaves the other
copy behind. `test_no_duplicate_entries` catches it.

Time:  has_edge / remove_edge   O(deg(u))
       add_edge                 O(deg(u))    -- it has to check for a duplicate
       neighbors                O(deg(u) log deg(u))  -- sorted output, see below
       degree / vertex_count    O(1)
       add_vertex               O(1) amortised
       edges                    O(V + E log E)
Space: O(V + E)

Where this shows up
-------------------
Every graph library's default: networkx stores a dict of dicts (a dict-keyed
adjacency list), and every routing engine, dependency resolver and social graph is
this shape underneath. Chapters 14's algorithms -- BFS, DFS, Dijkstra, topological
sort -- are all written against `neighbors(u)`, which is the method that makes this
file worth having. See STDLIB.md for what the six languages ship here, which is
mostly nothing.

Porting from t08_tries -- what is new
-------------------------------------
  a list of lists       `_adj[u]` is a row; `_adj[u][i]` is one neighbour
  no node class         a vertex is an int index, so there is no object to hold
                        anything and no pointer to chase
  a second class in     nothing is shared between the two files in this chapter
  the chapter           by inheritance -- see the note below

Two implementations, no base class, and no interface either
-----------------------------------------------------------
This chapter is the one where the two items share *only a contract*: a list of
rows and a grid of cells have no line of code in common, so a base class would be
a class whose every method is abstract, which is an interface with extra steps.

In C# that leaves an `IGraph` for the tests to be written against. Python has no
`interface` keyword and needs none: the test suite in graph_contract.py just calls
the methods, and any object with the right names satisfies it. That is duck
typing, and the trade is real -- nothing tells you at import time that a method is
missing, only a test failure at the moment it is called. `typing.Protocol` is the
middle ground: a structural interface a type checker enforces and the runtime
ignores. Worth knowing about; not needed here.

Python syntax this file needs
-----------------------------
On top of chapters 1 and 8.

**`[[] for _ in range(n)]` is how you make n distinct rows.** Not `[[]] * n`.
The repetition operator copies the *reference* n times, so `[[]] * 3` is three
names for one list: append to row 0 and rows 1 and 2 grow too. Chapter 1 mentioned
this trap in passing; here it would produce a graph where every vertex is adjacent
to everything ever added. The comprehension runs the `[]` once per iteration and
that is the whole difference. `_` is the conventional name for "a loop variable I
do not use".

**`list.remove(x)` removes the first x by value** and raises ValueError if it is
not there -- unlike `del row[i]`, which takes an index. `x in row` is the linear
scan that answers has_edge.

**`sorted(row)` returns a new sorted list; `row.sort()` sorts in place** and
returns None. Assigning `row = row.sort()` is a classic way to lose your data.

**A tuple is `(u, v)`**, immutable, comparable element by element -- so
`sorted(pairs)` orders by first element then second, which is what `edges()` wants.

**`range(n)` in a `for`** counts 0..n-1, and `enumerate(rows)` gives you
`(index, row)` pairs -- the natural way to walk `_adj` when you need the vertex
number as well as its neighbours.

**Raising for a bad vertex**: `IndexError` for a vertex that does not exist, which
is what Python raises for a bad index everywhere else, and `ValueError` for a
self-loop, which is a bad *value* rather than a missing one. The pair mirrors C#'s
ArgumentOutOfRangeException / ArgumentException split.
"""


class AdjacencyList:
    def __init__(self, vertex_count: int = 0) -> None:
        # One row per vertex, each its own list. See the header on why this is a
        # comprehension and not [[]] * vertex_count.
        self._adj: list[list[int]] = [[] for _ in range(vertex_count)]
        # Maintained rather than derived: summing the rows would double count,
        # and every operation below already knows whether it changed anything.
        self._edge_count: int = 0

    @property
    def vertex_count(self) -> int:
        """How many vertices exist. They are numbered 0..vertex_count-1."""
        return len(self._adj)

    @property
    def edge_count(self) -> int:
        """How many undirected edges exist -- each counted once, not twice."""
        return self._edge_count

    def _check_vertex(self, u: int) -> None:
        """Raises IndexError unless `u` is a vertex of this graph.

        Written out rather than stubbed because every method below depends on it:
        it is the precondition, not the exercise. The `u < 0` half is the Python
        hazard -- `self._adj[-1]` is legal and quietly means "the last row", so a
        negative vertex would not fail on its own the way it does in C#.
        """
        if u < 0 or u >= self.vertex_count:
            raise IndexError(f"no vertex {u} (vertex_count is {self.vertex_count})")

    def add_vertex(self) -> int:
        """Add one isolated vertex and return its number. O(1) amortised."""
        # TODO: implement. Give it a row of its own and return the number it got,
        # which is the old vertex_count. Nothing else changes -- a fresh vertex has
        # no edges, so _edge_count stays put.
        #
        # Compare this with AdjacencyMatrix.add_vertex when you write it. Here it
        # is one append; there, every existing row has to grow too.
        self._adj.append([])

        return self.vertex_count - 1

    def add_edge(self, u: int, v: int) -> bool:
        """Join u and v. True if the edge is new, False if it was already there.

        Raises IndexError for a vertex that does not exist, ValueError for a
        self-loop. O(deg(u)).
        """
        # TODO: implement. Validate both endpoints with _check_vertex, reject
        # u == v, then:
        #   * if the edge is already there, change nothing and return False --
        #     otherwise the rows collect duplicates and every count drifts
        #   * otherwise write it into *both* rows and bump _edge_count by one, not
        #     two. The count is edges, not entries.
        #
        # has_edge is the duplicate check; write that one first and this becomes
        # three lines.
        self._check_vertex(u)
        if u == v: raise ValueError()
        if v in self._adj[u] : return False
        self._adj[u].append(v)
        self._adj[v].append(u)
        self._edge_count+=1
        return True

    def remove_edge(self, u: int, v: int) -> bool:
        """Separate u and v. True if there was an edge, False if not. O(deg(u))."""
        # TODO: implement. The exact mirror of add_edge, and it must undo both
        # halves: drop v from u's row and u from v's row, then drop _edge_count by
        # one. Removing a missing edge is not an error -- report False and leave
        # everything alone.
        self._check_vertex(u)
        self._check_vertex(v)
        if v not in self._adj[u]: return False

        if v in self._adj[u]:
            self._adj[u].remove(v)
        if u in self._adj[v]:
            self._adj[v].remove(u)
        self._edge_count-=1
        return True

    def has_edge(self, u: int, v: int) -> bool:
        """Are u and v joined? O(deg(u))."""
        # TODO: implement. Validate both, then scan one row -- membership in u's
        # row is the whole answer, because add_edge maintains both directions.
        # Scanning both would be twice the work and would hide exactly the bug the
        # tests are looking for.
        self._check_vertex(u)
        self._check_vertex(v)
        if v in self._adj[u] and u in self._adj[v] : return True
        return False

    def neighbors(self, u: int) -> list[int]:
        """u's neighbours, ascending. O(deg(u) log deg(u))."""
        # TODO: implement. Validate, then hand back u's row in sorted order.
        #
        # Return a *copy*, not the row itself. A caller who gets the live list can
        # append to it and add edges the graph never counted -- and the traversals
        # in chapter 14 will iterate this while removing edges, which mutates a
        # list mid-loop.
        #
        # The sort is a real cost this representation pays and the matrix does not:
        # rows are in insertion order, and the tests want a defined order. Keeping
        # each row sorted on insert instead would make this O(deg) and add_edge
        # O(deg) shifting -- a fair trade, and not the one taken here.
        self._check_vertex(u)
        return sorted(self._adj[u])

    def degree(self, u: int) -> int:
        """How many edges touch u. O(1) here -- the row length is the answer."""
        # Written out, not stubbed: it is a field read once the row exists. Worth
        # comparing with the matrix, where the same method has to scan V cells --
        # the sharpest single difference between the two representations.
        self._check_vertex(u)
        return len(self._adj[u])

    def edges(self) -> list[tuple[int, int]]:
        """Every edge once, as (u, v) with u < v, in ascending order."""
        # Composition, not an exercise: once neighbors is right this is free. The
        # `u < v` filter is what turns the two stored halves back into one edge.
        return [(u, v) for u in range(self.vertex_count) for v in self.neighbors(u) if u < v]

    def clear_edges(self) -> None:
        """Remove every edge. The vertices stay, isolated."""
        self._adj = [[] for _ in range(self.vertex_count)]
        self._edge_count = 0
