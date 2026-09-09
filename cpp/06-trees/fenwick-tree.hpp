// Fenwick Tree / BIT  [structure]
//
// The problem
// -----------
// segment-tree.hpp already solved this exact workload -- point update, range sum, both
// O(log n) -- so the honest question is why a second structure exists at all. Two
// reasons, and both are the kind that only show up once the theory is settled:
//
//   Memory      4n numbers of bookkeeping to answer questions about n numbers.
//   Constants   every query is a recursion carrying four parameters, two branches per
//               level, an overlap test at each one. O(log n) with a fat constant is
//               still O(log n) and still several times slower than it needs to be.
//
// So try giving something up and see how much cheaper it gets. Sums have a property
// that min and max do not: they can be undone. If subtraction is allowed, an arbitrary
// range never has to be stored as a thing in its own right --
//
//     sum(l, r) = prefix(r) - prefix(l)
//
// -- and the only question left is how to keep *prefixes* cheap while elements change.
// That is a strictly smaller problem than the one the segment tree solves, so it ought
// to have a smaller answer.
//
// How you would get to it
// -----------------------
// A prefix has to be assembled out of stored pieces. The segment tree's pieces are the
// halves, quarters and eighths of the whole array -- but a prefix always starts at the
// beginning, so most of that machinery goes unused. Which pieces are actually worth
// storing?
//
// Write the index in binary. 7 is 111, which is 4 + 2 + 1, and that decomposition is
// already a plan: cover a[1..4], then a[5..6], then a[7]. Every number is a sum of
// distinct powers of two and every power of two can be one block, so **every prefix is
// a sum of at most log2(n) blocks -- and which blocks is read straight off the binary
// representation of the index.**
//
// That is the whole invention. Store, at slot i, the sum of the block that ends at i
// and is as long as the lowest set bit of i. A prefix becomes "add slot i, strip its
// lowest set bit, repeat"; an update is the same walk run the other way. n+1 numbers,
// no recursion, two while loops.
//
// The cost is exactly what was given up on the way in: this can only do sums, or
// anything else that can be subtracted back out again. There is no way to remove a
// minimum from a minimum. If the query is min, max or gcd, close this file and use
// segment-tree.hpp -- narrower is the price of cheaper here, not a free win.
//
// The same job as segment-tree.hpp in about a quarter of the code and roughly twice as
// fast. Also known as a Binary Indexed Tree,
// which is the better name because it says where the tree is: **in the binary
// representation of the index**. There is no node, no left, no right, and no recursion
// anywhere in this file.
//
// It is the least obvious structure in the repo. Write segment-tree.hpp first so you have
// something to check it against, then come here, then draw the table below on paper
// before writing a line.
//
// The one idea
// ------------
// Index the internal array from 1. Then **slot i stores the sum of the r elements ending
// at i, where r is the value of the lowest set bit of i.**
//
//     i   binary   lowest set bit   slot i holds
//     1    0001          1          a[1]
//     2    0010          2          a[1..2]
//     3    0011          1          a[3]
//     4    0100          4          a[1..4]
//     5    0101          1          a[5]
//     6    0110          2          a[5..6]
//     7    0111          1          a[7]
//     8    1000          8          a[1..8]
//
// The ranges are exactly the ones that let any prefix be assembled from a few of them,
// and which few is read straight off the binary representation:
//
//     prefix sum of a[1..7]  =  tree[7] + tree[6] + tree[4]
//                               a[7]   + a[5..6] + a[1..4]
//
//     7 = 0111 -> strip the low bit -> 6 = 0110 -> strip -> 4 = 0100 -> strip -> 0
//
// Every step removes one set bit, so the walk is as long as the number of 1 bits in the
// index -- at most log2(n) steps. That is the entire query algorithm.
//
// The update walk goes the other way. Element i is contained in the ranges of slot i, then
// the next slot up that covers it, and the next such slot is found by *adding* the lowest
// set bit rather than subtracting it:
//
//     update index 5:  5 (0101) -> 6 (0110) -> 8 (1000) -> 16, past the end, stop
//
// Two walks, both driven by the lowest set bit, in opposite directions. That is the file.
//
// Why lowest_bit is what it is
// ----------------------------
// Two's complement negation is "flip every bit, then add one". Flipping turns the run of
// trailing zeros into trailing ones and the lowest 1 into a 0; adding one carries through
// that run and lands exactly on the flipped lowest bit, restoring it, while leaving
// everything above it inverted. So i and its negation agree on exactly one bit -- the
// lowest set one -- and an AND isolates it.
//
//     i        = 12 = 00001100
//     ~i + 1   =      11110100        (invert to 11110011, then +1)
//     &        =      00000100  = 4   the lowest set bit
//
// This is chapter 18 arriving early, and it is the only place in the repo where a bit
// trick is load-bearing rather than decorative.
//
// Off by one, twice, on purpose
// -----------------------------
// The internal array is 1-based because the trick needs it: the lowest set bit of 0 is 0,
// so an index of 0 would loop forever in one direction and stand still in the other. The
// public API is 0-based like everything else in this repo.
//
// So every public method converts, and the conversion is where the bugs are. Keep the rule
// explicit: **the public index k is the internal index k+1.** Write the conversion once at
// the top of each method rather than sprinkling +1 through the arithmetic.
//
// Prefix sums, and why this cannot do min
// ---------------------------------------
// This structure natively answers *prefix* sums and gets an arbitrary range by subtracting
// two of them:
//
//     range_sum(left, right) = prefix_sum(right) - prefix_sum(left)
//
// That subtraction is why it is a sums-only structure. A segment tree stores each range's
// answer directly, so it works for min, max, gcd or anything associative; this one only
// computes prefixes and takes differences, and there is no way to subtract a minimum back
// out of another minimum. Cheaper, faster, narrower.
//
// Why there is a separate copy of the values
// ------------------------------------------
// A Fenwick tree natively supports *add*, not *set*: the update walk adds a delta into
// every slot covering the index. But update() sets, so this file has to know what was
// there before in order to compute the delta.
//
// It could get that from a prefix-sum difference -- two O(log n) walks -- but keeping a
// plain vector of the current values is simpler, makes value_at O(1) where SegmentTree
// needs O(log n), and costs n ints. Note that it also means two representations of the
// same data that must agree, which is exactly the situation every other file in this repo
// has warned about. Here it is worth it, and the discipline is that values_ is only ever
// written on the line immediately next to the walk that consumes the delta.
//
// Time:  construction   O(n) -- see build_in_place, which is not n updates
//        update         O(log n) -- one walk up, adding the low bit
//        range_sum      O(log n) -- two prefix walks down, stripping the low bit
//        value_at       O(1) -- straight out of values_
// Space: n+1 long longs plus n ints, against the segment tree's 4n long longs. Both O(n),
//        and this one is about a third of the constant.
//
// Where this shows up
// -------------------
// Competitive programming, where it is the reflex answer whenever the query happens to
// be a sum. Its origin is more specific and worth knowing: Peter Fenwick described it
// in 1994 for **cumulative frequency tables in arithmetic coding**. A compressor needs,
// for every symbol, the total frequency of all symbols ordered before it -- a prefix
// sum -- and it bumps one symbol's count after every single character it encodes. That
// is this workload exactly, millions of times a second, which is why shaving the
// constant factor was worth inventing a narrower structure for. (Boris Ryabko published
// the same idea in 1989; the name that stuck is Fenwick's.)
//
// No standard library in the six ships one; see STDLIB.md.
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   ~i + 1 rather than -i     The C# file writes `i & (-i)`, which is idiomatic there
//                             because its indices are signed ints. Here they are
//                             std::size_t. Unary minus on an unsigned type is perfectly
//                             well defined -- it wraps, and gives exactly the same answer
//                             -- but it reads like a mistake, MSVC warns about it (C4146),
//                             and `~i + 1` says what it actually means: flip the bits and
//                             add one. Same instruction, better sentence.
//
//   long long                 64 bits, guaranteed. C++'s `long` is 32 bits on Windows and
//                             is not what C#'s `long` means.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

