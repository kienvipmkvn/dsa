using Dsa.Stacks;

namespace Dsa.Tests.Stacks;

/// <summary>
/// Runs the whole shared contract against LinkedStack, plus the cases that only mean
/// anything when each element is its own node.
/// </summary>
public class LinkedStackTests : StackContractTests<LinkedStack>
{
    [Fact]
    public void ThereIsNoCapacityToRunOut()
    {
        // The point of the linked version: no buffer, so no grow, so no push that
        // costs more than any other. 100k elements go in without a single copy of
        // anything already stored.
        var stack = new LinkedStack();
        for (int i = 0; i < 100_000; i++)
        {
            stack.Push(i);
        }

        Assert.Equal(100_000, stack.Count);
        Assert.Equal(99_999, stack.Peek());

        for (int i = 99_999; i >= 0; i--)
        {
            Assert.Equal(i, stack.Pop());
        }

        AssertMatches(stack);
    }

    [Fact]
    public void ToArrayOnALongStackIsStillBottomFirst()
    {
        // The walk runs top to bottom while the result is defined bottom first, so
        // ToArray fills its array backwards. An off-by-one there shows up as an array
        // that is right at one end and shifted at the other -- which a three-element
        // test can miss and this one cannot.
        var stack = new LinkedStack();
        for (int i = 0; i < 1000; i++)
        {
            stack.Push(i);
        }

        int[] contents = stack.ToArray();
        Assert.Equal(1000, contents.Length);
        Assert.Equal(0, contents[0]);
        Assert.Equal(999, contents[^1]);

        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(i, contents[i]);
        }
    }

    [Fact]
    public void ClearingALongStackIsFine()
    {
        // In C# this is two assignments and the GC takes the chain. Worth keeping the
        // C++ file open next to this one: there, clear() walks the chain deleting each
        // node, and a recursive destructor on a chain this long would blow the call
        // stack. Same structure, completely different obligation.
        var stack = new LinkedStack();
        for (int i = 0; i < 100_000; i++)
        {
            stack.Push(i);
        }

        stack.Clear();
        AssertMatches(stack);

        stack.Push(1);
        AssertMatches(stack, 1);
    }

    [Fact]
    public void PoppedNodesDoNotDragTheStackAlong()
    {
        // Nothing here can inspect a popped node -- StackNode.Next is public but the
        // stack never hands a node out. What is observable is that the stack left
        // behind is intact, and that the value that came off is no longer findable.
        var stack = new LinkedStack();
        stack.Push(1);
        stack.Push(2);
        stack.Push(3);

        Assert.Equal(3, stack.Pop());
        AssertMatches(stack, 1, 2);
        Assert.False(stack.Contains(3));
        Assert.True(stack.Contains(1));
    }

    [Fact]
    public void PushPopChurnAtDepthOneIsStable()
    {
        // Repeatedly emptying and refilling the same single slot. On the array stack
        // this reuses one buffer slot forever; here it allocates and drops a node each
        // time. Either way the observable state has to be identical after every pair.
        var stack = new LinkedStack();

        for (int i = 0; i < 1000; i++)
        {
            stack.Push(i);
            Assert.Equal(1, stack.Count);
            Assert.Equal(i, stack.Peek());
            Assert.Equal(i, stack.Pop());
            Assert.True(stack.IsEmpty);
        }

        AssertMatches(stack);
    }
}
