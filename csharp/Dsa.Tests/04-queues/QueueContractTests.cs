using Dsa.Queues;

namespace Dsa.Tests.Queues;

/// <summary>
/// Every behaviour all three queues must share, written once. CircularQueueTests,
/// LinkedQueueTests and DequeTests each close the type parameter, and xunit
/// discovers the inherited [Fact]s separately for each -- so one edit here retests
/// all three implementations.
///
/// <para>
/// The hook that makes this pull its weight is AssertMatches: DequeTests overrides
/// it to round-trip an element out of and back into each end, which means every case
/// below -- including the 2000-step random run -- silently verifies the backward
/// head wrap and the back-index arithmetic as well, without a single duplicated
/// test. Same trick MinStackTests used for the running minimum.
/// </para>
///
/// <para>
/// Note how many of the cases here drain the queue completely and then keep using
/// it. That is not padding. Every implementation in this chapter has a distinct way
/// of going wrong at exactly that moment -- LinkedQueue leaves a stale tail,
/// CircularQueue leaves the head somewhere that only works while something is still
/// in front of it -- and a queue that is never fully drained will not show you
/// either.
/// </para>
/// </summary>
public abstract class QueueContractTests<TQueue> where TQueue : IQueue, new()
{
    /// <summary>
    /// A queue holding <paramref name="values"/>, enqueued left to right, so the
    /// first argument is at the front and the last is at the back.
    /// </summary>
    protected static TQueue QueueOf(params int[] values)
    {
        var queue = new TQueue();
        foreach (int value in values)
        {
            queue.Enqueue(value);
        }

        return queue;
    }

