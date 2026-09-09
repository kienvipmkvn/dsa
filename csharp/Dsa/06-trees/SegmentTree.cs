// Segment Tree (range queries)  [structure]
//
// The problem
// -----------
// A scoreboard with a million players. Two things happen to it constantly:
//
//     one player's score changes                  a point update
//     "what do players 3 through 900 total?"      a range query
//
// Neither is hard alone. Both at once is, and it is worth seeing exactly why, because
// the two obvious answers fail in mirror-image ways:
//
//   Keep the values in an array.       Update is one assignment, O(1). The query adds
//                                      up 897 numbers, O(n).
//   Keep prefix sums instead --        Query is prefix[900] - prefix[3], two reads,
//   chapter 1's prefix-sum array.      O(1). But changing player 3 shifts every prefix
//                                      from 3 to the end, O(n).
//
// One is instant at writing and linear at reading; the other is exactly reversed. A
// workload that does both is linear either way, and no amount of tuning fixes that --
// it is a property of what is being stored, not of how well it is coded.
//
// How you would get out of it
// ---------------------------
// The prefix-sum array is too rigid because every number in it depends on element 0,
// so one write invalidates everything downstream. The fix suggests itself: store sums
// of *smaller* ranges, which fewer elements can invalidate.
//
// Take the smallest step first, because it nearly works and it is the natural thought.
// Cut the array in half and store each half's total. An update fixes one element and
// one half-total: O(1). A query uses a half-total whenever the range swallows a whole
// half, and otherwise adds elements one at a time -- so the worst case is about n/2.
// Better, and still linear. The idea is right and it has not been pushed far enough.
//
// So do it again. Halve the halves and store their totals, and again, until the pieces
// are single elements. Now two things are true at once:
//
//   * a query never needs more than a couple of stored pieces per level, because a
//     range that swallows a whole piece takes its total and stops descending
//   * an element belongs to exactly one piece per level, so an update fixes exactly
//     one number per level
//
// There are log2(n) levels, so both operations are O(log n). That is the whole
// structure: the prefix-sum idea applied at every scale at once, instead of only at
// the scale of "from the start of the array to here".
//
// What it costs: roughly 4n numbers of bookkeeping to answer questions about n numbers
// (see below), plus a build pass before the first query. If the array is never written
// to after it is built, do not do any of this -- the prefix-sum array from chapter 1 is
// O(1) per query and this file is strictly worse. Everything here is for the case where
// the array keeps changing.
//
// One idea: **every slot of the tree array stores the sum of a range, and the two
// slots below it store the sums of that range's two halves.**
//
// For the array [5, 3, 7, 1]:
//
//                       16                   node 1 covers [0,4)
//                     /    \
//                    8      8                node 2 covers [0,2), node 3 covers [2,4)
//                   / \    / \
//                  5   3  7   1              nodes 4..7 cover one element each
//
// Two things follow immediately, and they are the whole structure:
//
//   **A query is a handful of nodes.** The sum of [1,4) is 3 + 8 -- one leaf and one
//   internal node -- rather than three additions. Any range decomposes into at most
//   2*log2(n) nodes that are already summed.
//
//   **An update is a path.** Changing element 2 changes the leaf, its parent and the
//   root: log2(n) slots, and nothing else in the tree is affected.
//
// The layout is the same one the binary heap uses in chapter 7, without the nodes:
// node i's children are 2i and 2i+1, and the tree lives in a flat array with **index 1
// as the root**. Starting at 1 rather than 0 is what makes those two formulas that
// short -- at index 0 the children of 0 would be 0 and 1, and the root would be its own
// child. Slot 0 is simply left unused, which is a byte-for-clarity trade worth making
// once and remembering.
//
// Why the array is 4n long
// ------------------------
// A perfectly balanced tree over n leaves needs 2n slots. But n is not usually a power
// of two, and the recursive halving below produces a tree of depth ceil(log2(n)) whose
// bottom row is padded -- so the honest bound is 2 * 2^ceil(log2(n)), which is at most
// 4n. Every implementation everywhere just allocates 4n and moves on, and this one does
// too. It is worth knowing the number is a bound and not a formula: 4n for n = 5 is 20
// slots to store 5 elements, and none of the spare ones are ever read.
//
// (Rounding n up to a power of two and allocating exactly 2n is the tidier alternative.
// It makes the arithmetic exact and the padding explicit. Try it after this works.)
//
// Every method is the same recursion
// ----------------------------------
// Build, Update and RangeSum are all "here is a node and the range it covers; recurse
// into the halves". They differ only in what they do when they get there, and each
// carries the same four parameters: the node index, and the range that node covers.
//
//     node, nodeLeft, nodeRight        the node and its range, always half-open
//
// The node does not know its own range -- there is nowhere to store it and no need,
// because the range is determined by the path taken to reach the node, so it can simply
// be passed down. That is why every private method here has four parameters where a
// pointer-based tree would have one. It is the cost of having no nodes.
//
// RangeSum's three cases are the interesting part:
//
//   No overlap        The node's range and the query range do not meet at all.
//                     Contribute 0 and stop -- do not recurse.
//   Total overlap     The node's range is entirely inside the query range. Its stored
//                     sum is exactly what is wanted. Return it and stop -- **this is
//                     the case that makes the whole structure O(log n)**, because it
//                     is where a whole subtree is answered with one array read.
//   Partial overlap   Recurse into both halves and add the results.
//
// Getting the first two right is the difference between O(log n) and O(n). A version
// that recurses to the leaves and adds them up is correct, passes every correctness
// test in the suite, and is a slow prefix-sum-free array scan wearing a tree costume.
// RangeSumIsNotSecretlyLinear is in the per-implementation suite to catch it, by
// counting how many nodes a query actually visits.
//
// Time:  construction   O(n) -- each node computed once from its two children
//        Update         O(log n) -- one root-to-leaf path
//        RangeSum       O(log n) -- at most 2 nodes per level
//        ValueAt        O(log n) here; note FenwickTree does this in O(1) and see why
// Space: O(4n) longs. Four times the data to answer questions about it, which is the
//        price, and it is the reason the Fenwick tree is worth learning afterwards.
//
// What it generalises to, and the Fenwick tree does not
// -----------------------------------------------------
// Nothing above uses any property of addition except that it is associative -- that
// (a+b)+c equals a+(b+c) -- so combining children's answers is meaningful. Replace the
// `+` with min, max, gcd, bitwise or, or matrix multiplication and every line still
// works. That is why segment trees are the structure competitive programmers reach for
// and why they are worth the 80 lines: FenwickTree does this same job in 20 lines and
// can only ever do sums, because it relies on being able to *subtract*.
//
// Where this shows up
// -------------------
// Competitive programming above all: it is the default answer to any "many queries and
// many updates on one array" problem, and because it generalises to min, max and gcd,
// one structure covers a whole family of them. Outside that, range aggregation in
// column-store and time-series databases works the same way -- a query over a time
// window is assembled from pre-aggregated blocks rather than from raw rows -- and
// interval-overlap queries in computational geometry, which is where the name came
// from: the usual attribution is Jon Bentley in 1977, for the problem of asking which
// of a set of line *segments* cover a given point.
//
// No standard library in the six ships one; see STDLIB.md for what they offer instead
// and why a structure with this many variants tends to get written per use.
//
// Porting this to C++
// -------------------
//   * The array is a std::vector<long long>, so there is no manual memory management
//     and no destructor -- the same story as the open addressing hash table.
//   * `long` is 32 bits on Windows in C++. Use `long long` or std::int64_t; the C#
//     `long` here is 64 bits and they are not the same type.

