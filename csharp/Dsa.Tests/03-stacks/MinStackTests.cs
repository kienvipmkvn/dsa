using Dsa.Stacks;

namespace Dsa.Tests.Stacks;

/// <summary>
/// Runs the whole shared contract against MinStack, with AssertMatches strengthened
/// to check Min() as well. That one override is what makes every inherited case --
/// the interleaved pushes, the drain-and-refill, the 2000-step random run -- double
/// as a check that the running minimum was maintained, which is the bug this
/// structure is prone to and the one a plain LIFO test can never see.
/// </summary>
public class MinStackTests : StackContractTests<MinStack>
{
    protected override void AssertMatches(MinStack stack, params int[] expected)
    {
        base.AssertMatches(stack, expected);

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => stack.Min());
        }
        else
        {
            int smallest = expected[0];
            foreach (int value in expected)
            {
                if (value < smallest)
                {
                    smallest = value;
                }
            }

            Assert.Equal(smallest, stack.Min());
        }
    }

    [Fact]
    public void MinTracksTheSmallestAsItIsPushed()
    {
        var stack = new MinStack();

        stack.Push(5);
        AssertMatches(stack, 5); // min 5

        stack.Push(9); // bigger: min unchanged
        AssertMatches(stack, 5, 9);

        stack.Push(3); // smaller: new min
        AssertMatches(stack, 5, 9, 3);

        stack.Push(4); // bigger than the min but not than the top
        AssertMatches(stack, 5, 9, 3, 4);
    }

    [Fact]
    public void MinRestoresTheOlderValueOnPop()
    {
        // The reason one field cannot do this job. Popping the 3 has to bring back 5,
        // which nothing in the stack itself records -- only the parallel minimums do.
        var stack = new MinStack();
        stack.Push(5);
        stack.Push(3);
        Assert.Equal(3, stack.Min());

        Assert.Equal(3, stack.Pop());
        Assert.Equal(5, stack.Min());

        Assert.Equal(5, stack.Pop());
        Assert.True(stack.IsEmpty);
        Assert.Throws<InvalidOperationException>(() => stack.Min());
    }

    [Fact]
    public void MinSurvivesRepeatedMinimums()
    {
        // The case that breaks the space-optimised variant when it uses < instead of
        // <=: the minimum appears three times, and popping one of them must not
        // retire the record the other two still depend on.
        var stack = new MinStack();
        stack.Push(2);
        stack.Push(5);
        stack.Push(2);
        stack.Push(7);
        stack.Push(2);
        AssertMatches(stack, 2, 5, 2, 7, 2);

        Assert.Equal(2, stack.Pop());
        AssertMatches(stack, 2, 5, 2, 7); // still 2 -- the middle one

        Assert.Equal(7, stack.Pop());
        Assert.Equal(2, stack.Pop());
        AssertMatches(stack, 2, 5); // still 2 -- the bottom one

        Assert.Equal(5, stack.Pop());
        AssertMatches(stack, 2);
    }

    [Fact]
    public void MinHandlesADescendingRun()
    {
        // Every push is a new minimum, so the minimums stack is strictly decreasing
        // and every pop moves the answer.
        var stack = new MinStack();
        for (int i = 10; i >= 1; i--)
        {
            stack.Push(i);
            Assert.Equal(i, stack.Min());
        }

        for (int i = 1; i <= 10; i++)
        {
            Assert.Equal(i, stack.Min());
            Assert.Equal(i, stack.Pop());
        }

        Assert.True(stack.IsEmpty);
    }

    [Fact]
    public void MinHandlesAnAscendingRun()
    {
        // The mirror image: nothing after the first push changes the answer, which is
        // exactly the shape that makes the parallel stack look wasteful -- the same
        // number recorded ten times over.
        var stack = new MinStack();
        for (int i = 1; i <= 10; i++)
        {
            stack.Push(i);
            Assert.Equal(1, stack.Min());
        }

        for (int i = 10; i >= 1; i--)
        {
            Assert.Equal(1, stack.Min());
            Assert.Equal(i, stack.Pop());
        }
    }

    [Fact]
    public void MinHandlesNegativesAndTheExtremes()
    {
        // int.MinValue is worth one test on its own: an implementation that seeds its
        // running minimum with a sentinel rather than with the first pushed value
        // tends to pick int.MaxValue and then get this exactly wrong.
        var stack = new MinStack();
        stack.Push(0);
        Assert.Equal(0, stack.Min());

        stack.Push(-5);
        Assert.Equal(-5, stack.Min());

        stack.Push(int.MinValue);
        Assert.Equal(int.MinValue, stack.Min());

        stack.Push(int.MaxValue);
        Assert.Equal(int.MinValue, stack.Min());

        Assert.Equal(int.MaxValue, stack.Pop());
        Assert.Equal(int.MinValue, stack.Pop());
        Assert.Equal(-5, stack.Min());
    }

    [Fact]
    public void ClearResetsTheMinimumsToo()
    {
        // Clearing the values but not the minimums leaves a stack that reports Count 0
        // and still answers Min() -- and worse, the next Push compares against a
        // minimum from the previous life and records a number that is not in the
        // stack at all.
        var stack = new MinStack();
        stack.Push(1);
        stack.Push(2);
        Assert.Equal(1, stack.Min());

        stack.Clear();
        Assert.Throws<InvalidOperationException>(() => stack.Min());

        stack.Push(9);
        Assert.Equal(9, stack.Min()); // 9, not the 1 from before
        AssertMatches(stack, 9);
    }

    [Fact]
    public void MinAgreesWithARescanUnderRandomTraffic()
    {
        // AssertMatches already checks Min on every case in the shared contract. This
        // one goes the other way: it drives long random runs and compares against the
        // honest O(n) answer -- rescan the whole model for its smallest -- after every
        // single operation, which is the definition Min is supposed to be a fast
        // shortcut for.
        var random = new Random(20260826);
        var stack = new MinStack();
        var model = new List<int>();

        for (int step = 0; step < 5000; step++)
        {
            if (model.Count == 0 || random.Next(3) != 0)
            {
                int value = random.Next(-10, 10);
                stack.Push(value);
                model.Add(value);
            }
            else
            {
                Assert.Equal(model[^1], stack.Pop());
                model.RemoveAt(model.Count - 1);
            }

            Assert.Equal(model.Count, stack.Count);

            if (model.Count > 0)
            {
                int smallest = model[0];
                foreach (int value in model)
                {
                    if (value < smallest)
                    {
                        smallest = value;
                    }
                }

                Assert.Equal(smallest, stack.Min());
                Assert.Equal(model[^1], stack.Peek());
            }
            else
            {
                Assert.Throws<InvalidOperationException>(() => stack.Min());
            }
        }
    }
}
