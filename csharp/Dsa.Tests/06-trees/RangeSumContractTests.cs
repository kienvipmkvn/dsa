using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// Every behaviour both range-sum structures must share, written once. SegmentTreeTests
/// and FenwickTreeTests each close the type parameter, and xunit discovers the inherited
/// [Fact]s separately for each -- so one edit here retests both.
///
/// <para>
/// The hook here is Build rather than an AssertMatches override, because these two are
/// built from an array rather than assembled by insertion and there is no `new()` to
/// constrain on. What AssertMatches does instead is exhaustive: for anything up to about
/// fifty elements it checks <b>every</b> range -- all n(n+1)/2 of them -- against a
/// straightforward loop over a model array. There is no cleverness available to a
/// structure that has to agree with a for-loop on 1275 different questions.
/// </para>
///
/// <para>
/// That is worth doing here and would be silly elsewhere. Both implementations are pure
/// index arithmetic with no observable state beyond their answers, and an off-by-one in
/// a bound or a bit trick very often affects only ranges of a particular shape --
/// exactly one element, ending at the last index, spanning a power-of-two boundary. A
/// suite of hand-picked ranges misses those; enumerating all of them cannot.
/// </para>
/// </summary>
public abstract class RangeSumContractTests<TSum> where TSum : IRangeSum
{
    /// <summary>
    /// Builds the structure over <paramref name="values"/>. The type parameter cannot be
    /// constrained to a constructor taking an array, so each subclass supplies this.
    /// </summary>
    protected abstract TSum Build(int[] values);

    /// <summary>
    /// Asserts the structure agrees with <paramref name="model"/> about every element and
    /// every range there is.
    /// </summary>
    protected void AssertMatches(TSum sums, int[] model)
    {
        Assert.Equal(model.Length, sums.Length);

        for (int i = 0; i < model.Length; i++)
        {
            Assert.Equal(model[i], sums.ValueAt(i));
        }

        // Every range, including the empty ones at both ends. The model sums in a long
        // for the same reason the structure does.
        for (int left = 0; left <= model.Length; left++)
        {
            long running = 0;
            Assert.Equal(0L, sums.RangeSum(left, left));

            for (int right = left + 1; right <= model.Length; right++)
            {
                running += model[right - 1];
                Assert.Equal(running, sums.RangeSum(left, right));
            }
        }
    }

    // ------------------------------------------------------------------
    // Construction
    // ------------------------------------------------------------------

    [Fact]
    public void ASingleElement()
    {
        // The smallest legal input, and where both implementations' index arithmetic is
        // most likely to fall off an end. One element means one range of length 1 and two
        // empty ranges.
        TSum sums = Build([7]);

        Assert.Equal(1, sums.Length);
        Assert.Equal(7, sums.ValueAt(0));
        Assert.Equal(7L, sums.RangeSum(0, 1));
        Assert.Equal(0L, sums.RangeSum(0, 0));
        Assert.Equal(0L, sums.RangeSum(1, 1));
    }

    [Fact]
    public void BuildingAgreesWithTheInput()
    {
        AssertMatches(Build([5, 3, 7, 1]), [5, 3, 7, 1]);
        AssertMatches(Build([1, 2, 3, 4, 5, 6, 7, 8]), [1, 2, 3, 4, 5, 6, 7, 8]);
    }

    [Fact]
    public void LengthsThatAreNotPowersOfTwo()
    {
        // Both structures are happiest when the length is a power of two and neither may
        // require it. The segment tree pads its bottom row; the Fenwick tree's slot
        // ranges stop short. Odd and prime lengths are where an implementation that
        // assumed a full tree stops working.
        foreach (int n in new[] { 1, 2, 3, 5, 6, 7, 9, 11, 13, 15, 17, 31, 33 })
        {
            int[] model = [.. Enumerable.Range(1, n)];
            AssertMatches(Build(model), model);
        }
    }

    [Fact]
    public void AnArrayOfZeros()
    {
        // Nothing may be using 0 to mean "no value here" -- which is a real temptation
        // when the internal array starts out zeroed.
        int[] model = new int[10];
        TSum sums = Build(model);

        AssertMatches(sums, model);
        Assert.Equal(0L, sums.RangeSum(0, 10));

        sums.Update(4, 1);
        model[4] = 1;
        AssertMatches(sums, model);
    }

    [Fact]
    public void NegativeValues()
    {
        // Sums are not magnitudes and ranges may total to a negative number or to zero.
        // An implementation that used a sum of 0 as a sentinel for an empty slot fails
        // on the third element here.
        int[] model = [-5, 3, 2, -10, 0, 7];
        AssertMatches(Build(model), model);

        TSum sums = Build(model);
        Assert.Equal(0L, sums.RangeSum(1, 3) - 5);
        Assert.Equal(-3L, sums.RangeSum(0, 6));
    }

