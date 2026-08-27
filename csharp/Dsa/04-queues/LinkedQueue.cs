// Queue (linked-node-backed)  [structure]
//
// One node per element, and two pointers -- one at each end, because a queue is used
// at each end:
//
//     _head -> [10|*] -> [20|*] -> [30|/] <- _tail
//              front                back
//
// Enqueue appends after _tail; Dequeue removes _head. Both are pure pointer moves,
// so unlike CircularQueue there is no grow, no copy, no modulo, and no worst case
// hiding behind an "amortised": every operation costs the same as every other one.
//
// This is where the _tail pointer finally earns its keep. LinkedStack deleted it,
// because a stack only ever touches one end and maintaining a pointer to the far end
// would have been bookkeeping in service of nothing. A queue touches both ends, and
// without _tail every Enqueue would have to walk the whole chain to find the last
// node -- O(n) per element, which is the naive-array problem again, arrived at from
// the opposite direction.
//
// Notice which end got which job. The chain runs front to back, so Dequeue (remove
// at _head) only needs to read _head.Next, while Enqueue (append at _tail) only
// needs to write _tail.Next. Reverse the assignment -- head at the back, tail at the
// front -- and Dequeue would need the node *before* _tail, which a singly linked
// chain cannot give you without walking it. The direction of the arrows decides
// which end is cheap, and there is exactly one arrangement that makes both cheap.
//
// The classic bug: the tail that outlives the queue
// -------------------------------------------------
// Dequeue the last element and _head becomes null. If _tail is not nulled at the
// same moment it still points at the node that was just removed, and the queue is
// now in a state where "empty" and "has a tail" are both true. The next Enqueue
// takes the _tail branch, hangs the new node off a node nobody can reach, and leaves
// _head null: Count says 1, ToArray says nothing, Dequeue throws. Every element
// enqueued from then on disappears.
//
// It is a one-line fix and it is invisible until you drain a queue completely and
// then reuse it -- which is precisely what "drain then refill" tests for, in the
// shared suite and again in LinkedQueueTests. A queue that is only ever partly
// drained will never show you this.
//
// Array or linked, then? Almost always array, for the reasons LinkedStack listed:
// one allocation per element instead of one per doubling, and elements scattered
// wherever the allocator put them instead of adjacent in memory. The linked version
// earns its place when a single grow-sized copy would be unacceptable, or when the
// nodes are shared with another structure and cannot be copied at all.
//
// Time:  Enqueue / Dequeue / Peek / Count   O(1) worst case, no amortising
//        ToArray / Contains                 O(n)
// Space: O(n), value + one pointer per element, one allocation each

namespace Dsa.Queues;

/// <summary>
/// One element's box. Its own type rather than a reuse of StackNode from the
/// previous chapter: the two happen to have identical fields today, and coupling two
/// chapters together over a coincidence is how you end up unable to change either.
/// </summary>
public sealed class QueueNode
{
    public int Value;
    public QueueNode? Next;

    public QueueNode(int value) => Value = value;
}

public sealed class LinkedQueue : IQueue
{
    /// <summary>The front of the queue -- the next element out. Null when empty.</summary>
    private QueueNode? _head;

    /// <summary>
    /// The back of the queue -- the most recently enqueued node. Null when empty,
    /// and keeping that promise is the whole difficulty of this file.
    /// </summary>
    private QueueNode? _tail;

    /// <summary>
    /// Kept as a field rather than counted on demand. Walking the chain to answer
    /// Count would make an O(1) question O(n), and every Enqueue and Dequeue already
    /// knows which way the number moved.
    /// </summary>
    private int _size;

    public int Count => _size;

    public bool IsEmpty => _size == 0;

    /// <summary>Adds <paramref name="value"/> at the back. O(1), always.</summary>
    public void Enqueue(int value)
    {
        // Allocate a node. Then two cases, and they really are two:
        //
        //   empty queue   -- _head and _tail both become the new node. There is no
        //                    predecessor to link it to; it is the whole chain.
        //   non-empty     -- _tail.Next = node, then _tail = node. In that order:
        //                    the assignment to _tail destroys the pointer the first
        //                    line needs.
        //
        // Bump _size either way. Test the emptiness with _head (or _size), not with
        // _tail -- if _tail has been left stale by a buggy Dequeue, testing it here
        // hides the bug in the one place it would otherwise be obvious.
        var node = new QueueNode(value);
        if(_size == 0)
        {
            _head = _tail = node;
        }
        else
        {
            _tail!.Next = node;
            _tail = node;
        }
        _size++;
    }

    /// <summary>Removes and returns the front element. O(1).</summary>
    public int Dequeue()
    {
        // Throw InvalidOperationException when empty -- dequeuing
        // nothing is a state problem, not a bad argument.
        //
        // Otherwise: save _head.Value, move _head to _head.Next, drop _size by one,
        // and return the saved value.
        //
        // Then the line the whole file is about: if _head is now null, _tail must be
        // set to null too. The queue just became empty and the node _tail points at
        // is no longer part of anything. See the header for what the next Enqueue
        // does if you skip it.
        //
        // The removed node itself needs no attention here. Nothing references it any
        // more, so the GC takes it -- and this is the exact line where the C++ port
        // has to `delete` it by hand instead.
        if(_size == 0) throw new InvalidOperationException();
        var rs = _head!.Value;
        _head = _head.Next;
        _size--;
        if(_head == null) _tail = null;
        return rs;
    }

    /// <summary>Returns the front element without removing it. O(1).</summary>
    public int Peek()
    {
        // Same emptiness check as Dequeue, then return _head.Value
        // and change nothing. Note it reads _head, not _tail -- the front is the end
        // things leave from.
        if(_size == 0) throw new InvalidOperationException();
        return _head!.Value;
    }

    /// <summary>Drops every element.</summary>
    public void Clear()
    {
        // Null both pointers and zero _size, and the whole chain
        // becomes unreachable in one step -- the GC collects it without being told
        // which nodes there were.
        //
        // Both pointers. Clearing _head alone leaves exactly the stale-tail state
        // described in the header, reached by a different route, and the "cleared
        // queue is reusable" test catches it the same way.
        _head = _tail = null;
        _size = 0;
    }

    /// <summary>The contents, front first.</summary>
    public int[] ToArray()
    {
        // Allocate int[_size], then walk from _head following Next,
        // filling the array left to right. The chain is already in front-to-back
        // order, so this is a straight copy -- the one place LinkedQueue has an
        // easier job than LinkedStack, which had to fill its result backwards.
        //
        // Walk until the node is null. Do not walk _size times and trust the count:
        // if the two ever disagree you want the loop that dereferences a null and
        // fails loudly, not the one that reads whatever it finds.
        var rs = new int[_size];
        int i = 0;
        var temp = _head;
        while (temp != null)
        {
            rs[i] = temp.Value;
            i++;
            temp = temp.Next;
        }
        return rs;
    }

    public bool Contains(int value)
    {
        // The same walk, returning true on the first node whose
        // Value matches, false when the walk reaches null.
        int i = 0;
        var temp = _head;
        while (temp != null)
        {
            if(temp.Value == value) return true;
            i++;
            temp = temp.Next;
        }
        return false;
    }
}
