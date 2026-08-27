// Stack (linked-node-backed)  [structure]
//
// One node per element, and the top is simply the head of the chain:
//
//     _top -> [30|*] -> [20|*] -> [10|/]
//              top                 bottom
//
// Push prepends, Pop removes the head. Both are pure pointer moves, so unlike
// ArrayStack there is no grow, no copy, and no worst case hiding behind an
// "amortised": every Push costs the same as every other Push.
//
// Compare this with SinglyLinkedList from the previous chapter and notice what is
// gone. No Tail pointer -- a stack never touches the far end, so maintaining one
// would be bookkeeping in service of nothing. No index validation, no NodeAt, no
// PredecessorOf, no Reverse. The list needed all of it because it let you name a
// position; the stack does not let you, so it does not need any of it. This file is
// what a linked list looks like once you delete everything the restriction makes
// unreachable, and it is about a fifth of the size.
//
// Array or linked, then? Almost always array. Both are O(1), but:
//   * ArrayStack allocates once per doubling; LinkedStack allocates once per element,
//     and an allocation is far more expensive than an array write.
//   * ArrayStack's elements are contiguous, so walking it is cache-friendly;
//     LinkedStack's are wherever the allocator put them.
//   * LinkedStack pays a pointer per element -- on a 64-bit machine, two extra words
//     per int stored.
// The linked version earns its place when a single grow-sized copy would be
// unacceptable (a hard real-time deadline), or when nodes are shared with some other
// structure and cannot be copied at all.
//
// Time:  Push / Pop / Peek / Count   O(1) worst case, no amortising
//        ToArray / Contains          O(n)
// Space: O(n), value + one pointer per element, one allocation each

namespace Dsa.Stacks;

/// <summary>
/// One element's box. Its own type rather than a reuse of SinglyNode from the linked
/// list chapter: the two happen to have identical fields today, and coupling two
/// chapters together over a coincidence is how you end up unable to change either.
/// </summary>
public sealed class StackNode
{
    public int Value;
    public StackNode? Next;

    public StackNode(int value) => Value = value;
}

public sealed class LinkedStack : IStack
{
    /// <summary>The top of the stack, or null when empty. The only pointer needed.</summary>
    private StackNode? _top;

    /// <summary>
    /// Kept as a field rather than counted on demand. Walking the chain to answer
    /// Count would make an O(1) question O(n), and every Push and Pop already knows
    /// which way the number moved.
    /// </summary>
    private int _size;

    public int Count => _size;

    public bool IsEmpty => _size == 0;

    /// <summary>Puts <paramref name="value"/> on top. O(1), always.</summary>
    public void Push(int value)
    {
        // Allocate a node, point its Next at the current _top, make
        // it the new _top, bump _size. Order matters in the same way it did in
        // LinkedListBase: read the pointer you are about to overwrite first.
        //
        // The empty case needs no special handling -- _top is null, the new node's
        // Next becomes null, and null is exactly what "bottom of the stack" means.
        // That is the payoff for having no Tail pointer to fix up.

        var newNode = new StackNode(value);
        newNode.Next = _top;
        _top = newNode;
        _size++;
    }

    /// <summary>Removes and returns the top element. O(1).</summary>
    public int Pop()
    {
        // Throw InvalidOperationException when empty. Otherwise
        // save the head node, move _top to node.Next, drop _size, clear the detached
        // node's Next so it stops referencing the rest of the stack, and return the
        // value you read off it.
        //
        // Clearing Next matters more than it looks: without it a popped node still
        // points at the whole chain below it, so anything holding that one node keeps
        // every element under it alive. The C++ version has the same line for a
        // sharper reason -- there it is a dangling pointer, not just a leak.
        if (_size == 0) throw new InvalidOperationException();
        var oldTop = _top!;
        _top = oldTop.Next;
        _size--;
        oldTop.Next = null;
        return oldTop.Value;
    }

    /// <summary>Returns the top element without removing it. O(1).</summary>
    public int Peek()
    {
        // Throw when _top is null, otherwise return _top.Value.
        if (_size == 0) throw new InvalidOperationException();
        return _top!.Value;
    }

    /// <summary>Drops every element.</summary>
    public void Clear()
    {
        // Two assignments -- _top to null, _size to 0 -- and the GC
        // reclaims the orphaned chain. Worth doing side by side with the C++ version,
        // which has to walk the chain deleting each node and saving `next` before it
        // frees the node holding it. Same structure, and the difference between the
        // two files is the entire argument about garbage collection.
        _top = null;
        _size = 0;
    }

    /// <summary>The contents, bottom first.</summary>
    public int[] ToArray()
    {
        // The walk goes top-to-bottom but the result is defined
        // bottom-first, so fill the array backwards: allocate int[_size], then write
        // to index _size - 1, _size - 2, ... as you follow Next. Building it forwards
        // and reversing afterwards also works and costs a second pass for no reason.
        var rs = new int[_size];
        int i = 0;
        var temp = _top;
        while (i < _size)
        {
            rs[_size - 1 - i] = temp!.Value;
            temp = temp.Next;
            i++;
        }
        return rs;
    }

    public bool Contains(int value)
    {
        // Walk from _top comparing values; false once you run off
        // the end. Order does not matter for an answer this shape.
        int i = 0;
        var temp = _top;
        while (i < _size)
        {
            if(temp!.Value == value) return true;
            temp = temp.Next;
            i++;
        }
        return false;
    }
}