    [Fact]
    public void BuildingFromNullOrEmptyIsRejected()
    {
        // A structure over no elements has no meaningful root and no valid index, and
        // both implementations size their internal arrays from the length -- so this is
        // rejected at construction rather than being allowed to fail later.
        Assert.Throws<ArgumentNullException>(() => Build(null!));
        Assert.Throws<ArgumentException>(() => Build([]));
    }

    [Fact]
    public void TheStructureDoesNotAliasItsInput()
    {
        // Keeping the caller's array would let them change the elements without the
        // sums being told, so every query afterwards is a stale answer that looks fine.
        int[] values = [1, 2, 3, 4];
        TSum sums = Build(values);

        values[0] = 999;

        Assert.Equal(1, sums.ValueAt(0));
        Assert.Equal(10L, sums.RangeSum(0, 4));
    }

    // ------------------------------------------------------------------
    // Update
    // ------------------------------------------------------------------

    [Fact]
    public void UpdatingChangesOneElementAndEveryRangeContainingIt()
    {
        TSum sums = Build([5, 3, 7, 1]);

        sums.Update(1, 10);
        AssertMatches(sums, [5, 10, 7, 1]);

        sums.Update(0, -2);
        AssertMatches(sums, [-2, 10, 7, 1]);

        sums.Update(3, 0);
        AssertMatches(sums, [-2, 10, 7, 0]);
    }

    [Fact]
    public void UpdateSetsRatherThanAdds()
    {
        // The distinction that matters for the Fenwick tree, whose native operation is
        // add: it has to compute the delta from what was there before, and a version
        // that just adds the new value passes the first update and fails the second.
        TSum sums = Build([1, 1, 1, 1]);

        sums.Update(2, 5);
        Assert.Equal(5, sums.ValueAt(2));
        Assert.Equal(8L, sums.RangeSum(0, 4));

        sums.Update(2, 5);
        Assert.Equal(5, sums.ValueAt(2));
        Assert.Equal(8L, sums.RangeSum(0, 4));

        sums.Update(2, 1);
        Assert.Equal(4L, sums.RangeSum(0, 4));
    }

    [Fact]
    public void UpdatingToTheSameValueChangesNothing()
    {
        // A delta of zero. Worth letting through rather than special-casing, and worth
        // checking that letting it through is harmless.
        int[] model = [4, 8, 15, 16, 23, 42];
        TSum sums = Build(model);

        for (int i = 0; i < model.Length; i++)
        {
            sums.Update(i, model[i]);
        }

        AssertMatches(sums, model);
    }

    [Fact]
    public void UpdatingEveryPositionInTurn()
    {
        // Each index is updated and the whole structure re-verified, so an off-by-one
        // that only affects the first or last position -- which is the usual shape of a
        // Fenwick bug -- is caught at that index rather than statistically.
        int[] model = [1, 2, 3, 4, 5, 6, 7, 8, 9];
        TSum sums = Build(model);

        for (int i = 0; i < model.Length; i++)
        {
            model[i] = 100 + i;
            sums.Update(i, 100 + i);
            AssertMatches(sums, model);
        }
    }

    [Fact]
    public void UpdatingThenSummingAgreesWithValueAt()
    {
        // ValueAt and RangeSum are two views of the same data, and in the Fenwick tree
        // they come from two different arrays that must agree. An Update that writes the
        // stored value but computes the delta afterwards -- so the delta is zero --
        // leaves ValueAt right and every sum wrong, and only comparing them catches it.
        var random = new Random(20260828);
        int[] model = new int[30];
        TSum sums = Build(model);

        for (int step = 0; step < 300; step++)
        {
            int index = random.Next(30);
            int value = random.Next(-50, 50);

            model[index] = value;
            sums.Update(index, value);

            Assert.Equal(model[index], sums.ValueAt(index));

            long total = 0;
            for (int i = 0; i < model.Length; i++)
            {
                total += model[i];
                Assert.Equal(model[i], sums.ValueAt(i));
                Assert.Equal(total, sums.RangeSum(0, i + 1));
            }
        }
    }

    // ------------------------------------------------------------------
    // Index and range validation
    // ------------------------------------------------------------------

