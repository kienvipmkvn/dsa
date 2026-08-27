using Dsa.Queues;

namespace Dsa.Tests.Queues;

/// <summary>
/// Runs the whole shared contract against LinkedQueue -- every [Fact] in
/// QueueContractTests is inherited and discovered here -- plus the cases that only
/// mean anything when the elements live in nodes: there is no capacity to run out
/// of, and there is a second pointer that has to be told when the queue empties.
/// </summary>
public class LinkedQueueTests : QueueContractTests<LinkedQueue>
{
    [Fact]
    public void DequeuingTheLastElementRetiresTheTail()
    {
        // The bug this implementation exists to teach, isolated to the smallest queue
        // that can have it. One element in, one element out, and the queue is empty
        // -- but if Dequeue nulled the head and left the tail pointing at the node it
        // just removed, the next Enqueue hangs its node off that unreachable one and
        // the queue silently loses everything from then on.
        //
        // The failure is not an exception. Count says 1 and ToArray says nothing,
        // which is why this is worth a dedicated test rather than being left to the
        // shared drain-and-refill case to stumble over.
        var queue = new LinkedQueue();
        queue.Enqueue(1);
        Assert.Equal(1, queue.Dequeue());
        Assert.True(queue.IsEmpty);

        queue.Enqueue(2);
        Assert.Equal(1, queue.Count);
        Assert.Equal(2, queue.Peek());
        Assert.Equal([2], queue.ToArray());
        Assert.True(queue.Contains(2));
        Assert.False(queue.Contains(1));
        Assert.Equal(2, queue.Dequeue());
        AssertMatches(queue);
    }

    [Fact]
    public void TheQueueEmptiesAndRefillsFiftyTimes()
    {
        // The same pointer, hammered. A tail that is only sometimes reset -- reset in
        // Dequeue but not in Clear, say, or reset only when Count was exactly one --
        // survives a single round trip and fails somewhere in here.
        var queue = new LinkedQueue();

        for (int round = 0; round < 50; round++)
        {
            queue.Enqueue(round);
            queue.Enqueue(round + 1000);

            Assert.Equal(round, queue.Dequeue());
            Assert.Equal(round + 1000, queue.Dequeue());
            Assert.True(queue.IsEmpty);

            if (round % 7 == 0)
            {
                // Reach the empty state through Clear instead, from a non-empty
                // queue, so both routes to "no elements" get exercised.
                queue.Enqueue(round);
                queue.Clear();
                AssertMatches(queue);
            }
        }

        queue.Enqueue(99);
        AssertMatches(queue, 99);
    }

    [Fact]
    public void ThereIsNoCapacityToRunOut()
    {
        // LinkedQueue has no buffer and no growth policy, so there is no boundary at
        // which its behaviour changes -- element 100_001 costs exactly what element 2
        // cost. That is the one thing it is unambiguously better at than the ring
        // buffer, whose worst-case Enqueue copies the whole buffer.
        var queue = new LinkedQueue();
        for (int i = 0; i < 100_000; i++)
        {
            queue.Enqueue(i);
            Assert.Equal(0, queue.Peek()); // the front never moves while only adding
        }

        Assert.Equal(100_000, queue.Count);

        for (int i = 0; i < 100_000; i++)
        {
            Assert.Equal(i, queue.Dequeue());
        }

        Assert.True(queue.IsEmpty);
        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());
    }

    [Fact]
    public void ClearDropsTheWholeChainAtOnce()
    {
        // Clear is one assignment per pointer here, not a walk -- dropping the head
        // makes every node unreachable and the GC does the rest. Which is exactly the
        // line that cannot be ported to C++ as written: there, Clear has to walk the
        // chain deleting each node, because nothing else will.
        var queue = new LinkedQueue();
        for (int i = 0; i < 1000; i++)
        {
            queue.Enqueue(i);
        }

        queue.Clear();
        AssertMatches(queue);
        Assert.False(queue.Contains(500));

        queue.Enqueue(7);
        AssertMatches(queue, 7);
    }

    [Fact]
    public void TheChainStaysIntactUnderInterleavedTraffic()
    {
        // A queue held at a small depth for a long time, which is the traffic shape
        // that repeatedly takes the chain down to one node and back up. Every pass
        // through length 1 is another chance for Enqueue and Dequeue to disagree
        // about whether the head and the tail are the same node.
        var queue = new LinkedQueue();
        var model = new Queue<int>();

        for (int i = 0; i < 20_000; i++)
        {
            queue.Enqueue(i);
            model.Enqueue(i);

            if (model.Count >= 2)
            {
                Assert.Equal(model.Dequeue(), queue.Dequeue());
            }

            if (i % 500 == 0)
            {
                // Drain to genuinely empty, not just to short.
                while (model.Count > 0)
                {
                    Assert.Equal(model.Dequeue(), queue.Dequeue());
                }

                AssertMatches(queue);
            }

            Assert.Equal(model.Count, queue.Count);
        }

        AssertMatches(queue, model.ToArray());
    }
}
