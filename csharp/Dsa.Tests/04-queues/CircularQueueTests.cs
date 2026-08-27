using Dsa.Queues;

namespace Dsa.Tests.Queues;

/// <summary>
/// Runs the whole shared contract against CircularQueue -- every [Fact] in
/// QueueContractTests is inherited and discovered here -- plus the cases that only
/// mean anything when the elements live in a ring buffer: the growth sequence, what
/// happens when the run wraps, and the promise that a queue at steady state stops
/// allocating altogether.
/// </summary>
public class CircularQueueTests : QueueContractTests<CircularQueue>
{
    /// <summary>
    /// Enqueues and dequeues until the head sits at <paramref name="head"/>, leaving
    /// <paramref name="values"/> in the queue. Used by the wrap tests, which need to
    /// put the run somewhere specific without reaching into the private fields.
    /// </summary>
    private static CircularQueue Wrapped(int head, params int[] values)
    {
        var queue = new CircularQueue();

        // Grow to the capacity the caller is assuming, then walk the head forward by
        // enqueuing and immediately dequeuing the same number of throwaway values.
        for (int i = 0; i < values.Length; i++)
        {
            queue.Enqueue(-1);
        }

        for (int i = 0; i < values.Length; i++)
        {
            queue.Dequeue();
        }

        int capacity = queue.Capacity;
        for (int i = 0; i < (head - values.Length + capacity) % capacity; i++)
        {
            queue.Enqueue(-1);
            queue.Dequeue();
        }

        foreach (int value in values)
        {
            queue.Enqueue(value);
        }

        return queue;
    }

    [Fact]
    public void CapacityDoublesOnDemand()
    {
        // The same sequence DynamicArray and ArrayStack assert: 0 -> 1 -> 2 -> 4 -> 8.
        // Pinning it down is what makes "amortised O(1)" a claim about this code
        // rather than about ring buffers in general -- growing by one instead would
        // pass every other test in the suite and be O(n) per Enqueue.
        var queue = new CircularQueue();
        Assert.Equal(0, queue.Capacity);

        queue.Enqueue(1);
        Assert.Equal(1, queue.Capacity);

        queue.Enqueue(2);
        Assert.Equal(2, queue.Capacity);

        queue.Enqueue(3);
        Assert.Equal(4, queue.Capacity);

        queue.Enqueue(4);
        Assert.Equal(4, queue.Capacity);

        queue.Enqueue(5);
        Assert.Equal(8, queue.Capacity);

        AssertMatches(queue, 1, 2, 3, 4, 5);
    }

