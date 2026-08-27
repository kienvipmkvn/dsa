using Dsa.Queues;

namespace Dsa.Tests.Queues;

/// <summary>
/// Runs the whole shared contract against Deque -- a deque really is a queue with
/// two extra operations, so every [Fact] in QueueContractTests applies unchanged --
/// with AssertMatches strengthened to drive the other two ends as well.
///
/// <para>
/// That one override is what makes every inherited case -- the interleaved
/// enqueues, the drain-and-refill rounds, the 2000-step random run -- also prove
/// that PopBack finds the right slot and that PushFront wraps the head backwards
/// correctly. Those are the two pieces of arithmetic no queue test can reach, and
/// they are wrong in opposite directions, so testing them only in dedicated cases
/// tests them only at the head positions those cases happen to produce.
/// </para>
/// </summary>
public class DequeTests : QueueContractTests<Deque>
{
    protected override void AssertMatches(Deque deque, params int[] expected)
    {
        base.AssertMatches(deque, expected);

        if (expected.Length == 0)
        {
            // All four removals have to agree that there is nothing there.
            Assert.Throws<InvalidOperationException>(() => deque.PeekFront());
            Assert.Throws<InvalidOperationException>(() => deque.PeekBack());
            Assert.Throws<InvalidOperationException>(() => deque.PopFront());
            Assert.Throws<InvalidOperationException>(() => deque.PopBack());
            return;
        }

        Assert.Equal(expected[0], deque.PeekFront());
        Assert.Equal(expected[^1], deque.PeekBack());

        // Take the back element off and put it straight back. The net effect is
        // nothing, so the assertion afterwards is that the deque is untouched -- but
        // getting there ran the back-index arithmetic twice, at whatever head
        // position and wrap state the calling test happened to produce.
        Assert.Equal(expected[^1], deque.PopBack());
        deque.PushBack(expected[^1]);
        base.AssertMatches(deque, expected);

        // The same at the front, which moves the head backwards and is the only
        // operation in the chapter that does.
        Assert.Equal(expected[0], deque.PopFront());
        deque.PushFront(expected[0]);
        base.AssertMatches(deque, expected);
    }

    // ------------------------------------------------------------------
    // The two new ends
    // ------------------------------------------------------------------

    [Fact]
    public void PushFrontAddsAtTheOppositeEndFromPushBack()
    {
        var deque = new Deque();

        deque.PushBack(2);
        AssertMatches(deque, 2);

        deque.PushBack(3);
        AssertMatches(deque, 2, 3);

        deque.PushFront(1);
        AssertMatches(deque, 1, 2, 3);

        deque.PushFront(0);
        AssertMatches(deque, 0, 1, 2, 3);

        Assert.Equal(0, deque.PeekFront());
        Assert.Equal(3, deque.PeekBack());
    }

    [Fact]
    public void PushFrontWrapsTheHeadPastZero()
    {
        // The head is at slot 0 with room to spare, and the element has to go
        // *before* it -- which means the last slot in the buffer. An implementation
        // that writes _head - 1 without the wrap throws an IndexOutOfRangeException
        // here; one that wraps the wrong way overwrites the back element.
        var deque = new Deque();
        deque.PushBack(1);
        deque.PushBack(2);
        deque.PushBack(3);
        Assert.Equal(4, deque.Capacity); // head 0, size 3, one slot spare at the end

        deque.PushFront(0);

        Assert.Equal(4, deque.Capacity); // it fit -- no grow, so the wrap really happened
        AssertMatches(deque, 0, 1, 2, 3);
    }

    [Fact]
    public void PopBackRemovesFromTheBack()
    {
        var deque = new Deque();
        deque.PushBack(1);
        deque.PushBack(2);
        deque.PushBack(3);

        Assert.Equal(3, deque.PopBack());
        AssertMatches(deque, 1, 2);

        Assert.Equal(2, deque.PopBack());
        AssertMatches(deque, 1);

        Assert.Equal(1, deque.PopBack());
        AssertMatches(deque);
    }

    [Fact]
    public void PopBackAndPopFrontMeetInTheMiddle()
    {
        // Removing from both ends at once, which nothing else in the suite does. An
        // implementation that lets the two ends cross -- because PopBack forgot to
        // decrement the size, say -- ends up reading slots that are not part of the
        // run any more, and the last assertion catches it.
        var deque = new Deque();
        for (int i = 1; i <= 6; i++)
        {
            deque.PushBack(i);
        }

        Assert.Equal(1, deque.PopFront());
        Assert.Equal(6, deque.PopBack());
        AssertMatches(deque, 2, 3, 4, 5);

        Assert.Equal(2, deque.PopFront());
        Assert.Equal(5, deque.PopBack());
        AssertMatches(deque, 3, 4);

        Assert.Equal(3, deque.PopFront());
        Assert.Equal(4, deque.PopBack());
        AssertMatches(deque);
    }

    // ------------------------------------------------------------------
    // The two structures a deque contains
    // ------------------------------------------------------------------

    [Fact]
    public void PushBackAndPopBackMakeAStack()
    {
        // Use one end for both operations and the deque is a stack -- which is not a
        // trick, it is why std::stack is an adaptor over a double-ended container
        // rather than a class of its own.
        var deque = new Deque();
        for (int i = 1; i <= 100; i++)
        {
            deque.PushBack(i);
        }

        for (int i = 100; i >= 1; i--)
        {
            Assert.Equal(i, deque.PeekBack());
            Assert.Equal(i, deque.PopBack());
        }

        AssertMatches(deque);
    }

