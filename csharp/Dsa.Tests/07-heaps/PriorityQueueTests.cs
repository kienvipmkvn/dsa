using Dsa.Heaps;

namespace Dsa.Tests.Heaps;

/// <summary>
/// PriorityQueue's own suite. No shared contract here, and that is not an oversight:
/// there is one implementation in this half of the chapter, and an abstract base
/// class with exactly one subclass is a base class doing no work. MinHeap and MaxHeap
/// earned HeapContractTests because there are two of them; if a PairingHeap or a
/// SkewHeap arrives later with the same surface, this file is what gets lifted.
///
/// <para>
/// The queue holds string payloads keyed by int priorities, which is the first
/// structure in the repo whose elements are not the things being compared. Half the
/// cases below exist because of that split: the payload must never influence the
/// ordering, and the ordering must never be visible from the payload.
/// </para>
///
/// <para>
/// The other half exist because of stability. A heap is not stable on its own, so
/// EqualPrioritiesComeOutInArrivalOrder and its neighbours are the ones that force
/// the arrival stamp to exist and to be used. They are deliberately hard to pass by
/// accident: the payloads are enqueued in an order that is not alphabetical, not
/// reverse alphabetical, and not the tree order a naive heap would produce.
/// </para>
/// </summary>
public class PriorityQueueTests
{
    private static PriorityQueue QueueOf(params (string Value, int Priority)[] items)
    {
        var queue = new PriorityQueue();
        foreach ((string value, int priority) in items)
        {
            queue.Enqueue(value, priority);
        }

        return queue;
    }

    /// <summary>Dequeues everything and returns the payloads in the order they came.</summary>
    private static string[] Drain(PriorityQueue queue)
    {
        var drained = new string[queue.Count];
        for (int i = 0; i < drained.Length; i++)
        {
            drained[i] = queue.Dequeue();
        }

        return drained;
    }

