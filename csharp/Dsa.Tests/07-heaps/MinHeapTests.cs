using Dsa.Heaps;

namespace Dsa.Tests.Heaps;

/// <summary>
/// Runs the whole shared contract against MinHeap -- every [Fact] in
/// HeapContractTests is inherited and discovered here -- plus the cases that only
/// mean anything when the smallest element is the one at the root.
/// </summary>
public class MinHeapTests : HeapContractTests<MinHeap>
{
    /// <summary>Ascending: the smallest value comes out first.</summary>
    protected override int Compare(int a, int b) => a.CompareTo(b);

    [Fact]
    public void TheRootIsTheSmallest()
    {
        var heap = new MinHeap();
        heap.Push(50);
        Assert.Equal(50, heap.Peek());

        heap.Push(80);
        Assert.Equal(50, heap.Peek());

        heap.Push(20);
        Assert.Equal(20, heap.Peek());

        heap.Push(90);
        Assert.Equal(20, heap.Peek());

        heap.Push(10);
        Assert.Equal(10, heap.Peek());
    }

    [Fact]
    public void PoppingReturnsAscendingValues()
    {
        var heap = HeapOf(5, 1, 4, 2, 3);

        Assert.Equal(1, heap.Pop());
        Assert.Equal(2, heap.Pop());
        Assert.Equal(3, heap.Pop());
        Assert.Equal(4, heap.Pop());
        Assert.Equal(5, heap.Pop());
        AssertMatches(heap);
    }

    [Fact]
    public void ALargeValuePushedLastStaysOutOfTheWay()
    {
        // SiftUp must stop immediately here: the parent already precedes the new
        // element, so nothing moves and Peek is unchanged. A SiftUp that swaps
        // unconditionally, or whose comparison is the wrong way round, drags the
        // largest value in the heap to the root and fails on the very next line.
        var heap = HeapOf(1, 2, 3);
        heap.Push(1000);

        Assert.Equal(1, heap.Peek());
        Assert.Equal(1, heap.ToArray()[0]);
        AssertMatches(heap, 1, 2, 3, 1000);
    }

    [Fact]
    public void NegativeValuesOrderNormally()
    {
        // Nothing in the implementation should be treating a value as a magnitude or
        // using a sentinel like 0 or int.MaxValue to mean "empty". If any of that has
        // crept in, negatives are where it shows.
        var heap = HeapOf(3, -7, 0, -1, int.MinValue, int.MaxValue);

        Assert.Equal(int.MinValue, heap.Pop());
        Assert.Equal(-7, heap.Pop());
        Assert.Equal(-1, heap.Pop());
        Assert.Equal(0, heap.Pop());
        Assert.Equal(3, heap.Pop());
        Assert.Equal(int.MaxValue, heap.Pop());
        AssertMatches(heap);
    }

    [Fact]
    public void ExtremeValuesDoNotOverflowTheComparison()
    {
        // A Precedes written as `above - below <= 0` looks equivalent and is not:
        // int.MinValue - 1 overflows and comes back positive, so the smallest int in
        // the heap is declared the largest. This heap holds exactly the pair that
        // triggers it.
        var heap = HeapOf(int.MaxValue, int.MinValue);

        Assert.Equal(int.MinValue, heap.Peek());
        Assert.Equal(int.MinValue, heap.Pop());
        Assert.Equal(int.MaxValue, heap.Pop());
    }
}
