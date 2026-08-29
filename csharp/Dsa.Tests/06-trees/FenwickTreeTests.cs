using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// Runs the whole shared contract against FenwickTree, plus the cases about the two
/// things that are specific to it: that everything is built out of prefix sums, and that
/// the whole structure is an off-by-one waiting to happen.
///
/// <para>
/// A Fenwick tree's correctness is not visible from its code the way a segment tree's
/// is, so its tests carry more of the weight. Almost every bug in this file is an index
/// that is one out -- a walk that starts at index rather than index + 1, a bound written
/// &lt;= where it should be &lt;, a prefix that includes one element too many -- and each
/// of those breaks only some lengths and some positions. Hence the emphasis below on
/// boundaries: powers of two, one either side of them, and the very first and very last
/// element of every array.
/// </para>
/// </summary>
public class FenwickTreeTests : RangeSumContractTests<FenwickTree>
{
    protected override FenwickTree Build(int[] values) => new(values);

    [Fact]
    public void PrefixSumsAtEveryLength()
    {
        // RangeSum(0, k) for every k from 0 to n is the operation the structure natively
        // performs, and everything else is two of these subtracted. Checking all of them
        // against a running total is the most direct test there is of the downward walk.
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, 64).Select(_ => random.Next(-100, 100))];
        var sums = new FenwickTree(model);

        long running = 0;
        Assert.Equal(0L, sums.RangeSum(0, 0));

        for (int k = 1; k <= model.Length; k++)
        {
            running += model[k - 1];
            Assert.Equal(running, sums.RangeSum(0, k));
        }
    }

    [Fact]
    public void PowersOfTwoAndTheLengthsEitherSideOfThem()
    {
        // Where the bit trick's boundaries are. A slot's range length is its lowest set
        // bit, so the largest slot in a tree of length n is the largest power of two at
        // most n -- and a walk whose bound is one out drops the update to the last
        // element for exactly the lengths where that slot is the last one.
        //
        // Every length here is a power of two or one either side, and each is checked
        // exhaustively: every element updated, every range compared.
        foreach (int n in new[] { 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65 })
        {
            int[] model = [.. Enumerable.Range(1, n)];
            var sums = new FenwickTree(model);
            AssertMatches(sums, model);

            // And again after touching the first and last elements specifically, which
            // are the two an off-by-one reaches.
            model[0] = 1000;
            sums.Update(0, 1000);
            model[n - 1] = -1000;
            sums.Update(n - 1, -1000);
            AssertMatches(sums, model);
        }
    }

    [Fact]
    public void UpdatingTheLastElementReachesTheTotal()
    {
        // The single most common Fenwick bug, isolated. The upward walk's bound decides
        // whether the final slot is written, and for many lengths the last element lives
        // only in slots the walk visits last -- so an update to it silently does nothing
        // to the total while ValueAt keeps reporting the new value.
        foreach (int n in new[] { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 16, 17 })
        {
            int[] model = new int[n];
            var sums = new FenwickTree(model);

            sums.Update(n - 1, 42);

            Assert.Equal(42, sums.ValueAt(n - 1));
            Assert.Equal(42L, sums.RangeSum(0, n));
            Assert.Equal(42L, sums.RangeSum(n - 1, n));
            Assert.Equal(0L, sums.RangeSum(0, n - 1));
        }
    }

    [Fact]
    public void UpdatingTheFirstElementReachesTheTotal()
    {
        // The mirror. Index 0 becomes internal index 1, whose lowest set bit is 1, so its
        // walk visits 1, 2, 4, 8, ... -- every power of two. A walk that forgot the +1
        // would start at internal index 0, where `i & (-i)` is 0 and the loop never
        // advances.
        foreach (int n in new[] { 1, 2, 3, 5, 8, 13, 16, 17 })
        {
            int[] model = new int[n];
            var sums = new FenwickTree(model);

            sums.Update(0, 7);

            Assert.Equal(7, sums.ValueAt(0));
            Assert.Equal(7L, sums.RangeSum(0, 1));
            Assert.Equal(7L, sums.RangeSum(0, n));
            Assert.Equal(0L, sums.RangeSum(1, n));
        }
    }

    [Fact]
    public void BuildingAgreesWithInsertingOneAtATime()
    {
        // The O(n) build and n separate O(log n) updates are two different algorithms
        // that must produce the same structure. Building from zeros and then updating
        // every position is the slow route; the constructor is the fast one. They may
        // not disagree about a single answer.
        var random = new Random(20260828);

        foreach (int n in new[] { 1, 2, 5, 8, 13, 16, 33, 100 })
        {
            int[] model = [.. Enumerable.Range(0, n).Select(_ => random.Next(-500, 500))];

            var built = new FenwickTree(model);

            var updated = new FenwickTree(new int[n]);
            for (int i = 0; i < n; i++)
            {
                updated.Update(i, model[i]);
            }

            for (int left = 0; left <= n; left++)
            {
                for (int right = left; right <= n; right++)
                {
                    Assert.Equal(built.RangeSum(left, right), updated.RangeSum(left, right));
                }
            }
        }
    }

    [Fact]
    public void ValueAtStaysCorrectThroughManyUpdates()
    {
        // FenwickTree keeps a second copy of the raw values so that Update can compute a
        // delta and ValueAt can answer in O(1). Two representations of the same data that
        // must agree -- the situation every other file in this repo warns about -- so it
        // is worth a case of its own that hammers exactly that agreement.
        var random = new Random(20260828);
        int[] model = new int[100];
        var sums = new FenwickTree(model);

        for (int step = 0; step < 2000; step++)
        {
            int index = random.Next(100);
            int value = random.Next(-1000, 1000);

            model[index] = value;
            sums.Update(index, value);

            Assert.Equal(model[index], sums.ValueAt(index));
        }

        long running = 0;
        for (int i = 0; i < model.Length; i++)
        {
            running += model[i];
            Assert.Equal(model[i], sums.ValueAt(i));
            Assert.Equal(running, sums.RangeSum(0, i + 1));
        }
    }

    [Fact]
    public void QueriesOnALargeTreeAreNotSecretlyLinear()
    {
        // Same shape as the segment tree's version. Both walks are driven by the number
        // of set bits in an index, so both are at most log2(n) steps -- and a
        // PrefixSum written as a loop from 1 to count, which is a perfectly correct way
        // to get the right answer, is O(n) and takes this case from instant to minutes.
        const int n = 100_000;
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, n).Select(_ => random.Next(0, 100))];
        var sums = new FenwickTree(model);

        Assert.Equal(model.Sum(v => (long)v), sums.RangeSum(0, n));

        for (int step = 0; step < 20_000; step++)
        {
            int left = random.Next(n);
            int right = random.Next(left, n + 1);
            Assert.Equal(sums.RangeSum(0, right) - sums.RangeSum(0, left), sums.RangeSum(left, right));
        }
    }

    [Fact]
    public void InterleavedUpdatesAndQueriesOnALargeTree()
    {
        const int n = 50_000;
        var random = new Random(20260828);
        int[] model = new int[n];
        var sums = new FenwickTree(model);
        long total = 0;

        for (int step = 0; step < 20_000; step++)
        {
            int index = random.Next(n);
            int value = random.Next(-1000, 1000);

            total += value - model[index];
            model[index] = value;
            sums.Update(index, value);

            Assert.Equal(total, sums.RangeSum(0, n));
            Assert.Equal(model[index], sums.ValueAt(index));
        }
    }
}