    [Fact]
    public void PushFrontAndPopBackAlsoMakeAQueue()
    {
        // The mirror image of Enqueue/Dequeue: add at the front, remove at the back,
        // and it is still first in, first out -- running the ring the other way
        // round. Everything that can be off by one gets the opposite sign here.
        var deque = new Deque();
        for (int i = 1; i <= 100; i++)
        {
            deque.PushFront(i);
        }

        Assert.Equal(100, deque.PeekFront());
        Assert.Equal(1, deque.PeekBack());

        for (int i = 1; i <= 100; i++)
        {
            Assert.Equal(i, deque.PopBack());
        }

        AssertMatches(deque);
    }

    [Fact]
    public void TheQueueOperationsAreTheAdaptor()
    {
        // Enqueue/Dequeue/Peek are one-line delegations, and this is the test that
        // says which line each one delegates to. Getting Dequeue pointed at PopBack
        // would turn the deque into a stack and quietly break the entire inherited
        // suite; here it breaks one obvious assertion.
        var deque = new Deque();
        deque.Enqueue(1);
        deque.Enqueue(2);

        Assert.Equal(1, deque.Peek());
        Assert.Equal(deque.PeekFront(), deque.Peek());
        Assert.Equal(2, deque.PeekBack());

        deque.PushFront(0);
        Assert.Equal(0, deque.Peek()); // Peek follows the front wherever it goes

        Assert.Equal(0, deque.Dequeue());
        Assert.Equal(1, deque.Dequeue());
        AssertMatches(deque, 2);
    }

    // ------------------------------------------------------------------
    // Capacity, wrapping and growth
    // ------------------------------------------------------------------

    [Fact]
    public void CapacityDoublesWhicheverEndIsPushed()
    {
        var deque = new Deque();
        Assert.Equal(0, deque.Capacity);

        deque.PushFront(1);
        Assert.Equal(1, deque.Capacity);

        deque.PushBack(2);
        Assert.Equal(2, deque.Capacity);

        deque.PushFront(0);
        Assert.Equal(4, deque.Capacity);

        deque.PushBack(3);
        Assert.Equal(4, deque.Capacity);

        deque.PushFront(-1);
        Assert.Equal(8, deque.Capacity);

        AssertMatches(deque, -1, 0, 1, 2, 3);
    }

    [Fact]
    public void GrowingFromAPushFrontKeepsTheOrder()
    {
        // A deque reaches the wrapped-grow case far sooner than a queue does: the
        // second PushFront into a fresh deque already has the run split across the
        // end of the buffer. Every one of these pushes grows from a wrapped state,
        // so a Grow that copies slot for slot fails on the third element rather than
        // needing a carefully constructed setup.
        var deque = new Deque();
        for (int i = 20; i >= 1; i--)
        {
            deque.PushFront(i);
            Assert.Equal(i, deque.PeekFront());
            Assert.Equal(20, deque.PeekBack());
        }

        AssertMatches(deque, Enumerable.Range(1, 20).ToArray());
    }

    [Fact]
    public void SteadyStateTrafficAtBothEndsNeverGrowsTheBuffer()
    {
        // The circular promise again, driven from the ends a queue cannot reach. Four
        // elements go round and round the ring in the other direction -- PushFront
        // walking the head backwards through slot 0 thousands of times -- and the
        // buffer allocated at the start is the buffer still in use at the end.
        var deque = new Deque();
        for (int i = 0; i < 4; i++)
        {
            deque.PushFront(i);
        }

        int settled = deque.Capacity;
        Assert.Equal(4, settled);

        for (int i = 4; i < 50_000; i++)
        {
            Assert.Equal(i - 4, deque.PopBack());
            deque.PushFront(i);
            Assert.Equal(4, deque.Count);
        }

        Assert.Equal(settled, deque.Capacity);
        Assert.Equal([49_999, 49_998, 49_997, 49_996], deque.ToArray());
    }

    [Fact]
    public void MixedEndTrafficMatchesAReferenceList()
    {
        // The deque equivalent of the shared mixed-traffic test, and the strongest
        // case in the chapter: 5000 pseudo-random operations across all four ends,
        // checked against a List<int> after every one. The model is deliberately the
        // slow-but-obviously-correct structure -- Insert(0) and RemoveAt(0) are the
        // O(n) operations this whole chapter exists to avoid -- because being
        // obviously correct is the only property a model needs.
        //
        // The seed is fixed, so a failure is reproducible. Pushes outnumber pops so
        // the deque spends its time at a real depth, and the value range is narrow so
        // duplicates come up constantly.
        var random = new Random(20260826);
        var deque = new Deque();
        var model = new List<int>();

        for (int step = 0; step < 5000; step++)
        {
            switch (random.Next(8))
            {
                case 0:
                case 1:
                case 2:
                    int back = random.Next(20);
                    deque.PushBack(back);
                    model.Add(back);
                    break;

                case 3:
                case 4:
                    int front = random.Next(20);
                    deque.PushFront(front);
                    model.Insert(0, front);
                    break;

                case 5 when model.Count > 0:
                    Assert.Equal(model[0], deque.PopFront());
                    model.RemoveAt(0);
                    break;

                case 6 when model.Count > 0:
                    Assert.Equal(model[^1], deque.PopBack());
                    model.RemoveAt(model.Count - 1);
                    break;

                case 7 when model.Count > 60:
                    deque.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, deque.Count);

            if (model.Count > 0)
            {
                Assert.Equal(model[0], deque.PeekFront());
                Assert.Equal(model[^1], deque.PeekBack());
            }
        }

        AssertMatches(deque, model.ToArray());
    }
}
