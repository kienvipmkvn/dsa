// Fenwick Tree / BIT  [structure]
//
// The problem
// -----------
// SegmentTree already solved this exact workload -- point update, range sum, both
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
// SegmentTree -- narrower is the price of cheaper here, not a free win.
//
// The same job as SegmentTree in about a quarter of the code and roughly twice as fast.
// Also known as a Binary Indexed Tree,
// which is the better name because it says where the tree is: **in the binary
// representation of the index**. There is no node, no left, no right, and no recursion
// anywhere in this file.
//
// It is the least obvious structure in the repo. Write SegmentTree first so you have
// something to check it against, then come here, then draw the picture below on paper
// before writing a line.
//
// The one idea
// ------------
// Index the internal array from 1. Then **slot i stores the sum of the r elements
// ending at i, where r is the value of the lowest set bit of i.**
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
// Slot 8 covers eight elements, slot 4 covers four, the odd slots cover one each. The
// ranges are exactly the ones that let any prefix be assembled from a few of them, and
// which few is read straight off the binary representation:
//
//     prefix sum of a[1..7]  =  tree[7] + tree[6] + tree[4]
//                               a[7]   + a[5..6] + a[1..4]
//
//     7 = 0111 -> strip the low bit -> 6 = 0110 -> strip -> 4 = 0100 -> strip -> 0
//
// Every step removes one set bit, so the walk is as long as the number of 1 bits in the
// index -- at most log2(n) steps. That is the entire query algorithm: add tree[i], then
// clear the lowest set bit, repeat until zero.
//
// The update walk goes the other way. Element i is contained in the ranges of slot i,
// then the next slot up that covers it, and so on -- and the next such slot is found by
// *adding* the lowest set bit rather than subtracting it. Same number of steps.
//
//     update index 5:  5 (0101) -> 6 (0110) -> 8 (1000) -> 16, past the end, stop
//
// Two walks, both driven by the lowest set bit, in opposite directions. That is the
// whole file.
//
// i & (-i), and why it is the lowest set bit
// ------------------------------------------
// The expression you will write four times is `i & (-i)`, and it deserves thirty
// seconds rather than being copied.
//
// Two's complement negation is "flip every bit, then add one". Flipping turns the run
// of trailing zeros into trailing ones and the lowest 1 into a 0; adding one carries
// through that run of ones and lands exactly on the flipped lowest bit, restoring it,
// while leaving everything above it inverted. So i and -i agree on exactly one bit --
// the lowest set one -- and the AND isolates it.
//
//     i  = 12 = 00001100
//     -i =      11110100        (invert to 11110011, then +1)
//     &  =      00000100  = 4   the lowest set bit
//
// This is chapter 18 arriving early, and it is the only place in the repo where a bit
// trick is load-bearing rather than decorative.
//
// Off by one, twice, on purpose
// -----------------------------
// The internal array is 1-based because the bit trick needs it: `i & (-i)` is 0 when i
// is 0, so an index of 0 would loop forever in one direction and stand still in the
// other. The public API is 0-based like everything else in this repo.
//
// So every public method converts, and the conversion is where the bugs are. Keep the
// rule explicit: **the public index k is the internal index k+1**. Write the conversion
// once at the top of each method rather than sprinkling +1 through the arithmetic.
//
// Prefix sums, and why this cannot do min
// ---------------------------------------
// This structure natively answers *prefix* sums -- a[0..k) -- and gets an arbitrary
// range by subtracting two of them:
//
//     RangeSum(left, right) = prefix(right) - prefix(left)
//
// That subtraction is why the Fenwick tree is a sums-only structure. A segment tree
// stores each range's answer directly, so it works for min, max, gcd or anything else
// associative; this one only ever computes prefixes and takes differences, and there is
// no way to subtract a minimum back out of another minimum. Cheaper, faster, narrower.
//
// Why there is a separate copy of the values
// ------------------------------------------
// A Fenwick tree natively supports *add*, not *set*: the update walk adds a delta into
// every slot covering the index. But IRangeSum.Update sets, so this file has to know
// what was there before in order to compute the delta.
//
// It could get that with a prefix-sum difference -- two O(log n) walks -- but keeping a
// plain int[] of the current values is simpler, makes ValueAt O(1) where SegmentTree
// needs O(log n), and costs n ints. That is the trade, and it is a good one; note that
// it also means this class has two representations of the same data that must agree,
// which is exactly the situation every other file in this repo has warned about. Here
// it is worth it, and the discipline is that _values is only ever written on the line
// immediately next to the walk that consumes the delta.
//
// Time:  construction   O(n) -- see BuildInPlace, which is not n updates
//        Update         O(log n) -- one walk up, adding the low bit
//        RangeSum       O(log n) -- two prefix walks down, stripping the low bit
//        ValueAt        O(1) -- straight out of _values
// Space: n+1 longs for the tree plus n ints for the values, against the segment tree's
//        4n longs. Both O(n), and this one is about a third of the constant.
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
// Porting this to C++
// -------------------
//   * `i & (-i)` on an unsigned type is fine and well defined; on a *signed* type,
//     negating the most negative value is undefined behaviour. Indices here are always
//     positive and small so it does not bite, but the C++ file uses a signed int
//     deliberately and says so, because `-i` on a std::size_t is a wrap-around that
//     happens to give the right answer and is horrible to read.
//   * `long` is 32 bits on Windows in C++; use `long long`.

