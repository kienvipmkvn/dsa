using Dsa.LinkedLists;

namespace Dsa.Tests.LinkedLists;

/// <summary>
/// Runs the whole shared contract against DoublyLinkedList, with AssertMatches
/// strengthened to walk the chain backwards as well. That one override is what makes
/// every inherited case -- insert, remove, reverse, the 2000-step random run --
/// double as a check that the Prev pointers were maintained, which is the bug this
/// structure is prone to and the one a forwards-only test can never see.
/// </summary>
public class DoublyLinkedListTests : LinkedListContractTests<DoublyLinkedList>
{
    protected override void AssertMatches(DoublyLinkedList list, params int[] expected)
    {
        base.AssertMatches(list, expected);

        int[] backwards = new int[expected.Length];
        for (int i = 0; i < expected.Length; i++)
        {
            backwards[i] = expected[expected.Length - 1 - i];
        }

        Assert.Equal(backwards, list.ToArrayReversed());
    }

    [Fact]
    public void ToArrayReversedOnAnEmptyListIsEmpty()
    {
        Assert.Empty(new DoublyLinkedList().ToArrayReversed());
    }

    [Fact]
    public void BackwardChainSurvivesEveryKindOfMutation()
    {
        // AssertMatches already checks the backward walk, so this reads as a plain
        // sequence of edits -- each call is really two assertions.
        var list = new DoublyLinkedList();

        list.PushBack(2);
        AssertMatches(list, 2);

        list.PushFront(1);
        AssertMatches(list, 1, 2);

        list.InsertAt(2, 4);
        AssertMatches(list, 1, 2, 4);

        list.InsertAt(2, 3); // into the middle: the node behind it must point back
        AssertMatches(list, 1, 2, 3, 4);

        list.RemoveAt(1); // out of the middle: so must the node that closes the gap
        AssertMatches(list, 1, 3, 4);

        list.Remove(4); // the tail
        AssertMatches(list, 1, 3);

        list.PopFront(); // the head
        AssertMatches(list, 3);

        list.Reverse();
        AssertMatches(list, 3);

        list.Clear();
        AssertMatches(list);
    }

    [Fact]
    public void IndexingReachesBothEndsOfALongList()
    {
        // NodeAt walks in from the nearer end here. The far half is the interesting
        // one: an off-by-one in the backward walk lands one node short.
        var list = new DoublyLinkedList();
        for (int i = 0; i < 1000; i++)
        {
            list.PushBack(i);
        }

        Assert.Equal(0, list[0]);
        Assert.Equal(1, list[1]);
        Assert.Equal(499, list[499]);
        Assert.Equal(500, list[500]);
        Assert.Equal(501, list[501]);
        Assert.Equal(998, list[998]);
        Assert.Equal(999, list[999]);
        Assert.Throws<ArgumentOutOfRangeException>(() => list[1000]);

        list[999] = -1;
        list[500] = -2;
        Assert.Equal(-1, list.Last);
        Assert.Equal(-2, list[500]);
    }

    [Fact]
    public void RemovingFromTheBackIsCheapEnoughToDrainALongList()
    {
        // Not a timing test -- but PopBack on a doubly linked list reads Prev instead
        // of walking, so draining 100k elements finishes instantly. The same loop on
        // a singly linked list would be O(n^2) and take minutes, which is the whole
        // argument for the extra pointer.
        var list = new DoublyLinkedList();
        for (int i = 0; i < 100_000; i++)
        {
            list.PushBack(i);
        }

        for (int i = 99_999; i >= 0; i--)
        {
            Assert.Equal(i, list.PopBack());
        }

        AssertMatches(list);
    }

    [Fact]
    public void ReverseFlipsBothDirections()
    {
        var list = new DoublyLinkedList();
        for (int i = 1; i <= 5; i++)
        {
            list.PushBack(i);
        }

        list.Reverse();

        AssertMatches(list, 5, 4, 3, 2, 1);
        Assert.Equal([1, 2, 3, 4, 5], list.ToArrayReversed());
    }
}
