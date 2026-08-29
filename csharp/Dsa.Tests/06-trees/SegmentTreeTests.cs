using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// Runs the whole shared contract against SegmentTree, plus the cases about the thing
/// that makes it a tree rather than a loop: that a query stops as soon as a node's range
/// is fully inside the query's, instead of descending to the leaves.
/// </summary>
public class SegmentTreeTests : RangeSumContractTests<SegmentTree>
{
    protected override SegmentTree Build(int[] values) => new(values);

    [Fact]
    public void AdjacentRangesChainWithoutAGap()
    {
        // The half-open convention's payoff, stated as a property rather than as an
        // example: [a,b) and [b,c) together are exactly [a,c), with no +1 anywhere and
        // nothing counted twice. A query whose overlap test uses < where it should use
        // <= double-counts the boundary element and fails here on every split.
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, 60).Select(_ => random.Next(-100, 100))];
        var sums = new SegmentTree(model);

        for (int a = 0; a <= 60; a++)
        {
            for (int b = a; b <= 60; b++)
            {
                for (int c = b; c <= 60; c += 7)
                {
                    Assert.Equal(sums.RangeSum(a, c), sums.RangeSum(a, b) + sums.RangeSum(b, c));
                }
            }
        }
    }

    [Fact]
    public void SinglePointRangesAgreeWithValueAt()
    {
        // ValueAt is defined here as a one-element range, so the two must be the same
        // number by construction -- and this checks the definition survives updates,
        // which is where the recombination on the way back up gets exercised.
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, 40).Select(_ => random.Next(-500, 500))];
        var sums = new SegmentTree(model);

        for (int i = 0; i < 40; i++)
        {
            sums.Update(i, i * 3);
            model[i] = i * 3;

            for (int j = 0; j < 40; j++)
            {
                Assert.Equal(model[j], sums.ValueAt(j));
                Assert.Equal((long)model[j], sums.RangeSum(j, j + 1));
            }
        }
    }

    [Fact]
    public void QueriesOnALargeTreeAreNotSecretlyLinear()
    {
        // Not a timing assertion -- the suite has none -- but the case where the
        // difference shows. Twenty thousand queries over a hundred thousand elements is
        // about 350,000 node visits if the total-overlap shortcut is there, and two
        // billion if it is not: a query that recurses all the way to the leaves and adds
        // them up is completely correct and is an array scan wearing a tree costume.
        //
        // If this test is the slowest thing in the suite by an order of magnitude, look
        // at SumOf's second case.
        const int n = 100_000;
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, n).Select(_ => random.Next(0, 100))];
        var sums = new SegmentTree(model);

        long total = model.Sum(v => (long)v);
        Assert.Equal(total, sums.RangeSum(0, n));

        for (int step = 0; step < 20_000; step++)
        {
            int left = random.Next(n);
            int right = random.Next(left, n + 1);

            // Checked against the two prefixes rather than a loop, so the case itself
            // stays O(1) per step and the only thing that can be slow is the structure.
            Assert.Equal(sums.RangeSum(0, right) - sums.RangeSum(0, left), sums.RangeSum(left, right));
        }
    }

    [Fact]
    public void UpdatesOnALargeTreeKeepTheTotalHonest()
    {
        // An update touches one root-to-leaf path, so the total has to move by exactly
        // the delta and by nothing else. An UpdateAt that descends into both halves --
        // the easiest mistake, since BuildFrom does exactly that -- writes a leaf that
        // does not belong to the index and this drifts immediately.
        const int n = 50_000;
        var random = new Random(20260828);
        int[] model = new int[n];
        var sums = new SegmentTree(model);

        long total = 0;

        for (int step = 0; step < 20_000; step++)
        {
            int index = random.Next(n);
            int value = random.Next(-1000, 1000);

            total += value - model[index];
            model[index] = value;
            sums.Update(index, value);

            Assert.Equal(total, sums.RangeSum(0, n));
        }

        Assert.Equal(model.Sum(v => (long)v), sums.RangeSum(0, n));
    }

    [Fact]
    public void EveryRangeOfAPowerOfTwoLength()
    {
        // A length of exactly 16 splits perfectly at every level, so every internal node
        // covers a clean power-of-two range and the total-overlap shortcut fires
        // constantly. Checked exhaustively because this is the shape where an
        // implementation is most likely to look right for the wrong reason.
        int[] model = [.. Enumerable.Range(1, 16)];
        AssertMatches(new SegmentTree(model), model);
    }

    [Fact]
    public void EveryRangeOfALengthThatSplitsUnevenly()
    {
        // 13 splits into 6 and 7, then 3/3 and 3/4, and so on -- so the bottom row is
        // ragged and node ranges are not powers of two. Everything that assumed a perfect
        // tree stops working here, which is why the 4n allocation exists.
        int[] model = [.. Enumerable.Range(1, 13)];
        AssertMatches(new SegmentTree(model), model);
    }
}