    /// <summary>
    /// Asserts the queue will serve exactly <paramref name="expected"/>, in that
    /// order, through every read path there is -- Count, IsEmpty, ToArray, Peek --
    /// without consuming anything.
    /// </summary>
    private static void AssertServes(PriorityQueue queue, params string[] expected)
    {
        Assert.Equal(expected.Length, queue.Count);
        Assert.Equal(expected.Length == 0, queue.IsEmpty);
        Assert.Equal(expected, queue.ToArray());

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => queue.Peek());
            Assert.Throws<InvalidOperationException>(() => queue.PeekPriority());
        }
        else
        {
            Assert.Equal(expected[0], queue.Peek());
        }
    }

    // ------------------------------------------------------------------
    // Empty queue
    // ------------------------------------------------------------------

    [Fact]
    public void FreshQueueIsEmpty()
    {
        var queue = new PriorityQueue();
        AssertServes(queue);
        Assert.Empty(queue.ToArray());
        Assert.False(queue.Contains("anything"));
    }

    [Fact]
    public void DequeuingAnEmptyQueueThrows()
    {
        var queue = new PriorityQueue();
        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());
        Assert.Throws<InvalidOperationException>(() => queue.Peek());
        Assert.Throws<InvalidOperationException>(() => queue.PeekPriority());
    }

    [Fact]
    public void DequeuingAfterDrainingThrowsAgain()
    {
        var queue = QueueOf(("a", 1), ("b", 2));
        queue.Dequeue();
        queue.Dequeue();
        AssertServes(queue);

        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());
        Assert.Throws<InvalidOperationException>(() => queue.Peek());
    }

    // ------------------------------------------------------------------
    // Priority order
    // ------------------------------------------------------------------

    [Fact]
    public void TheSmallestPriorityIsServedFirst()
    {
        // Lower number = more urgent. Enqueued deliberately out of order so that no
        // arrangement of the array accidentally gives the right answer.
        var queue = QueueOf(("medium", 5), ("urgent", 1), ("low", 9), ("high", 2));

        Assert.Equal("urgent", queue.Peek());
        Assert.Equal(1, queue.PeekPriority());
        Assert.Equal(["urgent", "high", "medium", "low"], Drain(queue));
    }

    [Fact]
    public void PeekTracksTheMostUrgentAsItemsArrive()
    {
        var queue = new PriorityQueue();

        queue.Enqueue("five", 5);
        Assert.Equal("five", queue.Peek());
        Assert.Equal(5, queue.PeekPriority());

        queue.Enqueue("nine", 9);
        Assert.Equal("five", queue.Peek());
        Assert.Equal(5, queue.PeekPriority());

        queue.Enqueue("two", 2);
        Assert.Equal("two", queue.Peek());
        Assert.Equal(2, queue.PeekPriority());

        queue.Enqueue("seven", 7);
        Assert.Equal("two", queue.Peek());
        Assert.Equal(2, queue.PeekPriority());
    }

    [Fact]
    public void PeekDoesNotRemove()
    {
        var queue = QueueOf(("a", 3), ("b", 1), ("c", 2));

        Assert.Equal("b", queue.Peek());
        Assert.Equal("b", queue.Peek());
        Assert.Equal(1, queue.PeekPriority());
        Assert.Equal(1, queue.PeekPriority());

        AssertServes(queue, "b", "c", "a");
    }

    [Fact]
    public void PriorityBeatsArrivalOrder()
    {
        // The line separating this from chapter 4's queue. "last" arrives last and
        // leaves first, and the FIFO queue would have done the exact opposite.
        var queue = QueueOf(("first", 9), ("second", 8), ("last", 0));

        Assert.Equal("last", queue.Dequeue());
        Assert.Equal("second", queue.Dequeue());
        Assert.Equal("first", queue.Dequeue());
    }

    [Fact]
    public void NegativeAndExtremePrioritiesOrderNormally()
    {
        // No sentinel value is allowed to mean anything. If int.MinValue or 0 has
        // been pressed into service as "empty" or "unset", this is where it shows.
        var queue = QueueOf(
            ("zero", 0),
            ("min", int.MinValue),
            ("neg", -5),
            ("max", int.MaxValue),
            ("pos", 5));

        Assert.Equal(["min", "neg", "zero", "pos", "max"], Drain(queue));
    }

    [Fact]
    public void FarApartPrioritiesDoNotOverflowTheComparison()
    {
        // A Precedes written as `above.Priority - below.Priority < 0` is wrong on
        // exactly this pair: the subtraction overflows and reports int.MinValue as
        // the less urgent of the two. Comparing with < instead of subtracting is the
        // fix, and it costs nothing.
        var queue = QueueOf(("late", int.MaxValue), ("now", int.MinValue));

        Assert.Equal("now", queue.Peek());
        Assert.Equal(int.MinValue, queue.PeekPriority());
        Assert.Equal(["now", "late"], Drain(queue));
    }

    // ------------------------------------------------------------------
    // Stability -- the reason this class is not just a heap of pairs
    // ------------------------------------------------------------------

    [Fact]
    public void EqualPrioritiesComeOutInArrivalOrder()
    {
        // The headline case. Five items, one priority, so the priority comparison can
        // decide nothing at all and the arrival stamp has to decide everything.
        //
        // The payloads are enqueued in an order that is neither alphabetical nor its
        // reverse, so a tie-break that compares the strings instead of the stamps
        // gives a different -- and wrong -- answer here rather than an accidentally
        // correct one.
        var queue = QueueOf(("delta", 1), ("alpha", 1), ("echo", 1), ("bravo", 1), ("charlie", 1));

        Assert.Equal(["delta", "alpha", "echo", "bravo", "charlie"], Drain(queue));
    }

    [Fact]
    public void ArrivalOrderIsOnlyTheTieBreak()
    {
        // Stability must not become the primary rule. Interleave two priorities so
        // that the arrival order and the service order disagree in both directions,
        // and neither ordering alone produces this answer.
        var queue = QueueOf(
            ("a1", 1),
            ("b2", 2),
            ("c1", 1),
            ("d2", 2),
            ("e1", 1),
            ("f2", 2));

        Assert.Equal(["a1", "c1", "e1", "b2", "d2", "f2"], Drain(queue));
    }

    [Fact]
    public void StabilityHoldsAcrossGrowsAndInterleavedDequeues()
    {
        // Stability that only works while nothing else is happening is not stability.
        // This enqueues twenty items at the same priority, dequeues half of them
        // mid-flight -- which drags the last-enqueued entry to the root and sifts it
        // down through the others, the exact operation that scrambles an unstable
        // queue -- and then checks the remainder still comes out in arrival order.
        var queue = new PriorityQueue();
        for (int i = 0; i < 20; i++)
        {
            queue.Enqueue($"item{i:D2}", 3);
        }

        for (int i = 0; i < 10; i++)
        {
            Assert.Equal($"item{i:D2}", queue.Dequeue());
        }

        for (int i = 10; i < 20; i++)
        {
            Assert.Equal($"item{i:D2}", queue.Dequeue());
        }

        AssertServes(queue);
    }

    [Fact]
    public void ArrivalStampsAreNotReusedAfterDequeuing()
    {
        // If the stamp is derived from the current size, or reset when the queue
        // empties, two live entries can end up sharing one -- and a shared stamp is a
        // tie the comparison cannot break, which is the state this whole mechanism
        // exists to prevent. Drain the queue completely, refill it, and the newcomers
        // must still sort after nothing and among themselves in arrival order.
        var queue = QueueOf(("old1", 1), ("old2", 1), ("old3", 1));
        Drain(queue);

        queue.Enqueue("new1", 1);
        queue.Enqueue("new2", 1);
        queue.Enqueue("new3", 1);

        Assert.Equal(["new1", "new2", "new3"], Drain(queue));
    }

    [Fact]
    public void ClearDoesNotDisturbStability()
    {
        // Same idea reached through Clear rather than through draining. Whether the
        // stamp counter is reset here is a free choice -- the queue is empty, so
        // nothing can collide -- but whatever the choice is, the items enqueued next
        // must still be ordered among themselves.
        var queue = QueueOf(("x", 1), ("y", 1), ("z", 1));
        queue.Clear();

        queue.Enqueue("p", 2);
        queue.Enqueue("q", 2);
        queue.Enqueue("r", 1);

        Assert.Equal(["r", "p", "q"], Drain(queue));
    }

    [Fact]
    public void DuplicatePayloadsAreSeparateItems()
    {
        // The queue is not a set and does not deduplicate. Three "retry" items at
        // three priorities are three items, and they come out most urgent first.
        var queue = QueueOf(("retry", 5), ("retry", 1), ("retry", 3));

        Assert.Equal(3, queue.Count);
        Assert.Equal(1, queue.PeekPriority());
        Assert.Equal(["retry", "retry", "retry"], Drain(queue));
    }

    // ------------------------------------------------------------------
    // Dequeue, drain, refill
    // ------------------------------------------------------------------

    [Fact]
    public void DequeuingToEmptyThenRefillingRebuildsTheQueue()
    {
        // Same shape as the heap's version, and the same underlying bug: sifting
        // before shrinking reinstates the entry just handed out.
        var queue = QueueOf(("a", 1), ("b", 2), ("c", 3));
        Assert.Equal(["a", "b", "c"], Drain(queue));
        AssertServes(queue);
        Assert.False(queue.Contains("a"));

        queue.Enqueue("d", 4);
        AssertServes(queue, "d");

        queue.Enqueue("e", 1);
        AssertServes(queue, "e", "d");
        Assert.Equal(["e", "d"], Drain(queue));
    }

    [Fact]
    public void DrainingAndRefillingRepeatedlyStaysCorrect()
    {
        var queue = new PriorityQueue();

        for (int round = 1; round <= 8; round++)
        {
            for (int i = 0; i < round; i++)
            {
                // Priorities descend as items arrive, so every single enqueue in the
                // round becomes the new head and SiftUp travels the full height.
                queue.Enqueue($"r{round}i{i}", round * 100 - i);
            }

            Assert.Equal(round, queue.Count);
            Assert.Equal($"r{round}i{round - 1}", queue.Peek());

            for (int i = round - 1; i >= 0; i--)
            {
                Assert.Equal($"r{round}i{i}", queue.Dequeue());
            }

            AssertServes(queue);
        }
    }

    // ------------------------------------------------------------------
    // ToArray
    // ------------------------------------------------------------------

    [Fact]
    public void ToArrayIsInDequeueOrder()
    {
        // Unlike BinaryHeap.ToArray, which reports level order, this one promises the
        // order items will actually be served -- tie-break included. Reporting the
        // raw array here would pass the multiset half of this assertion and fail the
        // ordering half.
        var queue = QueueOf(("c", 3), ("a", 1), ("d", 4), ("b", 2));

        Assert.Equal(["a", "b", "c", "d"], queue.ToArray());
    }

    [Fact]
    public void ToArrayDoesNotConsumeOrRearrangeTheQueue()
    {
        // The obvious implementation -- drain into a list -- empties the queue. The
        // next obvious one sorts the live array in place, which happens to leave a
        // valid heap and so passes everything except being called twice on a queue
        // that is still being used.
        var queue = QueueOf(("c", 3), ("a", 1), ("b", 2));

        Assert.Equal(["a", "b", "c"], queue.ToArray());
        Assert.Equal(3, queue.Count);
        Assert.Equal(["a", "b", "c"], queue.ToArray());

        queue.Enqueue("aa", 0);
        Assert.Equal(["aa", "a", "b", "c"], queue.ToArray());
        Assert.Equal(["aa", "a", "b", "c"], Drain(queue));
    }

    [Fact]
    public void ToArrayShowsTheArrivalTieBreak()
    {
        var queue = QueueOf(("second", 1), ("first", 1), ("third", 1));
        Assert.Equal(["second", "first", "third"], queue.ToArray());
    }

    [Fact]
    public void ToArrayIgnoresTheSlackAboveCount()
    {
        var queue = new PriorityQueue();
        for (int i = 0; i < 10; i++)
        {
            queue.Enqueue($"item{i}", i);
        }

        for (int i = 0; i < 6; i++)
        {
            queue.Dequeue();
        }

        Assert.Equal(4, queue.Count);
        Assert.Equal(["item6", "item7", "item8", "item9"], queue.ToArray());
    }

    // ------------------------------------------------------------------
    // Contains and Clear
    // ------------------------------------------------------------------

    [Fact]
    public void ContainsFindsPayloadsAnywhereInTheQueue()
    {
        var queue = QueueOf(("a", 5), ("b", 1), ("c", 9), ("d", 3), ("e", 7));

        Assert.True(queue.Contains("a"));
        Assert.True(queue.Contains("b"));
        Assert.True(queue.Contains("c"));
        Assert.True(queue.Contains("d"));
        Assert.True(queue.Contains("e"));
        Assert.False(queue.Contains("f"));
        Assert.False(new PriorityQueue().Contains("a"));
    }

    [Fact]
    public void ContainsComparesContentsNotReferences()
    {
        // string.Concat produces a genuinely distinct object with the same contents,
        // which reference equality would miss. C#'s == on string compares contents,
        // so the straightforward implementation is already right -- this case is here
        // so that a hand-rolled ReferenceEquals or object.Equals detour gets caught.
        var queue = new PriorityQueue();
        queue.Enqueue("deploy-service", 1);

        string built = string.Concat("deploy", "-", "service");
        Assert.False(ReferenceEquals("deploy-service", built));
        Assert.True(queue.Contains(built));
    }

    [Fact]
    public void DequeuedPayloadsAreGone()
    {
        var queue = QueueOf(("a", 1), ("b", 2), ("c", 3));
        queue.Dequeue();

        Assert.False(queue.Contains("a"));
        Assert.True(queue.Contains("b"));
        AssertServes(queue, "b", "c");
    }

    [Fact]
    public void ClearEmptiesAndTheQueueIsReusable()
    {
        var queue = QueueOf(("a", 1), ("b", 2), ("c", 3));

        queue.Clear();
        AssertServes(queue);
        Assert.False(queue.Contains("b"));
        Assert.Throws<InvalidOperationException>(() => queue.Dequeue());

        queue.Enqueue("d", 2);
        queue.Enqueue("e", 1);
        AssertServes(queue, "e", "d");
        Assert.Equal("e", queue.Dequeue());
    }

    [Fact]
    public void ClearOnAnEmptyQueueIsHarmless()
    {
        var queue = new PriorityQueue();
        queue.Clear();
        AssertServes(queue);
    }

    // ------------------------------------------------------------------
    // Capacity
    // ------------------------------------------------------------------

    [Fact]
    public void CapacityDoublesOnDemand()
    {
        var queue = new PriorityQueue();
        Assert.Equal(0, queue.Capacity);

        queue.Enqueue("a", 1);
        Assert.Equal(1, queue.Capacity);

        queue.Enqueue("b", 2);
        Assert.Equal(2, queue.Capacity);

        queue.Enqueue("c", 3);
        Assert.Equal(4, queue.Capacity);

        queue.Enqueue("d", 4);
        Assert.Equal(4, queue.Capacity);

        queue.Enqueue("e", 5);
        Assert.Equal(8, queue.Capacity);

        AssertServes(queue, "a", "b", "c", "d", "e");
    }

    // ------------------------------------------------------------------
    // Volume
    // ------------------------------------------------------------------

    [Fact]
    public void BulkEnqueueThenDrainComesOutInPriorityOrder()
    {
        // Ten thousand items with pseudo-shuffled priorities. Also a check that
        // nothing is accidentally quadratic: at O(n) per enqueue this takes fifty
        // million comparisons instead of a hundred and thirty thousand.
        const int n = 10_000;
        var queue = new PriorityQueue();

        for (int i = 0; i < n; i++)
        {
            queue.Enqueue($"task{i}", (i * 7919) % n);
        }

        Assert.Equal(n, queue.Count);

        int previous = int.MinValue;
        for (int i = 0; i < n; i++)
        {
            int priority = queue.PeekPriority();
            Assert.True(priority >= previous, $"priority {priority} came after {previous}");
            previous = priority;
            queue.Dequeue();
        }

        AssertServes(queue);
    }

    [Fact]
    public void StabilityHoldsAtVolume()
    {
        // Five thousand items across ten priorities, so each priority band holds five
        // hundred items whose only distinguishing feature is when they arrived. An
        // unstable queue scrambles the bands and fails within the first few hundred.
        const int n = 5000;
        var queue = new PriorityQueue();

        for (int i = 0; i < n; i++)
        {
            queue.Enqueue($"item{i:D5}", i % 10);
        }

        string previous = string.Empty;
        int previousPriority = -1;

        for (int i = 0; i < n; i++)
        {
            int priority = queue.PeekPriority();
            string value = queue.Dequeue();

            if (priority == previousPriority)
            {
                // Within a band, the payload names increase, because they were
                // generated in arrival order and arrival order is the tie-break.
                Assert.True(
                    string.CompareOrdinal(previous, value) < 0,
                    $"{value} was served after {previous} at priority {priority}");
            }
            else
            {
                Assert.True(priority > previousPriority);
            }

            previous = value;
            previousPriority = priority;
        }

        AssertServes(queue);
    }

    // ------------------------------------------------------------------
    // Mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void MixedTrafficMatchesAReferenceModel()
    {
        // The most useful test in the file: 2000 pseudo-random operations against a
        // model that keeps the same (priority, arrival, payload) triples in a plain
        // list and answers every question by sorting. Any disagreement about urgency,
        // any mishandled tie, any sift that loses an entry, surfaces here in a case
        // nobody thought to write by hand. The seed is fixed, so a failure is
        // reproducible.
        //
        // The priority range is deliberately tiny (0..4) so that ties are the common
        // case rather than the exception -- which is the opposite of how a careless
        // test would be written, and the reason this one is worth having.
        var random = new Random(20260828);
        var queue = new PriorityQueue();
        var model = new List<(int Priority, int Arrival, string Value)>();
        int arrivals = 0;

        for (int step = 0; step < 2000; step++)
        {
            switch (random.Next(6))
            {
                case 0:
                case 1:
                case 2:
                    int priority = random.Next(5);
                    string value = $"v{arrivals}";
                    queue.Enqueue(value, priority);
                    model.Add((priority, arrivals, value));
                    arrivals++;
                    break;

                case 3 when model.Count > 0:
                    (int, int, string) next = Head(model);
                    Assert.Equal(next.Item3, queue.Dequeue());
                    model.Remove(next);
                    break;

                case 4 when model.Count > 0:
                    Assert.Equal(Head(model).Value, queue.Peek());
                    Assert.Equal(Head(model).Priority, queue.PeekPriority());
                    break;

                case 5 when model.Count > 40:
                    queue.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, queue.Count);
        }

        AssertServes(queue, InServiceOrder(model));
        Assert.Equal(InServiceOrder(model), Drain(queue));
    }

    /// <summary>The model's most urgent entry: lowest priority, earliest arrival.</summary>
    private static (int Priority, int Arrival, string Value) Head(
        List<(int Priority, int Arrival, string Value)> model)
    {
        (int Priority, int Arrival, string Value) best = model[0];
        foreach ((int Priority, int Arrival, string Value) entry in model)
        {
            if (entry.Priority < best.Priority ||
                (entry.Priority == best.Priority && entry.Arrival < best.Arrival))
            {
                best = entry;
            }
        }

        return best;
    }

    private static string[] InServiceOrder(List<(int Priority, int Arrival, string Value)> model)
    {
        var sorted = new List<(int Priority, int Arrival, string Value)>(model);
        sorted.Sort((left, right) =>
            left.Priority != right.Priority
                ? left.Priority.CompareTo(right.Priority)
                : left.Arrival.CompareTo(right.Arrival));

        return sorted.ConvertAll(entry => entry.Value).ToArray();
    }
}