    [Fact]
    public void IndexesOutsideTheArrayAreRejected()
    {
        TSum sums = Build([1, 2, 3]);

        Assert.Throws<ArgumentOutOfRangeException>(() => sums.ValueAt(-1));
        Assert.Throws<ArgumentOutOfRangeException>(() => sums.ValueAt(3));
        Assert.Throws<ArgumentOutOfRangeException>(() => sums.Update(-1, 0));
        Assert.Throws<ArgumentOutOfRangeException>(() => sums.Update(3, 0));
    }

    [Fact]
    public void RangesOutsideTheArrayAreRejected()
    {
        TSum sums = Build([1, 2, 3]);

        Assert.Throws<ArgumentOutOfRangeException>(() => sums.RangeSum(-1, 2));
        Assert.Throws<ArgumentOutOfRangeException>(() => sums.RangeSum(0, 4));
        Assert.Throws<ArgumentOutOfRangeException>(() => sums.RangeSum(2, 1));
    }

    [Fact]
    public void TheFullRangeAndTheEmptyRangesAreLegal()
    {
        // rightExclusive == Length is in range and is the whole array; left ==
        // rightExclusive is empty and is 0 rather than an error. Both are consequences of
        // the half-open convention, and both are the boundary a validation written with
        // the wrong comparison gets wrong.
        TSum sums = Build([1, 2, 3]);

        Assert.Equal(6L, sums.RangeSum(0, 3));
        Assert.Equal(0L, sums.RangeSum(0, 0));
        Assert.Equal(0L, sums.RangeSum(3, 3));
        Assert.Equal(3L, sums.RangeSum(2, 3));
    }

    // ------------------------------------------------------------------
    // Overflow and volume
    // ------------------------------------------------------------------

    [Fact]
    public void RangeSumOfLargeValuesDoesNotOverflow()
    {
        // Ten thousand elements of a million each sum to 10^10, which does not fit in an
        // int. An implementation whose internal array or accumulator is int returns a
        // plausible negative number here rather than crashing, which is the worst kind of
        // wrong answer.
        const int n = 10_000;
        const int each = 1_000_000;

        int[] model = [.. Enumerable.Repeat(each, n)];
        TSum sums = Build(model);

        Assert.Equal(10_000_000_000L, sums.RangeSum(0, n));
        Assert.Equal(5_000_000_000L, sums.RangeSum(0, n / 2));

        sums.Update(0, int.MaxValue);
        Assert.Equal(10_000_000_000L - each + int.MaxValue, sums.RangeSum(0, n));
    }

    [Fact]
    public void ExtremeValuesAtBothEnds()
    {
        TSum sums = Build([int.MaxValue, int.MinValue, int.MaxValue]);

        Assert.Equal((long)int.MaxValue, sums.RangeSum(0, 1));
        Assert.Equal(-1L, sums.RangeSum(0, 2));
        Assert.Equal((long)int.MaxValue - 1, sums.RangeSum(0, 3));
        Assert.Equal((long)int.MinValue + int.MaxValue, sums.RangeSum(1, 3));
    }

    [Fact]
    public void ExhaustiveOverAWholeSmallArray()
    {
        // Fifty elements is 1275 distinct ranges, all of them checked against a loop,
        // after a round of updates so the structure is not just reporting what it was
        // built with. This is the case that catches a bound that is only wrong for ranges
        // crossing a particular internal boundary.
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, 50).Select(_ => random.Next(-100, 100))];

        TSum sums = Build(model);
        AssertMatches(sums, model);

        for (int i = 0; i < 50; i += 3)
        {
            model[i] = random.Next(-1000, 1000);
            sums.Update(i, model[i]);
        }

        AssertMatches(sums, model);
    }

    [Fact]
    public void MixedTrafficAtVolume()
    {
        // Five thousand pseudo-random operations against a plain array model. The model
        // answers range sums with a loop, which is the O(n) work this whole half of the
        // chapter exists to avoid -- and that is fine, because a model only has to be
        // obviously correct.
        //
        // Ten thousand elements makes the difference visible in the other direction too:
        // if the structure's own RangeSum is secretly linear, this case is where the
        // suite starts taking noticeable time.
        const int n = 10_000;
        var random = new Random(20260828);
        int[] model = [.. Enumerable.Range(0, n).Select(_ => random.Next(-1000, 1000))];
        TSum sums = Build(model);

        for (int step = 0; step < 5000; step++)
        {
            if (random.Next(2) == 0)
            {
                int index = random.Next(n);
                int value = random.Next(-1000, 1000);
                model[index] = value;
                sums.Update(index, value);
            }
            else
            {
                int left = random.Next(n + 1);
                int right = random.Next(left, n + 1);

                long expected = 0;
                for (int i = left; i < right; i++)
                {
                    expected += model[i];
                }

                Assert.Equal(expected, sums.RangeSum(left, right));
            }
        }
    }
}
