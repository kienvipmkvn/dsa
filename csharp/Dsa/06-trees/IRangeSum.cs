// Range queries -- the contract SegmentTree and FenwickTree share  [structure]
//
// The second half of the trees chapter, and it is about a different question. The
// first half asked "where is this value?" and answered it by following pointers down a
// tree. This half asks:
//
//     **What is the sum of elements 3 through 900 -- and keep answering it while I
//     change individual elements.**
//
// Either half of that is easy on its own and the combination is not:
//
//   A plain array          Update is O(1). Sum is O(n), because you add them up.
//   A prefix-sum array     Sum is O(1) -- prefix[r] - prefix[l], which is chapter 1's
//   (chapter 1)            item. Update is O(n), because changing one element changes
//                          every prefix after it.
//
// So the obvious two answers are each O(1) on one operation and O(n) on the other, and
// a workload that does both is O(n) either way. Both structures here get **O(log n) on
// both**, and they do it with the same idea: do not store the elements, and do not
// store the totals. Store partial sums over ranges, arranged so that any query is a
// handful of them and any update touches only a handful.
//
// Neither one has a node in it
// ----------------------------
// This is the connection with the first half, and it is worth being explicit about.
// Both files are trees. Neither has a TreeNode, a Left, a Right, or a pointer of any
// kind -- they are trees flattened into a flat array and navigated by arithmetic on
// the index, exactly as the binary heap in chapter 7 will be. The tree is in the index
// arithmetic and nowhere else.
//
// Half of this chapter is pointers and half is index arithmetic. Noticing which half
// you are in is most of understanding it.
//
// The two implementations
// -----------------------
//   SegmentTree   Each array slot covers a range and stores its sum. The root covers
//                 everything, its children cover the two halves, and so on down to
//                 single elements. Conceptually clear, generalises to any associative
//                 operation -- min, max, gcd, matrix product -- and is about 80 lines.
//   FenwickTree   The same result from an index trick with binary arithmetic. About 20
//                 lines, roughly twice as fast, sums only, and completely opaque until
//                 you have drawn it once.
//
// Write the segment tree first. The Fenwick tree is the better structure for this exact
// job and the worse one to meet first, because its correctness is not visible from its
// code -- and you will believe it much more readily once you have something to check it
// against. Which is also how the tests are arranged: both run the same shared suite.
//
// Why this half has an interface and the first half had a base class
// ------------------------------------------------------------------
// BinarySearchTree and AvlTree shared their entire algorithm and differed in one
// method, so a base class was right. These two share their entire *contract* and not
// one line of implementation -- one recurses over ranges, the other adds and subtracts
// the low bit of an index -- so an interface is right. Same reasoning as chapters 3, 4
// and 5, reached from the opposite direction, and in the same chapter as its opposite.
//
// About the long
// --------------
// RangeSum returns long, not int. Ten thousand elements averaging a million each sum to
// 10^10, which overflows a 32-bit int silently and gives a negative answer. The
// elements themselves stay int because that is what is being stored; the accumulator
// widens because that is what is being computed. Both files keep their internal arrays
// as long for the same reason.
//
// This is not padding for the sake of a lesson. Summing into a type the same width as
// the elements is one of the most common real bugs in this area, it produces a plausible
// wrong number rather than a crash, and RangeSumOfLargeValuesDoesNotOverflow is in the
// shared suite specifically to fail on it.
//
// Half-open ranges
// ----------------
// RangeSum(left, rightExclusive) does not include the right end. So RangeSum(0, Length)
// is the whole array, RangeSum(3, 4) is one element, and RangeSum(3, 3) is 0.
//
// This is a real decision and it is the one the standard library makes everywhere --
// begin/end, Skip/Take, Python slices, LINQ. Two things it buys, both of which show up
// in these files: adjacent ranges chain without an off-by-one (a..b and b..c cover
// a..c), and an empty range is expressible at all, which a closed range cannot do
// without a special case. The cost is that everyone gets `RangeSum(0, 3)` wrong once
// and expects four elements.
//
// Time:  Update / RangeSum   O(log n) for both implementations
//        construction        O(n) for both -- and note this is genuinely O(n), not
//                            n updates at O(log n) each, for the same reason the
//                            heap's BuildFrom is
//        ValueAt / Length    O(1) for Fenwick's stored values; see the files
// Space: O(n) -- 4n longs for the segment tree, n+1 for the Fenwick

namespace Dsa.Trees;

/// <summary>
/// A fixed-length sequence of ints supporting point updates and range sums, both in
/// logarithmic time.
///
/// <para>
/// Note what is missing and why the structure is what it is: there is no Insert, no
/// Remove, and no way to change the length. Both implementations precompute a shape
/// that depends on the length, so growing means rebuilding. This is the first
/// structure in the repo that is deliberately fixed-size, and the restriction is what
/// pays for the O(log n).
/// </para>
/// </summary>
public interface IRangeSum
{
    /// <summary>How many elements the sequence has. Fixed at construction.</summary>
    int Length { get; }

    /// <summary>
    /// The current value at <paramref name="index"/>. Throws
    /// <see cref="ArgumentOutOfRangeException"/> outside [0, Length).
    /// </summary>
    int ValueAt(int index);

    /// <summary>
    /// Sets the element at <paramref name="index"/> to <paramref name="value"/> --
    /// replacing it, not adding to it. O(log n).
    /// </summary>
    void Update(int index, int value);

    /// <summary>
    /// The sum of the elements in [<paramref name="left"/>,
    /// <paramref name="rightExclusive"/>). O(log n).
    ///
    /// <para>
    /// An empty range -- left equal to rightExclusive -- is 0 and is not an error.
    /// Anything outside [0, Length] or with rightExclusive below left throws
    /// <see cref="ArgumentOutOfRangeException"/>.
    /// </para>
    /// </summary>
    long RangeSum(int left, int rightExclusive);
}