namespace Dsa.Trees;

/// <summary>
/// A Fenwick tree (binary indexed tree) over a fixed-length int sequence, answering
/// range sums and point updates in logarithmic time.
/// </summary>
public sealed class FenwickTree : IRangeSum
{
    /// <summary>
    /// The tree, 1-based: _tree[i] holds the sum of the (i &amp; -i) elements ending at
    /// internal index i. _tree[0] is unused and must stay 0 -- the query walk stops
    /// when the index reaches 0 and never reads it.
    /// </summary>
    private readonly long[] _tree;

    /// <summary>
    /// The current element values, 0-based, so that Update can compute a delta and
    /// ValueAt can answer in O(1). See the header for why this duplication is here.
    /// </summary>
    private readonly int[] _values;

    /// <summary>
    /// Builds a Fenwick tree over a copy of <paramref name="values"/>. O(n).
    ///
    /// <para>
    /// Written out apart from the build itself: guards and allocations.
    /// </para>
    /// </summary>
    public FenwickTree(int[] values)
    {
        ArgumentNullException.ThrowIfNull(values);
        if (values.Length == 0)
        {
            throw new ArgumentException("a Fenwick tree needs at least one element", nameof(values));
        }

        _values = [.. values];
        _tree = new long[values.Length + 1];
        BuildInPlace();
    }

    public int Length => _values.Length;

    /// <summary>
    /// The current value at <paramref name="index"/>. O(1), straight out of the stored
    /// copy -- and note that SegmentTree needs O(log n) for the same question, because
    /// it does not keep one.
    /// </summary>
    public int ValueAt(int index)
    {
        // TODO: implement. Validate the index against [0, Length), then return
        // _values[index]. Genuinely that.
        throw new NotImplementedException();
    }

    /// <summary>Sets element <paramref name="index"/> to <paramref name="value"/>. O(log n).</summary>
    public void Update(int index, int value)
    {
        // TODO: implement. Validate the index, then:
        //
        //   delta = value - _values[index]
        //   _values[index] = value
        //   Add(index, delta)
        //
        // The delta is the whole reason _values exists. The walk in Add can only add
        // into the slots that cover this element -- it has no way to overwrite them,
        // because each one is a sum of several elements and it does not know the others.
        //
        // Compute the delta *before* overwriting _values[index]. Doing it after gives a
        // delta of 0 and an update that silently does nothing to the tree while the
        // stored value changes -- so ValueAt is right, RangeSum is wrong, and the two
        // disagree. UpdatingThenSummingAgreesWithValueAt is what catches it.
        //
        // A delta of 0 -- setting an element to what it already is -- is worth letting
        // through rather than special-casing. It costs one no-op walk and it means there
        // is no branch to get wrong.
        throw new NotImplementedException();
    }

