// Segment Tree (range queries)  [structure]
//
// The second half of the trees chapter asks a different question. The first half asked
// "where is this value?" and answered it by following pointers down a tree. This half
// asks: **what is the sum of elements 3 through 900 -- and keep answering while I change
// individual elements.**
//
// Either half of that is easy alone and the combination is not:
//
//   A plain array          update O(1), sum O(n).
//   A prefix-sum array     sum O(1) -- chapter 1's item -- but update O(n), because
//                          changing one element changes every prefix after it.
//
// Both structures in this half get **O(log n) on both**, and they do it the same way: do
// not store the elements, and do not store the totals. Store partial sums over ranges,
// arranged so any query is a handful of them and any update touches only a handful.
//
// The one idea here
// -----------------
// **Every slot of the tree array stores the sum of a range, and the two slots below it
// store the sums of that range's two halves.** For [5, 3, 7, 1]:
//
//                       16                   node 1 covers [0,4)
//                     /    \
//                    8      8                node 2 covers [0,2), node 3 covers [2,4)
//                   / \    / \
//                  5   3  7   1              nodes 4..7 cover one element each
//
// Two things follow, and they are the whole structure:
//
//   **A query is a handful of nodes.** The sum of [1,4) is 3 + 8 -- one leaf and one
//   internal node -- rather than three additions. Any range decomposes into at most
//   2*log2(n) nodes that are already summed.
//
//   **An update is a path.** Changing element 2 changes the leaf, its parent and the
//   root: log2(n) slots, and nothing else.
//
// The layout is the one the binary heap uses in chapter 7, without the nodes: node i's
// children are 2i and 2i+1, and the tree lives in a flat array with **index 1 as the
// root**. Starting at 1 is what makes those formulas that short -- at index 0 the
// children of 0 would be 0 and 1, and the root would be its own child. Slot 0 is left
// unused.
//
// This file has no TreeNode, no left, no right and no pointer of any kind. The tree is in
// the index arithmetic and nowhere else. Half of this chapter is pointers and half is
// arithmetic; noticing which half you are in is most of understanding it.
//
// Why the array is 4n long
// ------------------------
// A perfectly balanced tree over n leaves needs 2n slots. But n is not usually a power of
// two, and the recursive halving below produces a tree of depth ceil(log2(n)) whose bottom
// row is padded -- so the honest bound is 2 * 2^ceil(log2(n)), which is at most 4n. Every
// implementation everywhere allocates 4n and moves on. It is a bound, not a formula: 4n
// for n = 5 is 20 slots to hold 5 elements, and the spare ones are never read.
//
// Every method is the same recursion
// ----------------------------------
// build_from, update_at and sum_of are all "here is a node and the range it covers;
// recurse into the halves". A node does not know its own range -- there is nowhere to
// store it and no need, because the range is determined by the path taken to reach the
// node, so it is passed down. That is why every private method here has four parameters
// where a pointer-based tree would have one. It is the cost of having no nodes.
//
// sum_of's three cases are the interesting part:
//
//   No overlap        The node's range and the query range do not meet. Return 0.
//   Total overlap     The node's range is entirely inside the query's. Its stored sum is
//                     exactly what is wanted -- **this is the case that makes the whole
//                     structure O(log n)**, because a whole subtree is answered with one
//                     array read.
//   Partial overlap   Recurse into both halves and add.
//
// Getting the first two right is the difference between O(log n) and O(n). A version that
// recurses to the leaves and adds them up is correct, passes every correctness case in
// the suite, and is a linear scan wearing a tree costume.
//
// Time:  construction   O(n) -- each node computed once from its two children
//        update         O(log n) -- one root-to-leaf path
//        range_sum      O(log n) -- at most 2 nodes per level
//        value_at       O(log n) here; fenwick-tree.hpp does this in O(1), and says why
// Space: O(4n) long longs. Four times the data to answer questions about it, which is
//        the price, and the reason the Fenwick tree is worth learning afterwards.
//
// What it generalises to, and the Fenwick tree does not
// -----------------------------------------------------
// Nothing above uses any property of addition except associativity. Replace the `+` with
// min, max, gcd, bitwise or, or matrix multiplication and every line still works. That is
// why segment trees are the structure competitive programmers reach for, and why they are
// worth the extra code: fenwick-tree.hpp does this same job in a quarter of the lines and
// can only ever do sums, because it relies on being able to *subtract*.
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   long long                 64 bits, guaranteed. `long` is 32 bits on Windows and 64 on
//                             Linux, so it does not mean what C#'s `long` means. Ten
//                             thousand elements averaging a million each sum to 10^10,
//                             which overflows a 32-bit type silently and comes back
//                             negative -- a plausible wrong number rather than a crash,
//                             which is the worst kind.
//
//   std::vector<long long>    the whole structure, and therefore no destructor, no deleted
//                             copy constructor, and nothing to free. Copyable and movable
//                             for free.
//
//   std::size_t indices       unsigned, so a negative index is not expressible. The C#
//                             suite has cases for ValueAt(-1); those have no counterpart
//                             here, which is the same "unsigned catches it at the type
//                             level" story as the earlier chapters. What *is* still
//                             possible is an index at or past the end, and that is
//                             checked.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