namespace Dsa.Trees;

/// <summary>
/// A segment tree over a fixed-length int sequence, answering range sums and point
/// updates in logarithmic time.
/// </summary>
public sealed class SegmentTree : IRangeSum
{
    /// <summary>
    /// The tree, indexed from 1. Slot 0 is unused; see the header. Holds longs because
    /// the internal nodes hold sums, which overflow an int long before the elements do.
    /// </summary>
    private readonly long[] _tree;

    private readonly int _length;

    /// <summary>
    /// Builds a segment tree over a copy of <paramref name="values"/>. O(n).
    ///
    /// <para>
    /// Written out, not stubbed: guards and an allocation. The real work is in
    /// BuildFrom below.
    /// </para>
    /// </summary>
    public SegmentTree(int[] values)
    {
        ArgumentNullException.ThrowIfNull(values);
        if (values.Length == 0)
        {
            throw new ArgumentException("a segment tree needs at least one element", nameof(values));
        }

        _length = values.Length;
        _tree = new long[4 * _length];
        BuildFrom(values, 1, 0, _length);
    }

    public int Length => _length;

    /// <summary>The current value at <paramref name="index"/>. O(log n).</summary>
    public int ValueAt(int index)
    {
        // TODO: implement. Validate the index, then return
        // (int)RangeSum(index, index + 1) -- a range of one element is that element.
        //
        // O(log n) for something an array does in O(1), and worth noticing rather than
        // fixing: this structure does not keep the elements anywhere. It only stores
        // sums, and a single element is just the smallest possible range. FenwickTree
        // keeps a copy of the raw values and so answers this in O(1), for reasons that
        // will make sense when you get there.
        //
        // The cast back to int is safe here and only here: a one-element range is one
        // int, so it cannot have overflowed.
        throw new NotImplementedException();
    }

    /// <summary>Sets element <paramref name="index"/> to <paramref name="value"/>. O(log n).</summary>
    public void Update(int index, int value)
    {
        // TODO: implement. Validate the index with
        // ArgumentOutOfRangeException.ThrowIfNegative / ThrowIfGreaterThanOrEqual
        // against _length, then call UpdateAt(1, 0, _length, index, value).
        //
        // Note that this *sets* rather than adds. That matters for the recursion below:
        // an add could push the new value down and fix the ancestors by addition on the
        // way past, while a set has to reach the leaf before it knows what changed --
        // which is why UpdateAt recomputes each ancestor from its children on the way
        // back up rather than adjusting it by a delta.
        throw new NotImplementedException();
    }