    /// <summary>The sum of [<paramref name="left"/>, <paramref name="rightExclusive"/>). O(log n).</summary>
    public long RangeSum(int left, int rightExclusive)
    {
        // TODO: implement. Validate as IRangeSum specifies -- left at least 0,
        // rightExclusive at most Length, left no greater than rightExclusive -- then:
        //
        //   return PrefixSum(rightExclusive) - PrefixSum(left);
        //
        // One line, and it is the reason the ranges are half-open. PrefixSum(k) is
        // defined below as the sum of the first k elements, so PrefixSum(right) covers
        // [0, right) and PrefixSum(left) covers [0, left), and the difference is exactly
        // [left, right). No +1, no -1, and an empty range gives 0 for free because both
        // terms are the same.
        //
        // Write the same thing with closed ranges and you get
        // PrefixSum(right + 1) - PrefixSum(left), which is correct and which you will
        // get wrong at least once.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The sum of the first <paramref name="count"/> elements -- that is, of
    /// [0, count). Zero when count is 0.
    /// </summary>
    private long PrefixSum(int count)
    {
        // TODO: implement. The downward walk.
        //
        //   total = 0
        //   i = count                 <-- already the internal index, and this is the
        //                                 one place no +1 is needed: internal slot i
        //                                 covers elements ending at public index i-1,
        //                                 so "the first count elements" is slot count.
        //                                 Work through it on the table in the header
        //                                 until it is obvious, because it is the one
        //                                 conversion that looks wrong and is right.
        //   while i > 0:
        //       total += _tree[i]
        //       i -= i & (-i)         <-- strip the lowest set bit
        //   return total
        //
        // `i -= i & (-i)` and `i &= i - 1` are the same operation, and the second is
        // shorter. Use the first here: it is the mirror image of the `i += i & (-i)` in
        // Add, and having the two walks look like each other is worth more than one
        // character.
        //
        // The loop runs once per set bit in count, so at most log2(n) times.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Adds <paramref name="delta"/> to element <paramref name="index"/>, in every slot
    /// whose range covers it.
    /// </summary>
    private void Add(int index, long delta)
    {
        // TODO: implement. The upward walk, and the mirror of PrefixSum.
        //
        //   i = index + 1             <-- public 0-based to internal 1-based
        //   while i < _tree.Length:
        //       _tree[i] += delta
        //       i += i & (-i)         <-- add the lowest set bit
        //   (no return)
        //
        // Adding the low bit jumps to the next slot whose range contains this element.
        // Starting from 5: 5 -> 6 -> 8 -> 16. Check that against the table in the header
        // -- 5 covers a[5], 6 covers a[5..6], 8 covers a[1..8], and every one of those
        // does contain element 5, while nothing between them does.
        //
        // The bound is `i < _tree.Length`, not `<=`. _tree has Length+1 slots indexed 0
        // through Length, and the largest valid internal index is Length -- so `<` is
        // correct against the array's length and `<=` would be correct against Length.
        // Write whichever you can prove, and prove it now rather than after the tests go
        // red, because this off-by-one silently drops the update to the very last
        // element in some sizes and not others.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Fills the tree from <see cref="_values"/> in O(n), rather than by n updates.
    /// </summary>
    private void BuildInPlace()
    {
        // TODO: implement. The clever O(n) build, which is four lines.
        //
        //   for i from 1 to Length:
        //       _tree[i] += _values[i - 1]
        //       parent = i + (i & (-i))
        //       if parent <= Length:
        //           _tree[parent] += _tree[i]
        //
        // Read it as: each slot first absorbs its own element, and then -- because by
        // the time the loop reaches i, every slot below it has already finished --
        // pushes its now-complete total up into the one slot above that contains it.
        // Every slot is touched twice, so this is O(n).
        //
        // The obvious alternative is n calls to Add, which is O(n log n) and completely
        // correct. Write that first if this does not click, get the tests green, then
        // come back and replace it -- the suite checks the result and not the route, so
        // it will tell you whether the clever version agrees with the simple one.
        //
        // Note _tree[i] += rather than =. The slots are zero from allocation, so it
        // reads the same on the first touch, and it must be += for the push-up from
        // below to survive.
        throw new NotImplementedException();
    }
}
