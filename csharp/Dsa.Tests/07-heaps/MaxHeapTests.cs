using Dsa.Heaps;

namespace Dsa.Tests.Heaps;

/// <summary>
/// Runs the whole shared contract against MaxHeap. Every [Fact] in HeapContractTests
/// is inherited and discovered again here, and each one is now checking the opposite
/// invariant -- because Compare below is the only thing the shared suite knows about
/// the ordering, and it has been reversed.
///
/// <para>
/// That is the argument for the shared-suite architecture in its purest form. There
/// are around thirty cases in the contract, MaxHeap gets all of them for four lines,
/// and the structural walk that verifies the heap property is now verifying that
/// every parent is greater than or equal to its children without a word of that
/// suite having changed.
/// </para>
/// </summary>
public class MaxHeapTests : HeapContractTests<MaxHeap>
{
    /// <summary>Descending: the largest value comes out first.</summary>
    protected override int Compare(int a, int b) => b.CompareTo(a);

    [Fact]
    public void TheRootIsTheLargest()
    {
        var heap = new MaxHeap();
        heap.Push(50);
        Assert.Equal(50, heap.Peek());

        heap.Push(20);
        Assert.Equal(50, heap.Peek());

        heap.Push(80);
        Assert.Equal(80, heap.Peek());

        heap.Push(10);
        Assert.Equal(80, heap.Peek());

        heap.Push(90);
        Assert.Equal(90, heap.Peek());
    }

    [Fact]
    public void PoppingReturnsDescendingValues()
    {
        var heap = HeapOf(5, 1, 4, 2, 3);

        Assert.Equal(5, heap.Pop());
        Assert.Equal(4, heap.Pop());
        Assert.Equal(3, heap.Pop());
        Assert.Equal(2, heap.Pop());
        Assert.Equal(1, heap.Pop());
        AssertMatches(heap);
    }

    [Fact]
    public void ASmallValuePushedLastStaysOutOfTheWay()
    {
        var heap = HeapOf(3, 2, 1);
        heap.Push(-1000);

        Assert.Equal(3, heap.Peek());
        Assert.Equal(3, heap.ToArray()[0]);
        AssertMatches(heap, 3, 2, 1, -1000);
    }

    [Fact]
    public void AMinHeapAndAMaxHeapDrainInOppositeOrders()
    {
        // The one case that has to touch both classes at once, so it lives here. Two
        // heaps, the same input, and the two drains must be exact reverses of each
        // other. A MaxHeap that quietly inherited MinHeap's comparison -- the easiest
        // possible mistake in a chapter where the subclasses differ by one character
        // -- passes its own suite and fails this.
        int[] values = [5, 3, 9, 1, 7, 2, 8];

        var min = new MinHeap();
        var max = new MaxHeap();
        foreach (int value in values)
        {
            min.Push(value);
            max.Push(value);
        }

        var ascending = new int[values.Length];
        var descending = new int[values.Length];
        for (int i = 0; i < values.Length; i++)
        {
            ascending[i] = min.Pop();
            descending[i] = max.Pop();
        }

        Array.Reverse(descending);
        Assert.Equal(ascending, descending);
        Assert.Equal([1, 2, 3, 5, 7, 8, 9], ascending);
    }

    [Fact]
    public void ExtremeValuesDoNotOverflowTheComparison()
    {
        // The mirror of the MinHeap case: `below - above <= 0` overflows on exactly
        // this pair and reports the largest int as the smallest.
        var heap = HeapOf(int.MinValue, int.MaxValue);

        Assert.Equal(int.MaxValue, heap.Peek());
        Assert.Equal(int.MaxValue, heap.Pop());
        Assert.Equal(int.MinValue, heap.Pop());
    }
}
