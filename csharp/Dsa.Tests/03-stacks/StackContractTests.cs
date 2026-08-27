using Dsa.Stacks;

namespace Dsa.Tests.Stacks;

/// <summary>
/// Every behaviour all three stacks must share, written once. ArrayStackTests,
/// LinkedStackTests and MinStackTests each close the type parameter, and xunit
/// discovers the inherited [Fact]s separately for each -- so one edit here retests
/// all three implementations.
///
/// <para>
/// The hook that makes this pull its weight is AssertMatches: MinStackTests
/// overrides it to also check Min(), which means every case below -- including the
/// 2000-step random run -- silently verifies the minimum tracking as well, without a
/// single duplicated test. Same trick DoublyLinkedListTests used for the backward
/// chain.
/// </para>
/// </summary>
public abstract class StackContractTests<TStack> where TStack : IStack, new()
{
    /// <summary>
    /// A stack holding <paramref name="values"/>, pushed left to right, so the last
    /// argument ends up on top.
    /// </summary>
    protected static TStack StackOf(params int[] values)
    {
        var stack = new TStack();
        foreach (int value in values)
        {
            stack.Push(value);
        }

        return stack;
    }

    /// <summary>
    /// Asserts the stack holds exactly <paramref name="expected"/>, bottom first,
    /// checked through every read path there is: Count, IsEmpty, ToArray, Peek.
    /// Overridden by MinStackTests to check the minimum as well.
    /// </summary>
    protected virtual void AssertMatches(TStack stack, params int[] expected)
    {
        Assert.Equal(expected.Length, stack.Count);
        Assert.Equal(expected.Length == 0, stack.IsEmpty);
        Assert.Equal(expected, stack.ToArray());

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => stack.Peek());
        }
        else
        {
            // The top is the LAST element of the expected array, not the first.
            Assert.Equal(expected[^1], stack.Peek());
        }
    }

    // ------------------------------------------------------------------
    // Empty stack
    // ------------------------------------------------------------------

    [Fact]
    public void FreshStackIsEmpty()
    {
        var stack = new TStack();
        AssertMatches(stack);
        Assert.Empty(stack.ToArray());
        Assert.False(stack.Contains(1));
    }

    [Fact]
    public void PoppingAnEmptyStackThrows()
    {
        var stack = new TStack();
        Assert.Throws<InvalidOperationException>(() => stack.Pop());
        Assert.Throws<InvalidOperationException>(() => stack.Peek());
    }

    [Fact]
    public void PoppingAfterDrainingThrowsAgain()
    {
        // The top pointer -- or the size counter -- has to end up back exactly where
        // it started, not merely near enough. A stack that drains to Count 0 while
        // still believing something is there fails here rather than three tests later.
        var stack = StackOf(1, 2, 3);
        stack.Pop();
        stack.Pop();
        stack.Pop();
        AssertMatches(stack);

        Assert.Throws<InvalidOperationException>(() => stack.Pop());
        Assert.Throws<InvalidOperationException>(() => stack.Peek());
    }

    // ------------------------------------------------------------------
    // Push and Peek
    // ------------------------------------------------------------------

    [Fact]
    public void PushPutsTheValueOnTop()
    {
        var stack = new TStack();

        stack.Push(10);
        AssertMatches(stack, 10);

        stack.Push(20);
        AssertMatches(stack, 10, 20);

        stack.Push(30);
        AssertMatches(stack, 10, 20, 30);
    }

    [Fact]
    public void PeekDoesNotRemove()
    {
        var stack = StackOf(1, 2, 3);

        Assert.Equal(3, stack.Peek());
        Assert.Equal(3, stack.Peek());
        Assert.Equal(3, stack.Peek());

        AssertMatches(stack, 1, 2, 3);
    }

    [Fact]
    public void PushingDuplicatesKeepsThemAllSeparate()
    {
        // A stack is not a set. Three 7s are three elements, and popping one leaves
        // two -- which is also the case MinStack is most likely to get wrong.
        var stack = StackOf(7, 7, 7);
        AssertMatches(stack, 7, 7, 7);

        Assert.Equal(7, stack.Pop());
        AssertMatches(stack, 7, 7);
        Assert.True(stack.Contains(7));
    }

    // ------------------------------------------------------------------
    // Pop order -- the actual point of the structure
    // ------------------------------------------------------------------

    [Fact]
    public void PopReturnsElementsInReverseOrderOfPushing()
    {
        var stack = StackOf(1, 2, 3);

        Assert.Equal(3, stack.Pop());
        AssertMatches(stack, 1, 2);

        Assert.Equal(2, stack.Pop());
        AssertMatches(stack, 1);

        Assert.Equal(1, stack.Pop());
        AssertMatches(stack);
    }

    [Fact]
    public void InterleavedPushAndPopStillTracksTheTop()
    {
        // Pushing to a fixed depth and popping straight back down is the pattern that
        // catches an off-by-one in whichever direction the top pointer moves.
        var stack = new TStack();

        stack.Push(1);
        stack.Push(2);
        Assert.Equal(2, stack.Pop());
        AssertMatches(stack, 1);

        stack.Push(3);
        AssertMatches(stack, 1, 3);

        stack.Push(4);
        Assert.Equal(4, stack.Pop());
        Assert.Equal(3, stack.Pop());
        AssertMatches(stack, 1);

        Assert.Equal(1, stack.Pop());
        AssertMatches(stack);
    }

    [Fact]
    public void PushingAfterDrainingRebuildsTheStack()
    {
        var stack = StackOf(1, 2, 3);
        stack.Pop();
        stack.Pop();
        stack.Pop();
        AssertMatches(stack);

        stack.Push(9);
        AssertMatches(stack, 9);

        stack.Push(8);
        AssertMatches(stack, 9, 8);
        Assert.Equal(8, stack.Pop());
        Assert.Equal(9, stack.Pop());
        AssertMatches(stack);
    }

    // ------------------------------------------------------------------
    // ToArray ordering
    // ------------------------------------------------------------------

    [Fact]
    public void ToArrayIsBottomFirst()
    {
        // Documented on IStack, and worth one dedicated test rather than only being
        // implied by AssertMatches: index 0 is the oldest element, the last entry is
        // what Peek returns.
        var stack = StackOf(10, 20, 30);
        int[] contents = stack.ToArray();

        Assert.Equal([10, 20, 30], contents);
        Assert.Equal(contents[^1], stack.Peek());
    }

    [Fact]
    public void ToArrayCopiesRatherThanAliasing()
    {
        // Mutating the returned array must not reach back into the stack -- and on an
        // array-backed implementation that is a real risk, because the obvious wrong
        // answer is to hand out the internal buffer.
        var stack = StackOf(1, 2, 3);
        int[] contents = stack.ToArray();
        contents[0] = 99;

        AssertMatches(stack, 1, 2, 3);
    }

    // ------------------------------------------------------------------
    // Contains and Clear
    // ------------------------------------------------------------------

    [Fact]
    public void ContainsFindsWhatIsOnTheStack()
    {
        var stack = StackOf(10, 20, 30);

        Assert.True(stack.Contains(10)); // bottom
        Assert.True(stack.Contains(20)); // middle
        Assert.True(stack.Contains(30)); // top
        Assert.False(stack.Contains(0));
        Assert.False(new TStack().Contains(0));
    }

    [Fact]
    public void PoppedValuesAreGone()
    {
        // On an array-backed stack the popped value is still sitting in the buffer.
        // Contains has to scan the live range only, or it reports elements that were
        // removed long ago.
        var stack = StackOf(1, 2, 3);
        stack.Pop();

        Assert.False(stack.Contains(3));
        Assert.True(stack.Contains(2));
        AssertMatches(stack, 1, 2);
    }

    [Fact]
    public void ClearEmptiesAndTheStackIsReusable()
    {
        var stack = StackOf(1, 2, 3);

        stack.Clear();
        AssertMatches(stack);
        Assert.False(stack.Contains(2));
        Assert.Throws<InvalidOperationException>(() => stack.Pop());

        stack.Push(4);
        stack.Push(5);
        AssertMatches(stack, 4, 5);
        Assert.Equal(5, stack.Pop());
    }

    [Fact]
    public void ClearOnAnEmptyStackIsHarmless()
    {
        var stack = new TStack();
        stack.Clear();
        AssertMatches(stack);
    }

    // ------------------------------------------------------------------
    // Volume and mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void BulkPushThenDrainReversesTheInput()
    {
        var stack = new TStack();
        for (int i = 0; i < 1000; i++)
        {
            stack.Push(i);
        }

        Assert.Equal(1000, stack.Count);
        Assert.Equal(999, stack.Peek());

        int[] contents = stack.ToArray();
        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(i, contents[i]);
        }

        for (int i = 999; i >= 0; i--)
        {
            Assert.Equal(i, stack.Pop());
        }

        AssertMatches(stack);
    }

    [Fact]
    public void MixedTrafficMatchesAReferenceStack()
    {
        // The most useful test in the file: 2000 pseudo-random operations run against
        // System.Collections.Generic.Stack<int> in lockstep. Any disagreement about
        // ordering, the top pointer, or -- through the MinStack override of
        // AssertMatches -- the running minimum, surfaces here in a case no one thought
        // to write by hand. The seed is fixed, so a failure is reproducible.
        //
        // The value range is deliberately narrow (0..19) so duplicates, and repeated
        // minimums in particular, come up constantly.
        var random = new Random(20260826);
        var stack = new TStack();
        var model = new Stack<int>();

        for (int step = 0; step < 2000; step++)
        {
            switch (random.Next(6))
            {
                case 0:
                case 1:
                case 2:
                    int value = random.Next(20);
                    stack.Push(value);
                    model.Push(value);
                    break;

                case 3 when model.Count > 0:
                    Assert.Equal(model.Pop(), stack.Pop());
                    break;

                case 4 when model.Count > 0:
                    Assert.Equal(model.Peek(), stack.Peek());
                    break;

                case 5 when model.Count > 40:
                    stack.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, stack.Count);
        }

        // Stack<int> enumerates top first; ToArray here is bottom first.
        int[] expected = model.ToArray();
        Array.Reverse(expected);
        AssertMatches(stack, expected);
    }
}
