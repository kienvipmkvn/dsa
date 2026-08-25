using Dsa.LinkedLists;

namespace Dsa.Tests.LinkedLists;

/// <summary>
/// Runs the whole shared contract against SinglyLinkedList -- every [Fact] in
/// LinkedListContractTests is inherited and discovered here -- plus the handful of
/// cases that only matter when nodes point one way.
/// </summary>
public class SinglyLinkedListTests : LinkedListContractTests<SinglyLinkedList>
{
    [Fact]
    public void PopBackRepeatedlyFindsTheNewTailEachTime()
    {
        // With no back-pointer, every PopBack has to walk the chain again to learn
        // which node is now last. Getting that wrong usually leaves Tail pointing at
        // a node that is no longer in the list, which only shows up on the next push.
        var list = ListOf(1, 2, 3, 4, 5);

        for (int expected = 5; expected >= 1; expected--)
        {
            Assert.Equal(expected, list.PopBack());
            Assert.Equal(expected - 1, list.Count);

            if (!list.IsEmpty)
            {
                Assert.Equal(expected - 1, list.Last);
                list.PushBack(99);
                Assert.Equal(99, list.PopBack());
                Assert.Equal(expected - 1, list.Last);
            }
        }

        AssertMatches(list);
    }

    [Fact]
    public void ReverseIsIterativeEnoughForALongList()
    {
        // A recursive Reverse is one frame per node, so it dies somewhere in the tens
        // of thousands. The three-pointer loop does not care how long the list is.
        var list = new SinglyLinkedList();
        for (int i = 0; i < 100_000; i++)
        {
            list.PushFront(i);
        }

        list.Reverse();

        Assert.Equal(100_000, list.Count);
        Assert.Equal(0, list.First);
        Assert.Equal(99_999, list.Last);
        Assert.Equal(0, list.IndexOf(0));
    }

    [Fact]
    public void DetachedNodesDoNotDragTheListAlong()
    {
        // Nothing here can inspect a removed node -- SinglyNode.Next is public but
        // the list never hands a node out. What is observable is that the list left
        // behind is intact and self-consistent after a removal from the middle.
        var list = ListOf(1, 2, 3, 4);
        Assert.Equal(2, list.RemoveAt(1));

        AssertMatches(list, 1, 3, 4);
        Assert.Equal(1, list.IndexOf(3));
        Assert.False(list.Contains(2));
    }
}
