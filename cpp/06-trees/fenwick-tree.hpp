// Fenwick Tree / BIT  [structure]
//
// The same job as SegmentTree -- point update, range sum, both O(log n) -- in about a
// quarter of the code and roughly twice as fast. Also known as a Binary Indexed Tree,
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
        // TODO: implement. Throw std::out_of_range when index >= length(), then return
        // values_[index]. Genuinely that.
        (void)index;
        throw std::logic_error("FenwickTree::value_at");
    }

    /// Sets element `index` to `value`. O(log n).
    void update(std::size_t index, int value) {
        // TODO: implement. Validate the index, then:
        //
        //   const long long delta = static_cast<long long>(value) - values_[index];
        //   values_[index] = value;
        //   add(index, delta);
        //
        // The delta is the whole reason values_ exists. The walk in add() can only add into
        // the slots that cover this element -- it has no way to overwrite them, because
        // each is a sum of several elements and it does not know the others.
        //
        // Compute the delta *before* overwriting values_[index]. Doing it after gives a
        // delta of 0 and an update that silently does nothing to the tree while the stored
        // value changes -- so value_at is right, range_sum is wrong, and the two disagree.
        // The suite has a case comparing exactly those two.
        //
        // Widen to long long before subtracting. `value - values_[index]` with two ints is
        // int arithmetic, and INT_MAX - INT_MIN overflows -- which in C++ is undefined
        // behaviour, not merely a wrong number, so an optimiser may assume it cannot
        // happen. The suite sets an element to INT_MAX and another to INT_MIN specifically
        // to reach this.
        //
        // A delta of 0 -- setting an element to what it already is -- is worth letting
        // through rather than special-casing. It costs one no-op walk and there is no
        // branch to get wrong.
        (void)index;
        (void)value;
        throw std::logic_error("FenwickTree::update");
    }

    /// The sum of [left, right_exclusive). O(log n).
    long long range_sum(std::size_t left, std::size_t right_exclusive) const {
        // TODO: implement. Validate -- right_exclusive at most length(), and left no
        // greater than right_exclusive -- then:
        //
        //   return prefix_sum(right_exclusive) - prefix_sum(left);
        //
        // One line, and it is the reason the ranges are half-open. prefix_sum(k) is the sum
        // of the first k elements, so prefix_sum(right) covers [0, right) and
        // prefix_sum(left) covers [0, left), and the difference is exactly [left, right).
        // No +1, no -1, and an empty range gives 0 for free because both terms are equal.
        //
        // Write the same thing with closed ranges and you get
        // prefix_sum(right + 1) - prefix_sum(left), which is correct and which you will get
        // wrong at least once.
        (void)left;
        (void)right_exclusive;
        throw std::logic_error("FenwickTree::range_sum");
    }

private:
    /// The lowest set bit of `i` -- the length of the range slot i covers.
    static std::size_t lowest_bit(std::size_t i) {
        // TODO: implement. `i & (~i + 1)`, and the header explains why that isolates
        // exactly the lowest set bit.
        //
        // `i & (0 - i)` and `i & (-i)` are the same expression; the C# file writes the
        // last of those because its indices are signed. Prefer `~i + 1` here: it is the
        // two's complement definition written out, it does not read like a sign error on
        // an unsigned type, and it does not trip MSVC's C4146.
        //
        // lowest_bit(0) is 0, which is why the walks are 1-based -- see the header. Do not
        // special-case it here; the callers are what must never pass 0.
        (void)i;
        throw std::logic_error("FenwickTree::lowest_bit");
    }

    /// The sum of the first `count` elements -- that is, of [0, count). Zero when count is 0.
    long long prefix_sum(std::size_t count) const {
        // TODO: implement. The downward walk.
        //
        //   long long total = 0;
        //   for (std::size_t i = count; i > 0; i -= lowest_bit(i)) total += tree_[i];
        //   return total;
        //
        // `i = count` with no +1, and this is the one place no conversion is needed:
        // internal slot i covers elements ending at public index i-1, so "the first count
        // elements" is slot count. Work through it on the table in the header until it is
        // obvious, because it is the one conversion that looks wrong and is right.
        //
        // The loop runs once per set bit in count, so at most log2(n) times. Writing it as
        // a plain `for (i = 1; i <= count; ++i) total += values_[i - 1];` is also correct
        // and is O(n), which passes every correctness case in the suite and makes the whole
        // structure pointless.
        (void)count;
        throw std::logic_error("FenwickTree::prefix_sum");
    }

    /// Adds `delta` to element `index`, in every slot whose range covers it.
    void add(std::size_t index, long long delta) {
        // TODO: implement. The upward walk, and the mirror of prefix_sum.
        //
        //   for (std::size_t i = index + 1; i < tree_.size(); i += lowest_bit(i))
        //       tree_[i] += delta;
        //
        // `index + 1` converts public 0-based to internal 1-based. Adding the low bit jumps
        // to the next slot whose range contains this element: from 5 it goes 5 -> 6 -> 8 ->
        // 16. Check that against the table -- 5 covers a[5], 6 covers a[5..6], 8 covers
        // a[1..8], and every one of those does contain element 5, while nothing between
        // them does.
        //
        // The bound is `i < tree_.size()`, not `<=`. tree_ has length()+1 slots indexed 0
        // through length(), so the largest valid internal index is length() -- which means
        // `<` against tree_.size() and `<=` against length() are both right, and mixing
        // them is wrong. Prove which one you have written rather than discovering it: this
        // off-by-one silently drops the update to the very last element for some lengths
        // and not others, which is why the suite checks every length from 1 to 17.
        (void)index;
        (void)delta;
        throw std::logic_error("FenwickTree::add");
    }

    /// Fills the tree from values_ in O(n), rather than by n updates.
    void build_in_place() {
        // TODO: implement. The clever O(n) build, which is four lines.
        //
        //   for (std::size_t i = 1; i <= values_.size(); ++i):
        //       tree_[i] += values_[i - 1];
        //       const std::size_t parent = i + lowest_bit(i);
        //       if (parent <= values_.size()) tree_[parent] += tree_[i];
        //
        // Read it as: each slot first absorbs its own element, and then -- because by the
        // time the loop reaches i, every slot below it has finished -- pushes its
        // now-complete total up into the one slot above that contains it. Every slot is
        // touched twice, so this is O(n).
        //
        // The obvious alternative is n calls to add(), which is O(n log n) and completely
        // correct. Write that first if this does not click, get the tests green, then come
        // back and replace it -- the suite checks the result and not the route, and it has
        // a case comparing a built tree against one filled by n updates.
        //
        // Note `tree_[i] +=` rather than `=`. The slots are zero from the assign in the
        // constructor, so it reads the same on the first touch, and it must be += for the
        // push-up from below to survive.
        throw std::logic_error("FenwickTree::build_in_place");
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