    /// <summary>The sum of [<paramref name="left"/>, <paramref name="rightExclusive"/>). O(log n).</summary>
    public long RangeSum(int left, int rightExclusive)
    {
        // TODO: implement. Validate first -- left at least 0, rightExclusive at most
        // _length, and left no greater than rightExclusive -- then return
        // SumOf(1, 0, _length, left, rightExclusive).
        //
        // Note that left == rightExclusive is legal and must return 0, not throw. An
        // empty range is a normal answer, and being able to express one is half the
        // reason the ranges here are half-open.
        //
        // Validating in the public method rather than in the recursion is deliberate:
        // the recursion is called log n times per query and calls itself with ranges it
        // computed, which are correct by construction. Checking there would be checking
        // its own arithmetic against itself.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Fills the subtree rooted at <paramref name="node"/>, which covers
    /// [<paramref name="nodeLeft"/>, <paramref name="nodeRight"/>), from
    /// <paramref name="values"/>.
    /// </summary>
    private void BuildFrom(int[] values, int node, int nodeLeft, int nodeRight)
    {
        // TODO: implement. The base recursion; the other two are variations on it.
        //
        //   if the range is one element (nodeRight - nodeLeft == 1):
        //       _tree[node] = values[nodeLeft]
        //       return
        //   mid = (nodeLeft + nodeRight) / 2
        //   recurse into 2*node       covering [nodeLeft, mid)
        //   recurse into 2*node + 1   covering [mid, nodeRight)
        //   _tree[node] = _tree[2 * node] + _tree[2 * node + 1]
        //
        // The last line is the only line that does arithmetic, and it is the whole
        // structure: a node's value is its two children's, combined. Everything else is
        // navigation.
        //
        // Splitting at (nodeLeft + nodeRight) / 2 with half-open ranges means the two
        // halves are [nodeLeft, mid) and [mid, nodeRight), which touch exactly once and
        // overlap nowhere. With closed ranges you would need mid and mid+1 and would get
        // it wrong once. This is the half-open convention paying for itself.
        //
        // This is genuinely O(n), not O(n log n): there are at most 2n nodes and each is
        // visited once. Same argument as the heap's BuildFrom in chapter 7 -- building
        // bottom-up beats n top-down insertions -- arriving from a different direction.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Sets the leaf for <paramref name="index"/> within the subtree rooted at
    /// <paramref name="node"/>, and fixes every ancestor on the way back up.
    /// </summary>
    private void UpdateAt(int node, int nodeLeft, int nodeRight, int index, int value)
    {
        // TODO: implement. BuildFrom with a decision instead of two recursive calls.
        //
        //   if the range is one element:      _tree[node] = value; return
        //   mid = (nodeLeft + nodeRight) / 2
        //   if index < mid:  recurse left into [nodeLeft, mid)
        //   else:            recurse right into [mid, nodeRight)
        //   _tree[node] = _tree[2 * node] + _tree[2 * node + 1]
        //
        // One recursive call, not two. The index is in exactly one half, so descending
        // into both is not merely wasteful -- it writes the wrong leaf.
        //
        // The recombination line is identical to BuildFrom's and runs on exactly the
        // ancestors of the changed leaf, which is exactly the set of nodes whose sum
        // changed. That is the same "fix things on the way back up" shape as
        // BinarySearchTree's UpdateHeight and AvlTree's Balance -- three different
        // structures, one idea.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The sum of [<paramref name="left"/>, <paramref name="rightExclusive"/>) within
    /// the subtree rooted at <paramref name="node"/>.
    /// </summary>
    private long SumOf(int node, int nodeLeft, int nodeRight, int left, int rightExclusive)
    {
        // TODO: implement. The three cases from the header, in this order:
        //
        //   no overlap        rightExclusive <= nodeLeft || nodeRight <= left
        //                     -> return 0
        //   total overlap     left <= nodeLeft && nodeRight <= rightExclusive
        //                     -> return _tree[node]
        //   partial overlap   mid = (nodeLeft + nodeRight) / 2, and return the sum of
        //                     the two recursive calls
        //
        // Test them in that order. No-overlap first because the other two assume the
        // ranges meet; total-overlap second because it is the one that stops the
        // recursion early, and a version that checks it last still recurses to the
        // leaves and is O(n).
        //
        // Both comparisons in each case use the half-open convention, and the `<=` in
        // "rightExclusive <= nodeLeft" is doing real work: a query ending exactly where
        // a node begins does not overlap it. Write `<` there and every query silently
        // includes one element too many.
        //
        // No pruning is needed on the recursive calls -- a child that does not overlap
        // returns 0 from the first case, which is why the two calls can be written
        // unconditionally and added.
        throw new NotImplementedException();
    }
}
