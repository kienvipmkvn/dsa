using Dsa.Sorting;

namespace Dsa.Tests.Sorting;

public class MergeSortTests
{
    [Theory]
    [InlineData(new int[0], new int[0])]
    [InlineData(new[] { 1 }, new[] { 1 })]
    [InlineData(new[] { 2, 1 }, new[] { 1, 2 })]
    [InlineData(new[] { 5, 4, 3, 2, 1 }, new[] { 1, 2, 3, 4, 5 })]
    [InlineData(new[] { 1, 2, 3 }, new[] { 1, 2, 3 })]
    [InlineData(new[] { 3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5 }, new[] { 1, 1, 2, 3, 3, 4, 5, 5, 5, 6, 9 })]
    [InlineData(new[] { -3, 0, -7, 2 }, new[] { -7, -3, 0, 2 })]
    [InlineData(new[] { 4, 4, 4, 4 }, new[] { 4, 4, 4, 4 })]
    public void SortsCorrectly(int[] input, int[] expected)
    {
        Assert.Equal(expected, MergeSort.Sort(input));
    }

    [Fact]
    public void DoesNotMutateTheInput()
    {
        int[] input = [3, 1, 2];
        MergeSort.Sort(input);
        Assert.Equal([3, 1, 2], input);
    }

    [Fact]
    public void MatchesBuiltInSortOnRandomInput()
    {
        Random random = new Random(20260817);

        for (int trial = 0; trial < 200; trial++)
        {
            int[] input = new int[random.Next(0, 60)];
            for (int i = 0; i < input.Length; i++)
            {
                input[i] = random.Next(-100, 100);
            }

            int[] expected = (int[])input.Clone();
            Array.Sort(expected);

            Assert.Equal(expected, MergeSort.Sort(input));
        }
    }
}
