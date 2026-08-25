// Linked List -- shared plumbing for the singly and doubly variants  [structure]
//
// A linked list stores each element in its own heap object (a "node") holding the
// value plus a pointer to the next node. Nothing is contiguous, so there is no
// buffer to grow and no amortised anything: inserting is O(1) *once you are holding
// the node to insert after*, but getting to that node costs a walk.
//
//   DynamicArray:  contiguous, index in O(1), insert in the middle O(n) (shifting)
//   LinkedList:    scattered,  index in O(n), insert at a known node O(1) (relinking)
//
// Why this file exists
// --------------------
// Singly and doubly linked lists differ in exactly one thing: whether a node also
// points back at its predecessor. Everything else -- counting, walking, searching,
// index validation, the insert/remove *sequence* -- is identical. So the shared
// work lives here once, and the two subclasses fill in only the pointer surgery:
//
//     LinkedListBase<TNode>            this file: every public operation
//        |- SinglyLinkedList           next pointers only
//        |- DoublyLinkedList           next + prev pointers
//
// The base calls four hooks the subclasses must supply (NewNode, LinkAfter,
// UnlinkAfter, PredecessorOf) plus one it can override for speed (NodeAt). That is
// the "template method" pattern: the base owns the algorithm, the subclass owns the
// steps that genuinely differ.
//
// Time (n = Count):
//   Count / IsEmpty / First / Last / PushFront / PushBack / PopFront   O(1)
//   this[i] / NodeAt / InsertAt / RemoveAt / IndexOf / Contains        O(n)
//   PopBack                                                           O(n) singly, O(1) doubly
// Space: O(n) nodes, one allocation each.

namespace Dsa.LinkedLists;

/// <summary>
/// The public contract both lists satisfy. An interface rather than just a base
/// class because the tests want to say "any linked list" without caring which node
/// type is inside -- see Dsa.Tests.LinkedLists.LinkedListContractTests. The C++ side
/// needs no equivalent: a template simply takes whatever type you hand it.
/// </summary>
public interface ILinkedList
{
    int Count { get; }
    bool IsEmpty { get; }
    int this[int index] { get; set; }
    int First { get; }
    int Last { get; }
    void PushFront(int value);
    void PushBack(int value);
    int PopFront();
    int PopBack();
    void InsertAt(int index, int value);
    int RemoveAt(int index);
    int IndexOf(int value);
    bool Contains(int value);
    bool Remove(int value);
    void Clear();
    int[] ToArray();
    void Reverse();
}

/// <summary>
/// One element's box. TSelf is the concrete node type -- SinglyNode declares itself
/// as ListNode&lt;SinglyNode&gt;, so its Next is typed SinglyNode? rather than the
/// abstract base, and no walk anywhere needs a cast. A class parameterised by itself
/// like this is the "curiously recurring" pattern; C++ expresses the same idea with
/// templates.
/// </summary>
public abstract class ListNode<TSelf> where TSelf : ListNode<TSelf>
{
    public int Value;
    public TSelf? Next;

    protected ListNode(int value) => Value = value;
}

public abstract class LinkedListBase<TNode> : ILinkedList where TNode : ListNode<TNode>
{
    /// <summary>First node, or null when the list is empty.</summary>
    protected TNode? Head;

    /// <summary>
    /// Last node, or null when empty. Kept purely so PushBack is O(1) instead of a
    /// walk to the end -- it costs one field plus bookkeeping in every link/unlink,
    /// which is why those hooks must remember to keep it correct.
    /// </summary>
    protected TNode? Tail;

    protected int Size;

    public int Count => Size;

    public bool IsEmpty => Size == 0;

    /// <summary>First value. Throws when the list is empty.</summary>
    public int First => Head is null ? throw new InvalidOperationException("list is empty") : Head.Value;

    /// <summary>Last value. Throws when the list is empty.</summary>
    public int Last => Tail is null ? throw new InvalidOperationException("list is empty") : Tail.Value;

    /// <summary>
    /// Random access by position. Unlike DynamicArray's indexer this is O(n): there
    /// is no arithmetic that jumps straight to element i, only a walk. Bounds are
    /// checked inside NodeAt, so an out-of-range index throws rather than reading
    /// rubbish.
    /// </summary>
    public int this[int index]
    {
        get => NodeAt(index).Value;
        set => NodeAt(index).Value = value;
    }

    // ---------------------------------------------------------------------
    // Hooks -- what actually differs between the two lists.
    // ---------------------------------------------------------------------

    /// <summary>Allocates a detached node holding <paramref name="value"/>.</summary>
    protected abstract TNode NewNode(int value);

    /// <summary>
    /// Splices <paramref name="fresh"/> into the chain directly after
    /// <paramref name="previous"/>, or at the head when <paramref name="previous"/>
    /// is null. Must leave Head and Tail correct. Must NOT touch Size -- the base
    /// does that, so the two can never disagree.
    /// </summary>
    protected abstract void LinkAfter(TNode? previous, TNode fresh);

    /// <summary>
    /// Removes <paramref name="node"/> from the chain. <paramref name="previous"/>
    /// is the node in front of it, or null when <paramref name="node"/> is the head.
    /// Must leave Head and Tail correct, and must clear the removed node's own
    /// pointers so a caller holding it cannot keep the rest of the list alive.
    /// Must NOT touch Size.
    /// </summary>
    protected abstract void UnlinkAfter(TNode? previous, TNode node);