    /// <summary>
    /// Asserts the queue holds exactly <paramref name="expected"/>, front first,
    /// checked through every read path there is: Count, IsEmpty, ToArray, Peek.
    /// Overridden by DequeTests to exercise the back end as well.
    /// </summary>
    protected virtual void AssertMatches(TQueue queue, params int[] expected)
    {
        Assert.Equal(expected.Length, queue.Count);
        Assert.Equal(expected.Length == 0, queue.IsEmpty);
        Assert.Equal(expected, queue.ToArray());

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => queue.Peek());
        }
        else
        {
            // The front is the FIRST element of the expected array. This is the line
            // that reads differently from the stack suite, and it is the chapter.
            Assert.Equal(expected[0], queue.Peek());
        }
    }

    // ------------------------------------------------------------------
    // Empty queue
    // ------------------------------------------------------------------

    [Fact]
    public void FreshQueueIsEmpty()
    {
        var queue = new TQueue();
        AssertMatches(queue);
        Assert.Empty(queue.ToArray());
        Assert.False(queue.Contains(1));
    }

    [Fact]
    public void DequeuingAnEmptyQueueThrows()
    {
        var queue = new TQueue();
        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());
        Assert.Throws<InvalidOperationException>(() => queue.Peek());
    }

    [Fact]
    public void DequeuingAfterDrainingThrowsAgain()
    {
        // The head index -- or the head pointer -- has to end up back at a genuinely
        // empty state, not merely at a state that looks empty from Count. A queue
        // that drains to Count 0 while still believing something is there fails here
        // rather than three tests later.
        var queue = QueueOf(1, 2, 3);
        queue.Dequeue();
        queue.Dequeue();
        queue.Dequeue();
        AssertMatches(queue);

        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());
        Assert.Throws<InvalidOperationException>(() => queue.Peek());
    }

    // ------------------------------------------------------------------
    // Enqueue and Peek
    // ------------------------------------------------------------------

    [Fact]
    public void EnqueueAddsAtTheBackAndLeavesTheFrontAlone()
    {
        // The whole difference from a stack in one test: three Enqueues, and Peek
        // answers 10 every time. Push would have moved the answer each time.
        var queue = new TQueue();

        queue.Enqueue(10);
        AssertMatches(queue, 10);
        Assert.Equal(10, queue.Peek());

        queue.Enqueue(20);
        AssertMatches(queue, 10, 20);
        Assert.Equal(10, queue.Peek());

        queue.Enqueue(30);
        AssertMatches(queue, 10, 20, 30);
        Assert.Equal(10, queue.Peek());
    }

    [Fact]
    public void PeekDoesNotRemove()
    {
        var queue = QueueOf(1, 2, 3);

        Assert.Equal(1, queue.Peek());
        Assert.Equal(1, queue.Peek());
        Assert.Equal(1, queue.Peek());

        AssertMatches(queue, 1, 2, 3);
    }

    [Fact]
    public void EnqueuingDuplicatesKeepsThemAllSeparate()
    {
        // A queue is not a set. Three 7s are three elements, and dequeuing one leaves
        // two.
        var queue = QueueOf(7, 7, 7);
        AssertMatches(queue, 7, 7, 7);

        Assert.Equal(7, queue.Dequeue());
        AssertMatches(queue, 7, 7);
        Assert.True(queue.Contains(7));
    }

    // ------------------------------------------------------------------
    // Dequeue order -- the actual point of the structure
    // ------------------------------------------------------------------

    [Fact]
    public void DequeueReturnsElementsInTheOrderTheyWereEnqueued()
    {
        var queue = QueueOf(1, 2, 3);

        Assert.Equal(1, queue.Dequeue());
        AssertMatches(queue, 2, 3);

        Assert.Equal(2, queue.Dequeue());
        AssertMatches(queue, 3);

        Assert.Equal(3, queue.Dequeue());
        AssertMatches(queue);
    }

    [Fact]
    public void InterleavedEnqueueAndDequeueKeepsBothEndsStraight()
    {
        // Adding at one end while removing at the other is the pattern a stack never
        // produces, and it is where an implementation that confuses its two ends
        // falls over. It also walks the head forward through the buffer, which is
        // what starts the circular version wrapping.
        var queue = new TQueue();

        queue.Enqueue(1);
        queue.Enqueue(2);
        Assert.Equal(1, queue.Dequeue());
        AssertMatches(queue, 2);

        queue.Enqueue(3);
        AssertMatches(queue, 2, 3);

        queue.Enqueue(4);
        Assert.Equal(2, queue.Dequeue());
        Assert.Equal(3, queue.Dequeue());
        AssertMatches(queue, 4);

        Assert.Equal(4, queue.Dequeue());
        AssertMatches(queue);
    }

    [Fact]
    public void EnqueuingAfterDrainingRebuildsTheQueue()
    {
        // The single most valuable case in the file for this chapter. LinkedQueue
        // that forgets to null its tail on the emptying Dequeue passes everything
        // above and fails right here: the 9 gets hung off an unreachable node and
        // never appears again.
        var queue = QueueOf(1, 2, 3);
        queue.Dequeue();
        queue.Dequeue();
        queue.Dequeue();
        AssertMatches(queue);

        queue.Enqueue(9);
        AssertMatches(queue, 9);
        Assert.Equal(9, queue.Peek());

        queue.Enqueue(8);
        AssertMatches(queue, 9, 8);
        Assert.Equal(9, queue.Dequeue());
        Assert.Equal(8, queue.Dequeue());
        AssertMatches(queue);
    }

    [Fact]
    public void DrainingAndRefillingRepeatedlyStaysCorrect()
    {
        // The same idea, several times over and at varying depths, because a stale
        // pointer or a mis-reset index sometimes survives one round trip and not the
        // next. Also the case that walks a ring buffer's head right around the
        // buffer more than once.
        var queue = new TQueue();

        for (int round = 1; round <= 8; round++)
        {
            for (int i = 0; i < round; i++)
            {
                queue.Enqueue(round * 100 + i);
            }

            Assert.Equal(round, queue.Count);
            Assert.Equal(round * 100, queue.Peek());

            for (int i = 0; i < round; i++)
            {
                Assert.Equal(round * 100 + i, queue.Dequeue());
            }

            AssertMatches(queue);
        }
    }

    // ------------------------------------------------------------------
    // ToArray ordering
    // ------------------------------------------------------------------

    [Fact]
    public void ToArrayIsFrontFirst()
    {
        // Documented on IQueue, and worth one dedicated test rather than only being
        // implied by AssertMatches: index 0 is what Peek returns and what Dequeue
        // will hand back next.
        var queue = QueueOf(10, 20, 30);
        int[] contents = queue.ToArray();

        Assert.Equal([10, 20, 30], contents);
        Assert.Equal(contents[0], queue.Peek());
    }

    [Fact]
    public void ToArrayCopiesRatherThanAliasing()
    {
        // Mutating the returned array must not reach back into the queue -- and on a
        // buffer-backed implementation that is a real risk, because the obvious wrong
        // answer is to hand out the internal buffer. It is doubly wrong here: the
        // internal buffer is not even in the right order once the queue has wrapped.
        var queue = QueueOf(1, 2, 3);
        int[] contents = queue.ToArray();
        contents[0] = 99;

        AssertMatches(queue, 1, 2, 3);
    }

    [Fact]
    public void ToArrayIsCorrectAfterTheFrontHasMoved()
    {
        // ToArray on a queue that has never been dequeued reads straight out of the
        // buffer from slot 0, and so does a completely broken implementation. This
        // moves the front along first, so anything that ignores the head index -- or
        // reads Capacity elements instead of Count -- is exposed.
        var queue = QueueOf(1, 2, 3, 4, 5);
        queue.Dequeue();
        queue.Dequeue();
        queue.Enqueue(6);

        Assert.Equal([3, 4, 5, 6], queue.ToArray());
        AssertMatches(queue, 3, 4, 5, 6);
    }

    // ------------------------------------------------------------------
    // Contains and Clear
    // ------------------------------------------------------------------

    [Fact]
    public void ContainsFindsWhatIsInTheQueue()
    {
        var queue = QueueOf(10, 20, 30);

        Assert.True(queue.Contains(10)); // front
        Assert.True(queue.Contains(20)); // middle
        Assert.True(queue.Contains(30)); // back
        Assert.False(queue.Contains(0));
        Assert.False(new TQueue().Contains(0));
    }

    [Fact]
    public void DequeuedValuesAreGone()
    {
        // On a ring buffer the dequeued value is still sitting in the slot the head
        // just left. Contains has to scan the live range only, or it reports elements
        // that were removed long ago.
        var queue = QueueOf(1, 2, 3);
        queue.Dequeue();

        Assert.False(queue.Contains(1));
        Assert.True(queue.Contains(2));
        AssertMatches(queue, 2, 3);
    }

    [Fact]
    public void ClearEmptiesAndTheQueueIsReusable()
    {
        var queue = QueueOf(1, 2, 3);

        queue.Clear();
        AssertMatches(queue);
        Assert.False(queue.Contains(2));
        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());

        queue.Enqueue(4);
        queue.Enqueue(5);
        AssertMatches(queue, 4, 5);
        Assert.Equal(4, queue.Dequeue());
    }

    [Fact]
    public void ClearOnAPartlyDrainedQueueResetsEverything()
    {
        // Clear reached from a state where the head has already moved. A ring buffer
        // that zeroes the size but leaves the head, then refills, has to still be
        // consistent -- and a linked queue that clears the head but not the tail is
        // in the stale-tail state again, by a different route.
        var queue = QueueOf(1, 2, 3, 4);
        queue.Dequeue();
        queue.Dequeue();

        queue.Clear();
        AssertMatches(queue);

        queue.Enqueue(7);
        queue.Enqueue(8);
        AssertMatches(queue, 7, 8);
        Assert.Equal(7, queue.Dequeue());
        Assert.Equal(8, queue.Dequeue());
        AssertMatches(queue);
    }

    [Fact]
    public void ClearOnAnEmptyQueueIsHarmless()
    {
        var queue = new TQueue();
        queue.Clear();
        AssertMatches(queue);
    }

    // ------------------------------------------------------------------
    // Volume and mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void BulkEnqueueThenDrainPreservesTheInputOrder()
    {
        var queue = new TQueue();
        for (int i = 0; i < 1000; i++)
        {
            queue.Enqueue(i);
        }

        Assert.Equal(1000, queue.Count);
        Assert.Equal(0, queue.Peek());

        int[] contents = queue.ToArray();
        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(i, contents[i]);
        }

        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(i, queue.Dequeue());
        }

        AssertMatches(queue);
    }

    [Fact]
    public void SteadyStateTrafficRunsForever()
    {
        // A queue held at a constant small depth while 50_000 elements pass through
        // it. This is the shape real queues actually run at -- producers and
        // consumers roughly in balance -- and it is the shape that separates a real
        // implementation from one that merely passes the small cases:
        //
        //   * a ring buffer wraps its head around the buffer thousands of times;
        //   * a queue that shifts on Dequeue, or that grows without ever reusing a
        //     vacated slot, is O(n) per element or unbounded in memory and this
        //     takes visibly long.
        var queue = new TQueue();
        for (int i = 0; i < 5; i++)
        {
            queue.Enqueue(i);
        }

        for (int i = 5; i < 50_000; i++)
        {
            Assert.Equal(i - 5, queue.Dequeue());
            queue.Enqueue(i);
            Assert.Equal(5, queue.Count);
        }

        Assert.Equal([49_995, 49_996, 49_997, 49_998, 49_999], queue.ToArray());
    }

    [Fact]
    public void MixedTrafficMatchesAReferenceQueue()
    {
        // The most useful test in the file: 2000 pseudo-random operations run against
        // System.Collections.Generic.Queue<int> in lockstep. Any disagreement about
        // ordering, either end, a wrap, or -- through the Deque override of
        // AssertMatches -- the back-end arithmetic, surfaces here in a case no one
        // thought to write by hand. The seed is fixed, so a failure is reproducible.
        //
        // The value range is deliberately narrow (0..19) so duplicates come up
        // constantly, and Dequeue is weighted to fire slightly less often than
        // Enqueue so the queue spends its time at a non-trivial depth rather than
        // hovering around empty.
        var random = new Random(20260826);
        var queue = new TQueue();
        var model = new Queue<int>();

        for (int step = 0; step < 2000; step++)
        {
            switch (random.Next(6))
            {
                case 0:
                case 1:
                case 2:
                    int value = random.Next(20);
                    queue.Enqueue(value);
                    model.Enqueue(value);
                    break;

                case 3 when model.Count > 0:
                    Assert.Equal(model.Dequeue(), queue.Dequeue());
                    break;

                case 4 when model.Count > 0:
                    Assert.Equal(model.Peek(), queue.Peek());
                    break;

                case 5 when model.Count > 40:
                    queue.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, queue.Count);
        }

        // Queue<int> enumerates front first, and so does ToArray -- no reversing
        // here, unlike the stack suite, where the two disagreed.
        AssertMatches(queue, model.ToArray());
    }
}
