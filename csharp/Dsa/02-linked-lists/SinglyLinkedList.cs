// Singly Linked List  [structure]
//
// Each node points forward only:
//
//     Head -> [10|*] -> [20|*] -> [30|/] <- Tail
//
// The consequence of having no back-pointer shows up in exactly two places:
// PredecessorOf has to walk from the head to find the node in front of a given one
// (O(n)), which is what makes PopBack O(n) here; and Reverse has to remember the
// next node before it overwrites the pointer to it, because once flipped there is
// no way back.
//
// Everything else -- InsertAt, RemoveAt, IndexOf, ToArray, the index validation --
// is inherited from LinkedListBase and shared with DoublyLinkedList.
//
// Time:  PushFront / PushBack / PopFront   O(1)
//        PopBack / this[i] / InsertAt / RemoveAt / IndexOf / Reverse   O(n)
// Space: O(n), two machine words per element (value + one pointer)

namespace Dsa.LinkedLists;

/// <summary>A node with a forward pointer only.</summary>
public sealed class SinglyNode : ListNode<SinglyNode>
{
    public SinglyNode(int value) : base(value)
    {
    }
}

public sealed class SinglyLinkedList : LinkedListBase<SinglyNode>
{
    protected override SinglyNode NewNode(int value) => new(value);

    /// <summary>
    /// Splices <paramref name="fresh"/> in after <paramref name="previous"/>
    /// (null = at the head), keeping Head and Tail correct.
    /// </summary>
    protected override void LinkAfter(SinglyNode? previous, SinglyNode fresh)
    {
        // TODO: implement. Two cases, then one shared fix-up:
        //   previous is null -> fresh.Next = Head; Head = fresh;
        //   otherwise        -> fresh.Next = previous.Next; previous.Next = fresh;
        // and afterwards, if fresh.Next is null then fresh is the new Tail.
        // Order matters: read the pointer you are about to overwrite first.
        if (previous == null)
        {
            fresh.Next = Head;
            Head = fresh;
        }
        else
        {
            fresh.Next = previous.Next;
            previous.Next = fresh;
        }

        if (fresh.Next == null) Tail = fresh;
    }

    /// <summary>
    /// Unhooks <paramref name="node"/>, whose predecessor is
    /// <paramref name="previous"/> (null = it is the head).
    /// </summary>
    protected override void UnlinkAfter(SinglyNode? previous, SinglyNode node)
    {
        // TODO: implement. Route the chain around node:
        //   previous is null -> Head = node.Next;
        //   otherwise        -> previous.Next = node.Next;
        // then, if node was the Tail (node.Next is null), previous becomes the new
        // Tail -- which is null when the list just went empty, exactly right.
        // Finally set node.Next = null so the detached node stops referencing the
        // list it is no longer part of.
        if (previous == null)
        {
            Head = node.Next;
        }
        else
        {
            previous.Next = node.Next;
        }

        if(node.Next == null) Tail = previous;
        node.Next = null;
    }

    /// <summary>
    /// The node in front of <paramref name="node"/>. No back-pointer exists, so this
    /// is a walk -- the position is already known, which is why the base passes it.
    /// </summary>
    protected override SinglyNode? PredecessorOf(SinglyNode node, int index)
    {
        // TODO: implement. index == 0 means node is the head, so there is no
        // predecessor -- return null. Otherwise NodeAt(index - 1) is it.
        if (index == 0)
        {
            return null;
        }

        return NodeAt(index - 1);
    }

    /// <summary>Reverses the chain in place. O(n) time, O(1) extra space.</summary>
    public override void Reverse()
    {
        // TODO: implement. The classic three-pointer walk:
        //
        //     previous = null, current = Head
        //     while current is not null:
        //         next = current.Next     <- save it BEFORE you overwrite it
        //         current.Next = previous <- flip
        //         previous = current      <- shuffle both forward
        //         current = next
        //
        // When the loop ends `previous` is the old last node, so swap Head and Tail:
        // Tail = the old Head, Head = previous. Doing it without the saved `next` is
        // the classic way to lose the rest of your list.
        var currentNode = Head;
        Tail = currentNode;
        SinglyNode? previous = null;
        while (currentNode != null)
        {
            var next = currentNode.Next;
            currentNode.Next = previous;
            previous = currentNode;
            currentNode = next;

        }
        if(Tail != null)
            Tail.Next = null;
        Head = previous;
    }
}