    [Fact]
    public void AFullBufferIsNotConfusedWithAnEmptyOne()
    {
        // Count exactly Capacity, which is the state where head and tail coincide and
        // where a two-index implementation with no size field cannot tell full from
        // empty. Filling it, reading it and draining it are three separate chances to
        // get that wrong.
        var queue = new CircularQueue();
        for (int i = 1; i <= 4; i++)
        {
            queue.Enqueue(i);
        }

        Assert.Equal(4, queue.Capacity);
        Assert.Equal(4, queue.Count);
        Assert.False(queue.IsEmpty);
        AssertMatches(queue, 1, 2, 3, 4);

        for (int i = 1; i <= 4; i++)
        {
            Assert.Equal(i, queue.Dequeue());
        }

        Assert.True(queue.IsEmpty);
        Assert.Equal(4, queue.Capacity); // still there, still not confused
        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());
    }

    [Fact]
    public void TheRunWrapsAroundTheEndOfTheBuffer()
    {
        // Capacity 4, head walked to 2, then four elements enqueued: the run occupies
        // slots 2, 3, 0, 1 and is physically stored out of order. Everything that
        // reads the queue has to go through the head index and the modulo to see it
        // correctly.
        var queue = Wrapped(2, 10, 20, 30, 40);

        Assert.Equal(4, queue.Capacity);
        Assert.Equal(4, queue.Count);
        Assert.Equal(10, queue.Peek());
        Assert.Equal([10, 20, 30, 40], queue.ToArray());
        Assert.True(queue.Contains(30));
        Assert.False(queue.Contains(-1)); // the throwaway values are not live

        Assert.Equal(10, queue.Dequeue());
        Assert.Equal(20, queue.Dequeue());
        AssertMatches(queue, 30, 40);
    }

    [Fact]
    public void GrowingAWrappedQueueKeepsTheReadingOrder()
    {
        // The chapter's headline bug. The run is split across the end of the buffer,
        // so a Grow that copies slot for slot preserves the storage layout and
        // scrambles the reading order -- the two halves come back swapped. Copying
        // logically, front first, is the only version that survives this.
        //
        // A queue that only ever grows before its first Dequeue -- which is every
        // other growth test in this file -- passes with the broken copy.
        var queue = Wrapped(2, 10, 20, 30, 40);
        Assert.Equal(4, queue.Capacity);

        queue.Enqueue(50); // forces the grow, from a wrapped state

        Assert.Equal(8, queue.Capacity);
        Assert.Equal([10, 20, 30, 40, 50], queue.ToArray());
        AssertMatches(queue, 10, 20, 30, 40, 50);

        for (int expected = 10; expected <= 50; expected += 10)
        {
            Assert.Equal(expected, queue.Dequeue());
        }

        AssertMatches(queue);
    }

    [Fact]
    public void SteadyStateNeverGrowsTheBuffer()
    {
        // The promise the word "circular" is making. Five elements pass through the
        // queue 50_000 times over, and because every Dequeue frees a slot that a
        // later Enqueue reuses, the buffer allocated at the start is the buffer still
        // in use at the end.
        //
        // An implementation that only ever moves forwards -- one that appends at
        // _size and never reuses a vacated slot -- passes every ordering test in the
        // suite and fails here, having allocated 50_000 slots to hold five ints.
        var queue = new CircularQueue();
        for (int i = 0; i < 5; i++)
        {
            queue.Enqueue(i);
        }

        int settled = queue.Capacity;
        Assert.Equal(8, settled);

        for (int i = 5; i < 50_000; i++)
        {
            Assert.Equal(i - 5, queue.Dequeue());
            queue.Enqueue(i);
        }

        Assert.Equal(settled, queue.Capacity);
        Assert.Equal(5, queue.Count);
        Assert.Equal([49_995, 49_996, 49_997, 49_998, 49_999], queue.ToArray());
    }

    [Fact]
    public void CapacitySurvivesDequeueAndClear()
    {
        // Deliberate: the buffer never shrinks. Releasing it on Dequeue would make a
        // queue at the capacity boundary allocate and copy on every operation, and a
        // Clear is usually followed by a refill.
        var queue = new CircularQueue();
        for (int i = 0; i < 10; i++)
        {
            queue.Enqueue(i);
        }

        int grown = queue.Capacity;
        Assert.Equal(16, grown);

        queue.Dequeue();
        queue.Dequeue();
        Assert.Equal(grown, queue.Capacity);

        queue.Clear();
        Assert.Equal(grown, queue.Capacity);
        AssertMatches(queue);

        // And refilling into the retained buffer must not grow again.
        for (int i = 0; i < 16; i++)
        {
            queue.Enqueue(i);
        }

        Assert.Equal(grown, queue.Capacity);
        Assert.Equal(16, queue.Count);
    }

    [Fact]
    public void ClearAfterWrappingLeavesAUsableQueue()
    {
        // Clear reached from a wrapped state. If it zeroes the size but leaves the
        // head somewhere in the middle of the buffer, the queue is still correct --
        // an empty ring may start anywhere -- so this checks that the refill really
        // does work either way rather than only when the head happens to be at 0.
        var queue = Wrapped(3, 1, 2, 3, 4);
        queue.Clear();
        AssertMatches(queue);

        for (int i = 1; i <= 6; i++)
        {
            queue.Enqueue(i);
        }

        AssertMatches(queue, 1, 2, 3, 4, 5, 6);
        Assert.Equal(1, queue.Dequeue());
        Assert.Equal(2, queue.Dequeue());
        AssertMatches(queue, 3, 4, 5, 6);
    }

    [Fact]
    public void GrowingKeepsEverythingInOrderAcrossManyBoundaries()
    {
        // A grow copies the live elements into a new buffer, and copying Capacity of
        // them instead of Count -- or starting at slot 0 instead of the head -- is a
        // bug that only appears at a boundary. This crosses several, with the head
        // moved off zero first so no grow is ever the easy case.
        var queue = new CircularQueue();
        for (int i = 0; i < 3; i++)
        {
            queue.Enqueue(-1);
        }

        for (int i = 0; i < 3; i++)
        {
            queue.Dequeue();
        }

        Assert.Equal(4, queue.Capacity); // head is now at slot 3, not slot 0

        for (int i = 0; i < 100; i++)
        {
            queue.Enqueue(i);
            Assert.Equal(0, queue.Peek());
            Assert.Equal(i + 1, queue.Count);
        }

        for (int i = 0; i < 100; i++)
        {
            Assert.Equal(i, queue.Dequeue());
        }

        AssertMatches(queue);
    }

    [Fact]
    public void DeepQueueDoesNotDegrade()
    {
        // 100k enqueues means seventeen grows in total, not 100k of them. Not a
        // timing test, but a growth policy of "capacity + 1" would take visibly long
        // here, and so would a Dequeue that shifts.
        var queue = new CircularQueue();
        for (int i = 0; i < 100_000; i++)
        {
            queue.Enqueue(i);
        }

        Assert.Equal(100_000, queue.Count);
        Assert.Equal(131_072, queue.Capacity);
        Assert.Equal(0, queue.Peek());

        for (int i = 0; i < 100_000; i++)
        {
            Assert.Equal(i, queue.Dequeue());
        }

        Assert.True(queue.IsEmpty);
    }
}
