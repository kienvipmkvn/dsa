r"""Union-Find / Disjoint Set Union  [structure]

The problem
-----------
A stream of facts arrives one at a time: "computer 4 is now cabled to computer 9",
"pixel (3, 7) is the same colour as its neighbour", "account A and account B share
a phone number". Between facts, someone keeps asking one question: **are x and y
in the same group yet?** -- is there any chain of facts linking them, however long.
Groups only ever merge. Nothing is ever split.

What you would reach for first is chapter 9: add each fact as an edge, and answer
the question with a traversal from x looking for y. That is correct and it is O(V +
E) *per question*. A million facts and a million questions is 10^12 steps. The
graph remembers every individual edge, and the question does not care about edges
at all -- only about which group each vertex ended up in.

So the next idea is to store exactly that: a label per element, `group[x]`, and
"same group?" is `group[x] == group[y]`, O(1). The cost moves to the merge: joining
two groups means relabelling every member of one of them, an O(n) scan. A million
merges is 10^12 again, just paid on the other side. (This is called quick-find, and
it is what the mixed-traffic test in test_union_find.py uses as its model -- slow
and obviously right.)

The observation that cracks it: **nobody needs the label to be a value you can read
off in one step. It only has to be the same for both elements.** So let each
element point at *some other member* of its group, and follow the pointers until
you reach the one element that points at itself. That element is the label --
whichever one it happens to be. Merging two groups is now one write: point one
group's top at the other's. Nobody gets relabelled.

That half-idea fails on its own. Merge {0} into {1}, then {0,1} into {2}, then into
{3}... and the pointers form a chain n long, so following them is O(n) again. Two
small rules finish it, and each one alone already gets to O(log n):

  * union by size  -- when merging, the smaller group's top points at the larger
                      group's top, never the other way round. An element's path
                      only grows when its group at least doubles, so no path is
                      ever longer than log2(n).
  * path compression -- after following a path to the top, go back over it and
                      point every element you passed directly at the top. The
                      next lookup for any of them is one step.

Together the cost per operation is O(alpha(n)), where alpha is the inverse Ackermann
function -- below 5 for any n that fits in this universe. Treat it as constant.

What it costs: you cannot split a group again, ever -- there is no "unlink" and no
cheap way to write one. You cannot list a group's members without scanning all n
elements. And the group label is meaningless outside the structure: it changes as
merges happen, so storing find(x) somewhere and comparing it later is a bug. If the
groups have to split, or you need the members, this is the wrong structure.

What it is
----------
A forest, stored as one flat list. `_parent[x]` is the element x points at; a root
points at itself. The trees are never walked downwards, so nobody stores children.

    groups {0, 1, 3, 4}, {2}, {5, 6}

          1          2        5            _parent = [1, 1, 2, 1, 3, 5, 5]
         / \                  |            _size   = [-, 4, 1, -, -, 2, -]
        0   3                 6                       only roots' entries mean
            |                                         anything
            4

    find(4): 4 -> 3 -> 1, and 1 is its own parent, so the answer is 1.
    After path compression: _parent[4] = 1 and _parent[3] = 1 -- both one hop.

`_size[r]` is the number of elements in r's tree, kept only for roots, and it is
what union by size compares. Once a root is merged under another, its _size entry
is stale and nothing ever reads it again.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  near-O(1) find / union / connected, after any history of merges, and the
       whole structure is two lists of n ints -- no objects at all.
Costs: merges only. No split, no member listing faster than O(n).

The classic bug is merging the *elements* instead of the *roots*: writing
`_parent[a] = b` rather than `_parent[find(a)] = find(b)`. It looks right, it
passes every test where a and b happen to be roots, and the first time a is not a
root it cuts a out of its own group and leaves the rest of that group behind.
`test_union_of_two_non_roots_merges_the_whole_groups` is that case.

The second is the size bookkeeping: adding to the wrong root's _size, or forgetting
to. The hook in the test file (`assert_groups`) checks every root's _size against
the real group on every case, and checks that no tree is taller than log2 of its
size, so a union that ignores size fails on the first unlucky merge.

Time:  find / union / connected / size_of    O(alpha(n)) amortised
       add                                   O(1) amortised
       groups                                O(n alpha(n))
       component_count / __len__             O(1)
Space: O(n), two ints per element

Where this shows up
-------------------
Kruskal's minimum spanning tree in chapter 14 is built on this file -- it asks
"would this edge close a cycle?", which is `connected(u, v)`. Also: connected
components of an image (labelling blobs in a scanned page), type inference
(unifying type variables), percolation simulations, and account-merging problems
in every interview set. No standard library ships one; see STDLIB.md.

Bernard Galler and Michael Fischer described the forest in 1964 ("An improved
equivalence algorithm"), for compiling FORTRAN's EQUIVALENCE statements. Robert
Tarjan proved the inverse-Ackermann bound for size-and-compression together in 1975.

Porting from t09_graphs -- what is new
--------------------------------------
  the index is the element    as in the graph chapter, but now an element's slot
                              holds another element's number -- a pointer that is
                              an int, into the same list it lives in
  a mutating read             find() changes the structure while answering a
                              question. That is unusual and it is the point.
  no recursion allowed        see the syntax notes on why find must be a loop

Python syntax this file needs
-----------------------------
**`list(range(n))` is [0, 1, ..., n-1]** -- every element its own parent, which is
the starting state written out by the constructor below.

**Python's recursion limit is about 1000 frames** (`sys.getrecursionlimit()`). The
textbook find is recursive and two lines long; here, a tree whose height went wrong
even briefly -- union without size, say, on a 100,000-element chain -- turns that
into `RecursionError` rather than a slow answer. Write find as a loop. The usual
loop version takes two passes: walk up to find the root, then walk the same path a
second time rewriting each parent. `test_a_hundred_thousand_element_chain` is the
case that a recursive find cannot survive.

**Tuple swap: `a, b = b, a`.** Union by size wants "make a the larger root" before
it does anything else, and this is one line with no temporary.

**`x, y = self.find(a), self.find(b)`** -- multiple assignment from a tuple, which
is how the two roots are usually fetched at the top of union.
"""


