using Dsa.LinkedLists;

namespace Dsa.Tests.LinkedLists;

/// <summary>
/// Every behaviour both lists must share, written once. SinglyLinkedListTests and
/// DoublyLinkedListTests each close the type parameter, and xunit discovers the
/// inherited [Fact]s separately for each -- so one edit here retests both lists.
///
/// The hook that makes this pull its weight is AssertMatches: DoublyLinkedListTests
/// overrides it to also walk the chain backwards, which means every case below
/// silently checks the Prev pointers too, without a single duplicated test.
/// </summary>
public abstract class LinkedListContractTests<TList> where TList : ILinkedList, new()
{
    /// <summary>A list holding <paramref name="values"/>, built with PushBack.</summary>
    protected static TList ListOf(params int[] values)
    {
        var list = new TList();
        foreach (int value in values)
        {
            list.PushBack(value);
        }

        return list;
    }

    /// <summary>
    /// Asserts the list holds exactly <paramref name="expected"/>, checked through
    /// every read path there is: Count, IsEmpty, ToArray, the indexer, First/Last.
    /// Overridden by the doubly linked tests to check the backward chain as well.
    /// </summary>
    protected virtual void AssertMatches(TList list, params int[] expected)
    {
        Assert.Equal(expected.Length, list.Count);
        Assert.Equal(expected.Length == 0, list.IsEmpty);
        Assert.Equal(expected, list.ToArray());

        for (int i = 0; i < expected.Length; i++)
        {
            Assert.Equal(expected[i], list[i]);
        }

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => list.First);
            Assert.Throws<InvalidOperationException>(() => list.Last);
        }
        else
        {
            Assert.Equal(expected[0], list.First);
            Assert.Equal(expected[^1], list.Last);
        }

        // Reading one past either end is always wrong, whatever the length.
        Assert.Throws<ArgumentOutOfRangeException>(() => list[-1]);
        Assert.Throws<ArgumentOutOfRangeException>(() => list[expected.Length]);
    }

    // ------------------------------------------------------------------
    // Empty list
    // ------------------------------------------------------------------

    [Fact]
    public void FreshListIsEmpty()
    {
        var list = new TList();
        AssertMatches(list);
        Assert.Empty(list.ToArray());
        Assert.Equal(-1, list.IndexOf(1));
        Assert.False(list.Contains(1));
    }

    [Fact]
    public void PoppingAnEmptyListThrows()
    {
        var list = new TList();
        Assert.Throws<InvalidOperationException>(() => list.PopFront());
        Assert.Throws<InvalidOperationException>(() => list.PopBack());

        // And still after it has been filled and drained -- the pointers have to end
        // up back exactly where they started, not merely near enough.
        list.PushBack(1);
        list.PopBack();
        Assert.Throws<InvalidOperationException>(() => list.PopFront());
        Assert.Throws<InvalidOperationException>(() => list.PopBack());
        AssertMatches(list);
    }

    [Fact]
    public void RemovingFromAnEmptyListThrows()
    {
        var list = new TList();
        Assert.Throws<ArgumentOutOfRangeException>(() => list.RemoveAt(0));
        Assert.False(list.Remove(7));
    }

    // ------------------------------------------------------------------
    // Adding
    // ------------------------------------------------------------------

    [Fact]
    public void PushBackAppends()
    {
        var list = new TList();

        list.PushBack(10);
        AssertMatches(list, 10);

        list.PushBack(20);
        AssertMatches(list, 10, 20);

        list.PushBack(30);
        AssertMatches(list, 10, 20, 30);
    }

    [Fact]
    public void PushFrontPrepends()
    {
        var list = new TList();

        list.PushFront(10);
        AssertMatches(list, 10);

        list.PushFront(20);
        AssertMatches(list, 20, 10);

        list.PushFront(30);
        AssertMatches(list, 30, 20, 10);
    }

    [Fact]
    public void PushFrontAndPushBackInterleave()
    {
        var list = new TList();
        list.PushBack(1);
        list.PushFront(0);
        list.PushBack(2);
        list.PushFront(-1);

        AssertMatches(list, -1, 0, 1, 2);
    }

    [Fact]
    public void InsertAtPlacesTheValueAtThatIndex()
    {
        var list = ListOf(10, 30);

        list.InsertAt(1, 20); // middle
        AssertMatches(list, 10, 20, 30);

        list.InsertAt(0, 0); // head
        AssertMatches(list, 0, 10, 20, 30);

        list.InsertAt(list.Count, 40); // append -- index == Count is legal
        AssertMatches(list, 0, 10, 20, 30, 40);
    }

    [Fact]
    public void InsertAtIntoAnEmptyListIsAllowedAtZeroOnly()
    {
        var list = new TList();
        Assert.Throws<ArgumentOutOfRangeException>(() => list.InsertAt(1, 5));

        list.InsertAt(0, 5);
        AssertMatches(list, 5);
    }

    [Fact]
    public void InsertAtRejectsIndexesOutsideZeroToCount()
    {
        var list = ListOf(1, 2, 3);
        Assert.Throws<ArgumentOutOfRangeException>(() => list.InsertAt(-1, 9));
        Assert.Throws<ArgumentOutOfRangeException>(() => list.InsertAt(4, 9));
        Assert.Throws<ArgumentOutOfRangeException>(() => list.InsertAt(99, 9));
        AssertMatches(list, 1, 2, 3);
    }

    [Fact]
    public void AppendingAfterInsertingAtTheEndStillWorks()
    {
        // Catches an InsertAt that splices correctly but forgets to move Tail: the
        // list reads fine, then the next PushBack lands in the wrong place.
        var list = ListOf(1, 2);
        list.InsertAt(2, 3);
        list.PushBack(4);
        AssertMatches(list, 1, 2, 3, 4);
    }

    // ------------------------------------------------------------------
    // Reading and writing by index
    // ------------------------------------------------------------------

    [Fact]
    public void IndexerWritesThrough()
    {
        var list = ListOf(1, 2, 3);

        list[0] = 10;
        list[2] = 30;

        AssertMatches(list, 10, 2, 30);
    }

    [Fact]
    public void IndexerRejectsOutOfRange()
    {
        var list = ListOf(1, 2, 3);
        Assert.Throws<ArgumentOutOfRangeException>(() => list[-1]);
        Assert.Throws<ArgumentOutOfRangeException>(() => list[3]);
        Assert.Throws<ArgumentOutOfRangeException>(() => list[99]);
        Assert.Throws<ArgumentOutOfRangeException>(() => list[3] = 0);
    }

    // ------------------------------------------------------------------
    // Removing
    // ------------------------------------------------------------------

    [Fact]
    public void PopFrontReturnsAndRemovesTheHead()
    {
        var list = ListOf(1, 2, 3);

        Assert.Equal(1, list.PopFront());
        AssertMatches(list, 2, 3);

        Assert.Equal(2, list.PopFront());
        Assert.Equal(3, list.PopFront());
        AssertMatches(list);
    }

    [Fact]
    public void PopBackReturnsAndRemovesTheTail()
    {
        var list = ListOf(1, 2, 3);

        Assert.Equal(3, list.PopBack());
        AssertMatches(list, 1, 2);

        Assert.Equal(2, list.PopBack());
        Assert.Equal(1, list.PopBack());
        AssertMatches(list);
    }

    [Fact]
    public void PushingAfterDrainingRebuildsTheList()
    {
        // The head/tail pointers have to survive a round trip through empty. A list
        // that reports Count 0 but still holds a stale Tail appends into the void.
        var list = ListOf(1, 2, 3);
        list.PopBack();
        list.PopFront();
        list.PopBack();
        AssertMatches(list);

        list.PushBack(9);
        AssertMatches(list, 9);

        list.PushFront(8);
        AssertMatches(list, 8, 9);
    }

    [Fact]
    public void RemoveAtHandlesHeadMiddleAndTail()
    {
        var list = ListOf(1, 2, 3, 4, 5);

        Assert.Equal(3, list.RemoveAt(2)); // middle
        AssertMatches(list, 1, 2, 4, 5);

        Assert.Equal(1, list.RemoveAt(0)); // head
        AssertMatches(list, 2, 4, 5);

        Assert.Equal(5, list.RemoveAt(list.Count - 1)); // tail
        AssertMatches(list, 2, 4);
    }

    [Fact]
    public void RemoveAtRejectsOutOfRange()
    {
        var list = ListOf(1, 2, 3);
        Assert.Throws<ArgumentOutOfRangeException>(() => list.RemoveAt(-1));
        Assert.Throws<ArgumentOutOfRangeException>(() => list.RemoveAt(3));
        Assert.Throws<ArgumentOutOfRangeException>(() => list.RemoveAt(99));
        AssertMatches(list, 1, 2, 3);
    }

    [Fact]
    public void AppendingAfterRemovingTheTailStillWorks()
    {
        var list = ListOf(1, 2, 3);
        list.RemoveAt(2);
        list.PushBack(4);
        AssertMatches(list, 1, 2, 4);
    }

    [Fact]
    public void RemoveByValueDropsTheFirstMatchOnly()
    {
        var list = ListOf(1, 2, 3, 2, 1);

        Assert.True(list.Remove(2));
        AssertMatches(list, 1, 3, 2, 1);

        Assert.True(list.Remove(1));
        AssertMatches(list, 3, 2, 1);
    }

    [Fact]
    public void RemoveByValueReportsMissingValues()
    {
        var list = ListOf(1, 2, 3);
        Assert.False(list.Remove(99));
        AssertMatches(list, 1, 2, 3);
    }

    [Fact]
    public void RemoveByValueHandlesTheOnlyElement()
    {
        var list = ListOf(7);
        Assert.True(list.Remove(7));
        AssertMatches(list);

        list.PushBack(8);
        AssertMatches(list, 8);
    }

    // ------------------------------------------------------------------
    // Searching
    // ------------------------------------------------------------------

    [Fact]
    public void IndexOfFindsTheFirstOccurrence()
    {
        var list = ListOf(10, 20, 30, 20);

        Assert.Equal(0, list.IndexOf(10));
        Assert.Equal(1, list.IndexOf(20));
        Assert.Equal(2, list.IndexOf(30));
        Assert.Equal(-1, list.IndexOf(99));
    }

    [Fact]
    public void ContainsAgreesWithIndexOf()
    {
        var list = ListOf(10, 20, 30);

        Assert.True(list.Contains(10));
        Assert.True(list.Contains(30));
        Assert.False(list.Contains(0));
        Assert.False(new TList().Contains(0));
    }

    // ------------------------------------------------------------------
    // Clear
    // ------------------------------------------------------------------

    [Fact]
    public void ClearEmptiesAndTheListIsReusable()
    {
        var list = ListOf(1, 2, 3);

        list.Clear();
        AssertMatches(list);
        Assert.Equal(-1, list.IndexOf(1));

        list.PushBack(4);
        list.PushFront(3);
        AssertMatches(list, 3, 4);
    }

    [Fact]
    public void ClearOnAnEmptyListIsHarmless()
    {
        var list = new TList();
        list.Clear();
        AssertMatches(list);
    }

    // ------------------------------------------------------------------
    // Reverse
    // ------------------------------------------------------------------

    [Fact]
    public void ReverseFlipsTheOrder()
    {
        var list = ListOf(1, 2, 3, 4, 5);
        list.Reverse();
        AssertMatches(list, 5, 4, 3, 2, 1);
    }

    [Fact]
    public void ReverseHandlesEmptyAndSingleElementLists()
    {
        var empty = new TList();
        empty.Reverse();
        AssertMatches(empty);

        var one = ListOf(42);
        one.Reverse();
        AssertMatches(one, 42);

        var two = ListOf(1, 2);
        two.Reverse();
        AssertMatches(two, 2, 1);
    }

    [Fact]
    public void ReverseTwiceRestoresTheOriginal()
    {
        var list = ListOf(1, 2, 3, 4);
        list.Reverse();
        list.Reverse();
        AssertMatches(list, 1, 2, 3, 4);
    }

    [Fact]
    public void PushingAfterReverseUsesTheNewEnds()
    {
        // Reverse has to swap Head and Tail, not just flip the pointers between
        // them. If it forgets, this is where it shows up.
        var list = ListOf(1, 2, 3);
        list.Reverse();

        list.PushBack(0);
        list.PushFront(4);
        AssertMatches(list, 4, 3, 2, 1, 0);

        Assert.Equal(4, list.PopFront());
        Assert.Equal(0, list.PopBack());
        AssertMatches(list, 3, 2, 1);
    }

    // ------------------------------------------------------------------
    // Volume and mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void BulkPushBackKeepsOrder()
    {
        var list = new TList();
        for (int i = 0; i < 1000; i++)
        {
            list.PushBack(i);
        }

        Assert.Equal(1000, list.Count);
        Assert.Equal(0, list.First);
        Assert.Equal(999, list.Last);

        int[] values = list.ToArray();
        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(i, values[i]);
        }
    }

    [Fact]
    public void BulkPushFrontReversesTheInput()
    {
        var list = new TList();
        for (int i = 0; i < 1000; i++)
        {
            list.PushFront(i);
        }

        int[] values = list.ToArray();
        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(999 - i, values[i]);
        }

        for (int i = 999; i >= 0; i--)
        {
            Assert.Equal(i, list.PopFront());
        }

        AssertMatches(list);
    }

    [Fact]
    public void MixedTrafficMatchesAReferenceList()
    {
        // The single most useful test in the file: 2000 pseudo-random operations run
        // against System.Collections.Generic.List<int> in lockstep. Any disagreement
        // about ordering, indexing, or the head/tail pointers surfaces here, in a
        // case no one thought to write by hand. The seed is fixed, so a failure is
        // reproducible.
        var random = new Random(20260824);
        var list = new TList();
        var model = new List<int>();

        for (int step = 0; step < 2000; step++)
        {
            switch (random.Next(8))
            {
                case 0:
                    int front = random.Next(100);
                    list.PushFront(front);
                    model.Insert(0, front);
                    break;

                case 1:
                    int back = random.Next(100);
                    list.PushBack(back);
                    model.Add(back);
                    break;

                case 2 when model.Count > 0:
                    Assert.Equal(model[0], list.PopFront());
                    model.RemoveAt(0);
                    break;

                case 3 when model.Count > 0:
                    Assert.Equal(model[^1], list.PopBack());
                    model.RemoveAt(model.Count - 1);
                    break;

                case 4:
                    int at = random.Next(model.Count + 1);
                    int value = random.Next(100);
                    list.InsertAt(at, value);
                    model.Insert(at, value);
                    break;

                case 5 when model.Count > 0:
                    int removeAt = random.Next(model.Count);
                    Assert.Equal(model[removeAt], list.RemoveAt(removeAt));
                    model.RemoveAt(removeAt);
                    break;

                case 6:
                    int target = random.Next(100);
                    Assert.Equal(model.IndexOf(target), list.IndexOf(target));
                    Assert.Equal(model.Remove(target), list.Remove(target));
                    break;

                case 7:
                    list.Reverse();
                    model.Reverse();
                    break;
            }

            Assert.Equal(model.Count, list.Count);
        }

        AssertMatches(list, model.ToArray());
    }
}