    /// <summary>
    /// The node in front of <paramref name="node"/>, which sits at
    /// <paramref name="index"/>, or null when it is the head. This is the entire
    /// reason a doubly linked list exists: singly has to walk to find it, doubly
    /// reads one field.
    /// </summary>
    protected abstract TNode? PredecessorOf(TNode node, int index);

    /// <summary>
    /// Reverses the list in place, relinking nodes rather than shuffling values.
    /// Abstract because the two do genuinely different work: singly flips one
    /// pointer per node, doubly swaps both.
    /// </summary>
    public abstract void Reverse();

    /// <summary>
    /// The node at <paramref name="index"/>. Throws when out of range.
    /// Virtual so DoublyLinkedList can start from whichever end is nearer.
    /// </summary>
    protected virtual TNode NodeAt(int index)
    {
        // TODO: implement. Reject index < 0 or index >= Size with
        // ArgumentOutOfRangeException, then step Next `index` times from Head and
        // return where you land. The walking local has to be TNode? because the
        // compiler cannot know the chain is long enough -- validating first is what
        // makes the final dereference safe.
        if(index < 0 || index >= Size)
        {
            throw new ArgumentOutOfRangeException();
        }
        TNode rs = Head!;
        for (int i = 0; i < index; i++)
        {
            rs = rs.Next!;
        }

        return rs;
    }

    // ---------------------------------------------------------------------
    // Shared operations -- written once, inherited by both lists.
    // ---------------------------------------------------------------------

    /// <summary>Adds a new first element. O(1).</summary>
    public void PushFront(int value) => InsertAt(0, value);

    /// <summary>Adds a new last element. O(1), thanks to the Tail pointer.</summary>
    public void PushBack(int value) => InsertAt(Size, value);

    /// <summary>
    /// Removes and returns the first element. O(1).
    /// Throws InvalidOperationException when empty -- "pop from nothing" is a state
    /// problem, not a bad argument, which is the same split DynamicArray uses.
    /// </summary>
    public int PopFront()
    {
        if (IsEmpty)
        {
            throw new InvalidOperationException("list is empty");
        }

        return RemoveAt(0);
    }

    /// <summary>
    /// Removes and returns the last element. Throws when empty. O(n) on a singly
    /// linked list -- finding the new tail means walking from the head -- and O(1)
    /// on a doubly linked one.
    /// </summary>
    public int PopBack()
    {
        if (IsEmpty)
        {
            throw new InvalidOperationException("list is empty");
        }

        return RemoveAt(Size - 1);
    }

    /// <summary>
    /// Inserts <paramref name="value"/> so it ends up at <paramref name="index"/>.
    /// An index equal to Count appends. Throws outside 0..Count.
    /// </summary>
    public void InsertAt(int index, int value)
    {
        // TODO: implement. Validate index against 0..Size *inclusive* -- unlike the
        // indexer, landing exactly on Size is legal here and means "append". Then
        // pick the node to insert after:
        //     index == 0     -> null   (new head)
        //     index == Size  -> Tail   (append -- O(1), no walk)
        //     otherwise      -> NodeAt(index - 1)
        // and finish with LinkAfter(previous, NewNode(value)) plus Size++.
        if(index < 0 || index > Size)
        {
            throw new ArgumentOutOfRangeException();
        }
        var newNode = NewNode(value);
        TNode? previous;
        if(index == 0)
        {
            previous = null;
        }
        else if (index == Size)
        {
            previous = this.Tail;
        }
        else
        {
            previous = NodeAt(index - 1);
        }

        LinkAfter(previous, newNode);
        Size++;
    }

    /// <summary>Removes the element at <paramref name="index"/> and returns it.</summary>
    public int RemoveAt(int index)
    {
        // TODO: implement. NodeAt validates the index for you -- on an empty list
        // every index is out of range, so there is nothing extra to check here.
        // Grab the node, ask PredecessorOf for the one in front of it,
        // UnlinkAfter the pair, drop Size by one, and return the value you read
        // *before* unlinking cleared the node.
        var node = NodeAt(index);
        var rs = node.Value;
        var previous = PredecessorOf(node, index);
        UnlinkAfter(previous, node);
        Size--;
        return rs;
    }

    /// <summary>Position of the first <paramref name="value"/>, or -1 if absent.</summary>
    public int IndexOf(int value)
    {
        // TODO: implement. Walk from Head counting as you go, return the index of
        // the first match, or -1 once you fall off the end.
        var node = Head;
        int i = 0;
        while (node != null)
        {
            if(node.Value == value)
            {
                return i;
            }
            node = node.Next;
            i++;
        }
        return -1;
    }

    public bool Contains(int value) => IndexOf(value) >= 0;

    /// <summary>Removes the first <paramref name="value"/>. Returns false if absent.</summary>
    public bool Remove(int value)
    {
        int index = IndexOf(value);
        if (index < 0)
        {
            return false;
        }

        RemoveAt(index);
        return true;
    }

    /// <summary>Drops every element.</summary>
    public void Clear()
    {
        // TODO: implement. In C# this is three assignments and the GC reclaims the
        // orphaned nodes. The C++ version has to walk the chain deleting each node,
        // saving `next` before it frees the node that holds it.
        Head = null;
        Tail = null;
        Size = 0;
    }

    /// <summary>Copies the values out, head first.</summary>
    public int[] ToArray()
    {
        // TODO: implement. Size is known up front, so allocate new int[Size] once
        // and fill it as you walk -- reaching for List<int> here would be leaning on
        // the very structure you are building by hand.
        var rs = new int[Size];
        var node = Head;
        int i = 0;
        while(node != null)
        {
            rs[i] = node.Value;
            i++;
            node = node.Next;
        }
        return rs;
    }
}