class UnionFind:
    def __init__(self, n: int = 0) -> None:
        # Every element starts as its own root, in a group of one.
        self._parent: list[int] = list(range(n))
        self._size: list[int] = [1] * n
        # How many separate groups there are. Starts at n and only goes down -- by
        # exactly one per union that actually merged something.
        self._count: int = n

    def __len__(self) -> int:
        """How many elements exist, numbered 0..len-1. Not the number of groups."""
        return len(self._parent)

    @property
    def component_count(self) -> int:
        """How many separate groups there are. O(1) -- maintained, not counted."""
        return self._count

    def _check(self, x: int) -> None:
        """Raises IndexError unless `x` is an element.

        Written out because every method depends on it. The `x < 0` half matters
        here for the usual Python reason: `_parent[-1]` is a legal read of the
        last element, so find(-1) would quietly answer for somebody else.
        """
        if x < 0 or x >= len(self._parent):
            raise IndexError(f"no element {x} (there are {len(self._parent)})")

    def add(self) -> int:
        """Add one element in a group of its own and return its number. O(1)."""
        # TODO: implement. The new element's number is the current length. It is
        # its own parent, its group has size 1, and there is one more group than
        # before. Three appends-or-bumps, and they have to agree with what the
        # constructor does for each of its n.
        raise NotImplementedError("TODO: implement")

    def find(self, x: int) -> int:
        """The root of x's tree: the label of x's group, as of right now.

        Two elements are in the same group exactly when find gives the same
        answer for both. The answer itself means nothing outside this object and
        changes when groups merge, so never store it. O(alpha(n)) amortised.
        """
        # TODO: implement. Validate x. Then two passes, as a loop (the header
        # explains why not recursion):
        #   1. walk up from x through _parent until you reach the element that is
        #      its own parent -- that is the root
        #   2. walk the same path from x again, and point each element on it
        #      directly at the root
        # Return the root.
        #
        # Pass 2 is path compression. Skip it and every test still passes except
        # test_find_compresses_the_path, which reaches into _parent to check it --
        # the answers are the same either way, only the cost of the next call
        # changes.
        raise NotImplementedError("TODO: implement")

    def union(self, a: int, b: int) -> bool:
        """Merge a's group and b's group. True if they were separate, False if
        they were already one group (nothing changes then). O(alpha(n)).
        """
        # TODO: implement. Find both *roots* -- not a and b themselves; the header's
        # classic bug is exactly that. If they are the same root, return False and
        # touch nothing.
        #
        # Otherwise, union by size: hang the smaller tree's root under the larger
        # tree's root, add the smaller size into the larger root's _size, and drop
        # _count by one. On a tie either way round is fine.
        #
        # Only the two roots are written. Nothing else in either tree moves, which
        # is the whole reason this is fast.
        raise NotImplementedError("TODO: implement")

    def connected(self, a: int, b: int) -> bool:
        """Are a and b in the same group? O(alpha(n))."""
        return self.find(a) == self.find(b)

    def size_of(self, x: int) -> int:
        """How many elements are in x's group, x included. O(alpha(n))."""
        # TODO: implement. The size is stored in exactly one place: the root's
        # _size entry. Every other element's entry is stale or was never updated.
        raise NotImplementedError("TODO: implement")

    def groups(self) -> list[list[int]]:
        """Every group as an ascending list, the groups ordered by their smallest
        member. O(n alpha(n)). For tests and debugging -- the structure itself never
        needs to know its members.
        """
        # Composition, not an exercise: bucket every element under its root. Walking
        # x upwards from 0 means each bucket is filled in ascending order and the
        # buckets are created in order of their smallest member, so no sort.
        by_root: dict[int, list[int]] = {}
        for x in range(len(self._parent)):
            by_root.setdefault(self.find(x), []).append(x)
        return list(by_root.values())