/// A Fenwick tree (binary indexed tree) over a fixed-length int sequence, answering range
/// sums and point updates in logarithmic time.
class FenwickTree {
public:
    /// Builds a Fenwick tree over a copy of `values`. O(n).
    ///
    /// Written out apart from the build itself: a guard and two allocations.
    explicit FenwickTree(const std::vector<int> &values) : values_(values) {
        if (values.empty()) throw std::invalid_argument("a Fenwick tree needs at least one element");
        tree_.assign(values.size() + 1, 0);
        build_in_place();
    }

    std::size_t length() const { return values_.size(); }

    /// The current value at `index`. O(1), straight out of the stored copy -- and note
    /// that SegmentTree needs O(log n) for the same question, because it does not keep one.
    int value_at(std::size_t index) const {
        if(index >= length()){
            throw std::out_of_range("");
        }
        return values_[index];
    }

    /// Sets element `index` to `value`. O(log n).
    void update(std::size_t index, int value) {
        if(index < 0 || index >= values_.size()){
            throw std::out_of_range(":");
        }
        const long long delta = static_cast<long long>(value) - values_[index];
        values_[index] = value;
        add(index, delta);
    }

    /// The sum of [left, right_exclusive). O(log n).
    long long range_sum(std::size_t left, std::size_t right_exclusive) const {
        if(right_exclusive > values_.size() || left > right_exclusive) throw std::out_of_range("");
        return prefix_sum(right_exclusive) - prefix_sum(left);
    }

private:
    /// The lowest set bit of `i` -- the length of the range slot i covers.
    static std::size_t lowest_bit(std::size_t i) {
        return i & (~i + 1);
    }

    /// The sum of the first `count` elements -- that is, of [0, count). Zero when count is 0.
    long long prefix_sum(std::size_t count) const {
        std::size_t index = count;
        long long total = 0;
        while(index > 0){
            total += tree_[index];
            index -= lowest_bit(index);
        }
        return total;
    }

    /// Adds `delta` to element `index`, in every slot whose range covers it.
    void add(std::size_t index, long long delta) {
        for (std::size_t i = index + 1; i < tree_.size(); i+=lowest_bit(i))
            tree_[i] += delta;
    }

    /// Fills the tree from values_ in O(n), rather than by n updates.
    void build_in_place() {
        for (std::size_t i = 1; i <= values_.size(); i++){
            tree_[i] += values_[i - 1];
            const std::size_t parent = i + lowest_bit(i);
            if(parent <= values_.size()) tree_[parent] += tree_[i];
        }
    }

    /// The tree, 1-based: tree_[i] holds the sum of the lowest_bit(i) elements ending at
    /// internal index i. tree_[0] is unused and must stay 0 -- the query walk stops when
    /// the index reaches 0 and never reads it.
    std::vector<long long> tree_;

    /// The current element values, 0-based, so update can compute a delta and value_at can
    /// answer in O(1).
    std::vector<int> values_;
};

} // namespace dsa