/// A segment tree over a fixed-length int sequence, answering range sums and point
/// updates in logarithmic time.
class SegmentTree {
public:
    /// Builds a segment tree over a copy of `values`. O(n).
    ///
    /// Written out apart from the build itself: a guard and an allocation.
    explicit SegmentTree(const std::vector<int> &values) : length_(values.size()) {
        if (values.empty()) throw std::invalid_argument("a segment tree needs at least one element");
        tree_.assign(4 * length_, 0);
        build_from(values, 1, 0, length_);
    }

    std::size_t length() const { return length_; }

    /// The current value at `index`. O(log n). Throws std::out_of_range past the end.
    int value_at(std::size_t index) const {
        // TODO: implement. Validate the index, then return
        // static_cast<int>(range_sum(index, index + 1)) -- a range of one element is that
        // element.
        //
        // O(log n) for something an array does in O(1), and worth noticing rather than
        // fixing: this structure does not keep the elements anywhere. It only stores sums,
        // and a single element is just the smallest possible range. FenwickTree keeps a
        // copy of the raw values and answers this in O(1), for reasons that will make
        // sense when you get there.
        //
        // The narrowing cast back to int is safe here and only here: a one-element range
        // is one int, so it cannot have overflowed.
        (void)index;
        throw std::logic_error("SegmentTree::value_at");
    }

    /// Sets element `index` to `value`. O(log n).
    void update(std::size_t index, int value) {
        // TODO: implement. Throw std::out_of_range when index >= length_, then call
        // update_at(1, 0, length_, index, value).
        //
        // One comparison is enough, unlike the C# version's two: std::size_t is unsigned,
        // so there is no negative index to reject separately. Same argument as every
        // earlier chapter.
        //
        // Note that this *sets* rather than adds. That matters for the recursion: an add
        // could push the new value down and fix the ancestors by addition on the way past,
        // while a set has to reach the leaf before it knows what changed -- which is why
        // update_at recomputes each ancestor from its children on the way back up rather
        // than adjusting it by a delta.
        (void)index;
        (void)value;
        throw std::logic_error("SegmentTree::update");
    }

