// Doubly Linked List  [structure]
//
// Same chain, one extra pointer per node running the other way:
//
//     Head -> [/|10|*] <-> [*|20|*] <-> [*|30|/] <- Tail
//
// What the back-pointer buys:
//   * PredecessorOf is a field read instead of a walk, so RemoveAt on a node you
//     already hold -- and therefore PopBack -- is O(1) rather than O(n).
//   * NodeAt can start from whichever end is nearer, halving the average walk. Still
//     O(n): half of n is n.
//   * You can walk backwards, which ToArrayReversed does and the tests use to prove
//     every Prev pointer really was maintained. A doubly linked list that is only
//     ever read forwards can hide a broken back-chain for a long time.
//
// What it costs: one extra pointer per node, and every insert/remove now has twice
// as many pointers to get right -- including the ones on the *neighbours*.
//
// Time:  PushFront / PushBack / PopFront / PopBack   O(1)
//        this[i] / InsertAt / RemoveAt / IndexOf / Reverse   O(n)
// Space: O(n), three machine words per element (value + two pointers)

namespace Dsa.LinkedLists;

/// <summary>A node pointing at both neighbours.</summary>
public sealed class DoublyNode : ListNode<DoublyNode>
{
    /// <summary>The node in front of this one, or null when this is the head.</summary>
    public DoublyNode? Prev;

    public DoublyNode(int value) : base(value)
    {
    }
}

public sealed class DoublyLinkedList : LinkedListBase<DoublyNode>
{
    protected override DoublyNode NewNode(int value) => new(value);

    /// <summary>
    /// Splices <paramref name="fresh"/> in after <paramref name="previous"/>
    /// (null = at the head), keeping Head, Tail and every Prev correct.
    /// </summary>
    protected override void LinkAfter(DoublyNode? previous, DoublyNode fresh)
    {
        // TODO: implement. The forward half is identical to SinglyLinkedList:
        //   previous is null -> fresh.Next = Head; Head = fresh;
        //   otherwise        -> fresh.Next = previous.Next; previous.Next = fresh;
        // then the backward half, which is the whole difference:
        //   fresh.Prev = previous;
        //   if fresh.Next is null  -> fresh is the new Tail
        //   else                   -> fresh.Next.Prev = fresh   (the node now behind
        //                             fresh must point back at it, not at previous)
        // Forgetting that last line is the single most common bug in this structure:
        // walking forwards still works perfectly, backwards is quietly wrong.
        if (previous == null)
        {
            fresh.Next = Head;
            Head = fresh;
        }
        else
        {
            fresh.Next = previous.Next;
            previous.Next = fresh;
            fresh.Prev = previous;
        }

        if (fresh.Next == null)
        {
            Tail = fresh;
        }
        else
        {
            fresh.Next.Prev = fresh;
        }
    }

    /// <summary>
    /// Unhooks <paramref name="node"/>, whose predecessor is
    /// <paramref name="previous"/> (null = it is the head).
    /// </summary>
    protected override void UnlinkAfter(DoublyNode? previous, DoublyNode node)
    {
        // TODO: implement. Forward, as in the singly list:
        //   previous is null -> Head = node.Next;  else previous.Next = node.Next;
        // Backward:
        //   node.Next is null -> Tail = previous;  else node.Next.Prev = previous;
        // Then detach node completely -- both node.Next and node.Prev to null.

        if(previous == null)
        {
            //node is HEAD
            Head = node.Next;
            if(Head != null)
            {
                Head.Prev = null;
            }
        }
        else
        {
            previous.Next = node.Next;
            if(node.Next != null)
            {
                node.Next.Prev = previous;
            }
        }

        if(node.Next == null)
        {
            //node is TAIL
            Tail = node.Prev;
        }

        node.Next = null;
        node.Prev = null;
    }

    /// <summary>
    /// The node in front of <paramref name="node"/> -- one field read, no walk.
    /// <paramref name="index"/> is not needed here, which is precisely the point.
    /// </summary>
    protected override DoublyNode? PredecessorOf(DoublyNode node, int index)
    {
        // TODO: implement. Return node.Prev.
        return node.Prev;
    }

    /// <summary>
    /// The node at <paramref name="index"/>, walking in from the nearer end.
    /// </summary>
    protected override DoublyNode NodeAt(int index)
    {
        // TODO: implement. Validate against 0..Size-1 as the base does, then:
        //   index <= Size / 2 -> walk Next forwards from Head  (index steps)
        //   otherwise         -> walk Prev backwards from Tail (Size - 1 - index steps)
        // Same big-O as the base version, half the steps on average. Worth writing
        // once so the difference between the two structures is visible in the code
        // and not just in the comments.
        if (index < 0 || index >= Size)
        {
            throw new ArgumentOutOfRangeException();
        }

        var rs = Head;
        if(index <= Size / 2)
        {
            for (int i = 0; i < index; i++)
            {
                rs = rs!.Next;
            }
        }
        else
        {
            rs = Tail;
            for (int i = Size - 1; i > index; i--)
            {
                rs = rs!.Prev;
            }
        }
        return rs!;
    }

    /// <summary>Reverses the chain in place. O(n) time, O(1) extra space.</summary>
    public override void Reverse()
    {
        // TODO: implement. With back-pointers there is no need to save `next`
        // separately -- after the swap it is sitting in Prev:
        //
        //     current = Head
        //     while current is not null:
        //         swap current.Next and current.Prev
        //         current = current.Prev      <- the OLD Next, post-swap
        //
        // Then swap the Head and Tail fields. Reversing by copying values around
        // instead would also work and would be simpler; it is not what a linked list
        // is for, and it is O(n) writes to data rather than to pointers.

        var current = Tail;
        while (current != null)
        {
            var temp = current.Prev;
            current.Prev = current.Next;
            current.Next = temp;

            current = temp;
        }
        var temp1 = Tail;
        Tail = Head;
        Head = temp1;
    }

    /// <summary>
    /// Copies the values out tail first. Not part of ILinkedList: a singly linked
    /// list cannot do this at all without reversing first, which is exactly what the
    /// extra pointer is for. The tests call it after every mutation to check the back
    /// chain still mirrors the forward one.
    /// </summary>
    public int[] ToArrayReversed()
    {
        // TODO: implement. Same shape as the inherited ToArray, but start at Tail
        // and follow Prev.
        var rs = new int[Size];
        int i = 0;
        var current = Tail;
        while (current != null)
        {
            rs[i] = current.Value;
            current = current.Prev;
            i++;
        }
        return rs;
    }
}
