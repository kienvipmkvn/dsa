// Segment Tree (range queries)  [structure]
//
// The problem
// -----------
// The second half of the trees chapter asks a different question. The first half asked
// "where is this value?" and answered it by following pointers down a tree. This half
// asks: **what is the sum of elements 3 through 900 -- and keep answering while I change
// individual elements.** A scoreboard with a million players is the picture: one score
// changes, then someone wants a range totalled, over and over.
//
// Either half of that is easy alone and the combination is not. The two obvious answers
// fail in mirror-image ways:
//
//   A plain array          update O(1) -- one assignment. Sum O(n) -- add up 897
//                          numbers.
//   A prefix-sum array     sum O(1) -- chapter 1's item -- but update O(n), because
//                          changing one element changes every prefix after it.
//
// One is instant at writing and linear at reading, the other exactly reversed, so a
// workload doing both is linear either way. That is a property of what is stored, not
// of how well it is coded.
//
// How you would get out of it
// ---------------------------
// The prefix-sum array is too rigid because every number in it depends on element 0, so
// one write invalidates everything after it. Store sums of *smaller* ranges instead,
// which fewer elements can invalidate.
//
// Take the small step first, because it nearly works: cut the array in half and store
// each half's total. Update fixes one element and one half-total, O(1). A query takes a
// half-total whenever the range swallows a whole half and otherwise adds elements one at
// a time -- worst case about n/2. Better, still linear. The idea is right and has not
// been pushed far enough.
//
// So do it again: halve the halves, store their totals, repeat until the pieces are
// single elements. Then a query needs at most a couple of stored pieces per level
// (a range that swallows a whole piece takes its total and stops descending), and an
// element belongs to exactly one piece per level, so an update fixes one number per
// level. log2(n) levels, so both are O(log n).
//
// Both structures in this half get **O(log n) on both**, and they do it the same way: do
// not store the elements, and do not store the totals. Store partial sums over ranges,
// arranged so any query is a handful of them and any update touches only a handful.
//
// The cost here is about 4n long longs of bookkeeping for n ints, plus a build pass
// before the first query. If the array is never written to after it is built, do not do
// any of this -- the prefix-sum array from chapter 1 answers in O(1) and this file is
// strictly worse. All of it is for the case where the array keeps changing.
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
// Where this shows up
// -------------------
// Competitive programming above all: the default answer to any "many queries and many
// updates on one array" problem, and generalising to min/max/gcd means one structure
// covers a family of them. Outside that, range aggregation in column-store and
// time-series databases does the same thing -- a query over a time window assembled from
// pre-aggregated blocks rather than raw rows -- and interval-overlap queries in
// computational geometry, which is where the name came from: the usual attribution is
// Jon Bentley in 1977, for asking which of a set of line *segments* cover a given point.
//
// No standard library in the six ships one; STDLIB.md has what they offer instead.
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
        if(index >= length_) throw std::out_of_range("");
        return static_cast<int>(range_sum(index, index + 1));
    }

    /// Sets element `index` to `value`. O(log n).
    void update(std::size_t index, int value) {
        if(index >= length_) throw std::out_of_range("");
        update_at(1, 0, length_, index, value);
    }

    /// The sum of [left, right_exclusive). O(log n).
    ///
    /// An empty range -- left equal to right_exclusive -- is 0 and is not an error.
    /// Anything past the end, or with right_exclusive below left, throws std::out_of_range.
    long long range_sum(std::size_t left, std::size_t right_exclusive) const {
        if(left > right_exclusive || right_exclusive > length_) throw std::out_of_range("");
        return sum_of(1, 0, length_, left, right_exclusive);
    }

private:
    /// Fills the subtree rooted at `node`, which covers [node_left, node_right), from
    /// `values`.
    void build_from(const std::vector<int> &values, std::size_t node, std::size_t node_left,
                    std::size_t node_right) {
        if(node_left == node_right - 1){
            tree_[node] = values[node_left];
        }
        else{
            std::size_t mid = (node_left + node_right) / 2;
            build_from(values, 2 * node, node_left, mid);
            build_from(values, 2 * node + 1, mid, node_right);
            tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
        }
    }

    /// Sets the leaf for `index` within the subtree rooted at `node`, and fixes every
    /// ancestor on the way back up.
    void update_at(std::size_t node, std::size_t node_left, std::size_t node_right,
                   std::size_t index, int value) {
        if(node_left == node_right - 1) tree_[node] = value;
        else{
            std::size_t mid = (node_left + node_right) / 2;
            if(index < mid){
                update_at(node * 2, node_left, mid, index, value);
            }
            else{
                update_at(node * 2 + 1, mid, node_right, index, value);
            }
            tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
        }
    }

    /// The sum of [left, right_exclusive) within the subtree rooted at `node`.
    long long sum_of(std::size_t node, std::size_t node_left, std::size_t node_right,
                     std::size_t left, std::size_t right_exclusive) const {
        if((node_right <= left) || (node_left >= right_exclusive)){
            return 0;
        }
        if(node_left >= left && node_right <= right_exclusive){
            return tree_[node];
        }
        else{
            std::size_t mid = (node_left + node_right) / 2;
            return sum_of(node * 2, node_left, mid, left, right_exclusive)
                 + sum_of(node * 2 + 1, mid, node_right, left, right_exclusive) ;
        }
    }

    /// The tree, indexed from 1. Slot 0 is unused. long long because the internal nodes
    /// hold sums, which overflow a 32-bit type long before the elements do.
    std::vector<long long> tree_;

    std::size_t length_;
};

} // namespace dsa
