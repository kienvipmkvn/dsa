using Dsa.Stacks;

namespace Dsa.Tests.Stacks;

/// <summary>
/// Runs the whole shared contract against ArrayStack -- every [Fact] in
/// StackContractTests is inherited and discovered here -- plus the cases that only
/// mean anything when the elements live in a buffer.
/// </summary>
public class ArrayStackTests : StackContractTests<ArrayStack>
{
    [Fact]
    public void CapacityDoublesOnDemand()
    {
        // The same sequence DynamicArray asserts: 0 -> 1 -> 2 -> 4 -> 8. Pinning it
        // down is what makes "amortised O(1)" a claim about this code rather than a
        // claim about array stacks in general -- growing by one instead would pass
        // every other test in the suite and be O(n) per push.
        var stack = new ArrayStack();
        Assert.Equal(0, stack.Capacity);

        stack.Push(1);
        Assert.Equal(1, stack.Capacity);

        stack.Push(2);
        Assert.Equal(2, stack.Capacity);

        stack.Push(3);
        Assert.Equal(4, stack.Capacity);

        stack.Push(4);
        Assert.Equal(4, stack.Capacity);

        stack.Push(5);
        Assert.Equal(8, stack.Capacity);

        AssertMatches(stack, 1, 2, 3, 4, 5);
    }

    [Fact]
    public void GrowingKeepsEverythingInOrder()
    {
        // A grow copies the live elements into a new buffer, and copying them in the
        // wrong order -- or copying Capacity of them instead of Count -- is a bug that
        // only appears at the boundary. This crosses several.
        var stack = new ArrayStack();
        for (int i = 0; i < 100; i++)
        {
            stack.Push(i);
            Assert.Equal(i, stack.Peek());
            Assert.Equal(i + 1, stack.Count);
        }

        for (int i = 99; i >= 0; i--)
        {
            Assert.Equal(i, stack.Pop());
        }

        AssertMatches(stack);
    }

    [Fact]
    public void CapacitySurvivesPopAndClear()
    {
        // Deliberate: the buffer never shrinks. Releasing it on Pop would make a
        // push/pop pair at the capacity boundary allocate and copy every single time,
        // and Clear is usually followed by refilling.
        var stack = new ArrayStack();
        for (int i = 0; i < 10; i++)
        {
            stack.Push(i);
        }

        int grown = stack.Capacity;
        Assert.Equal(16, grown);

        stack.Pop();
        stack.Pop();
        Assert.Equal(grown, stack.Capacity);

        stack.Clear();
        Assert.Equal(grown, stack.Capacity);
        AssertMatches(stack);

        // And refilling into the retained buffer must not grow again.
        for (int i = 0; i < 10; i++)
        {
            stack.Push(i);
        }

        Assert.Equal(grown, stack.Capacity);
    }

    [Fact]
    public void ReusingSlotsAfterPoppingOverwritesCleanly()
    {
        // Pop leaves the old value sitting in the buffer above the new top. Nothing
        // public should be able to see it: not Count, not ToArray, not Contains, and
        // the next Push must land in that slot rather than past it.
        var stack = new ArrayStack();
        stack.Push(1);
        stack.Push(2);
        stack.Push(3);

        Assert.Equal(3, stack.Pop());
        Assert.Equal(4, stack.Capacity); // still room for the old 3
        Assert.False(stack.Contains(3));

        stack.Push(99);
        AssertMatches(stack, 1, 2, 99);
        Assert.Equal(4, stack.Capacity); // reused the slot, no grow
    }

    [Fact]
    public void DeepStackDoesNotDegrade()
    {
        // 100k pushes means seventeen grows in total, not 100k of them. Not a timing
        // test, but a growth policy of "capacity + 1" would take visibly long here.
        var stack = new ArrayStack();
        for (int i = 0; i < 100_000; i++)
        {
            stack.Push(i);
        }

        Assert.Equal(100_000, stack.Count);
        Assert.Equal(131_072, stack.Capacity);
        Assert.Equal(99_999, stack.Peek());

        for (int i = 99_999; i >= 0; i--)
        {
            Assert.Equal(i, stack.Pop());
        }

        Assert.True(stack.IsEmpty);
    }
}