    /// The sum of [left, right_exclusive). O(log n).
    ///
    /// An empty range -- left equal to right_exclusive -- is 0 and is not an error.
    /// Anything past the end, or with right_exclusive below left, throws std::out_of_range.
    long long range_sum(std::size_t left, std::size_t right_exclusive) const {
        // TODO: implement. Validate first -- right_exclusive at most length_, and left no
        // greater than right_exclusive -- then return sum_of(1, 0, length_, left,
        // right_exclusive).
        //
        // Those two checks together also cover left: if left <= right_exclusive <= length_
        // then left is in range too, so a third comparison would be redundant. Convince
        // yourself of that rather than adding one.
        //
        // left == right_exclusive is legal and must return 0, not throw. An empty range is
        // a normal answer, and being able to express one is half the reason the ranges
        // here are half-open. (Half-open also means adjacent ranges chain without an
        // off-by-one: [a,b) and [b,c) are exactly [a,c). The suite checks that as a
        // property.)
        //
        // Validating in the public method rather than in the recursion is deliberate: the
        // recursion is called log n times per query and calls itself with ranges it
        // computed, which are correct by construction. Checking there would be checking
        // its own arithmetic against itself.
        (void)left;
        (void)right_exclusive;
        throw std::logic_error("SegmentTree::range_sum");
    }

private:
    /// Fills the subtree rooted at `node`, which covers [node_left, node_right), from
    /// `values`.
    void build_from(const std::vector<int> &values, std::size_t node, std::size_t node_left,
                    std::size_t node_right) {
        // TODO: implement. The base recursion; the other two are variations on it.
        //
        //   if (node_right - node_left == 1):        one element
        //       tree_[node] = values[node_left];
        //       return;
        //   mid = (node_left + node_right) / 2;
        //   build_from(values, 2 * node,     node_left, mid);
        //   build_from(values, 2 * node + 1, mid,       node_right);
        //   tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
        //
        // The last line is the only line that does arithmetic, and it is the whole
        // structure: a node's value is its two children's, combined. Everything else is
        // navigation.
        //
        // Splitting at (node_left + node_right) / 2 with half-open ranges gives halves
        // that touch exactly once and overlap nowhere. With closed ranges you would need
        // mid and mid+1 and would get it wrong once. This is the half-open convention
        // paying for itself.
        //
        // This is genuinely O(n), not O(n log n): there are at most 2n nodes and each is
        // visited once. Same argument as the heap's build_from in chapter 7 -- building
        // bottom-up beats n top-down insertions.
        (void)values;
        (void)node;
        (void)node_left;
        (void)node_right;
        throw std::logic_error("SegmentTree::build_from");
    }

    /// Sets the leaf for `index` within the subtree rooted at `node`, and fixes every
    /// ancestor on the way back up.
    void update_at(std::size_t node, std::size_t node_left, std::size_t node_right,
                   std::size_t index, int value) {
        // TODO: implement. build_from with a decision instead of two recursive calls.
        //
        //   if (node_right - node_left == 1): tree_[node] = value; return;
        //   mid = (node_left + node_right) / 2;
        //   if (index < mid) recurse left into [node_left, mid)
        //   else             recurse right into [mid, node_right)
        //   tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
        //
        // One recursive call, not two. The index is in exactly one half, so descending
        // into both is not merely wasteful -- it writes the wrong leaf.
        //
        // The recombination line is identical to build_from's and runs on exactly the
        // ancestors of the changed leaf, which is exactly the set of nodes whose sum
        // changed. That is the same "fix things on the way back up" shape as
        // BinarySearchTree's update_height and AvlTree's balance -- three structures, one
        // idea.
        (void)node;
        (void)node_left;
        (void)node_right;
        (void)index;
        (void)value;
        throw std::logic_error("SegmentTree::update_at");
    }

    /// The sum of [left, right_exclusive) within the subtree rooted at `node`.
    long long sum_of(std::size_t node, std::size_t node_left, std::size_t node_right,
                     std::size_t left, std::size_t right_exclusive) const {
        // TODO: implement. The three cases from the header, in this order:
        //
        //   no overlap        right_exclusive <= node_left || node_right <= left
        //                     -> return 0
        //   total overlap     left <= node_left && node_right <= right_exclusive
        //                     -> return tree_[node]
        //   partial overlap   mid = (node_left + node_right) / 2, return the sum of the
        //                     two recursive calls
        //
        // Test them in that order. No-overlap first because the other two assume the
        // ranges meet; total-overlap second because it is what stops the recursion early,
        // and a version that checks it last still recurses to the leaves and is O(n).
        //
        // The `<=` in "right_exclusive <= node_left" is doing real work: a query ending
        // exactly where a node begins does not overlap it. Write `<` there and every query
        // silently includes one element too many.
        //
        // No pruning is needed on the recursive calls -- a child that does not overlap
        // returns 0 from the first case -- so the two calls can be written unconditionally
        // and added.
        (void)node;
        (void)node_left;
        (void)node_right;
        (void)left;
        (void)right_exclusive;
        throw std::logic_error("SegmentTree::sum_of");
    }

    /// The tree, indexed from 1. Slot 0 is unused. long long because the internal nodes
    /// hold sums, which overflow a 32-bit type long before the elements do.
    std::vector<long long> tree_;

    std::size_t length_;
};

} // namespace dsa
