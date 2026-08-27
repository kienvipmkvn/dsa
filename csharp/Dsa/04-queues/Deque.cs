// Double-Ended Queue  [structure]
//
// A ring buffer where both ends move, in both directions. Add or remove at the
// front, add or remove at the back, all four in O(1):
//
//     _data:  [ ][ ][30][40][50][ ][ ][ ]      _head = 2, _size = 3
//                 ^  ^           ^  ^
//      PushFront -+  front       back +- PushBack
//                    PopFront    PopBack
//
// The storage is exactly CircularQueue's -- a buffer, a head index, a size -- and
// three of the four operations are ones you have already written. PushBack is
// Enqueue. PopFront is Dequeue. PeekFront is Peek. What is new is the pair that
// works the other way, and one of them is the only genuinely new arithmetic in this
// chapter.
//
// Moving the head backwards
// -------------------------
// PushFront has to put an element *before* the current front, so _head moves down
// one -- and from slot 0 it moves down to the last slot in the buffer:
//
//     _head = 0:   [30][40][ ][ ][ ][ ][ ][ ]
//     PushFront:   [30][40][ ][ ][ ][ ][ ][20]      _head = 7, _size = 3
//
// Written as arithmetic that is _head = (_head - 1 + Capacity) % Capacity. The
// `+ Capacity` is load-bearing: C#'s % keeps the sign of its left operand, so
// (0 - 1) % 8 is -1, not 7, and indexing with it throws. Adding Capacity first moves
// the whole calculation into positive territory where % means what you want.
//
// (This is the line that changes shape in C++, where std::size_t is unsigned and
// 0 - 1 is not -1 but 18446744073709551615. See the note at the end.)
//
// PopBack is the easier of the two: the last element lives at
// (_head + _size - 1) % Capacity, so read it and drop _size by one. _head does not
// move at all -- the back is not a stored index, it is a fact about _head and _size,
// which is the same reason CircularQueue needed no _tail.
//
// A deque is both other structures at once
// ----------------------------------------
// PushBack + PopFront is a queue, which is why this class implements IQueue and runs
// the entire shared suite unmodified. PushBack + PopBack is a stack. That is not a
// coincidence or a party trick: it is why the C++ standard library implements both
// std::stack and std::queue as thin adaptors over one underlying double-ended
// container rather than writing either of them out.
//
// It also means a deque is what you reach for when you do not yet know which end you
// will need -- sliding-window problems, work-stealing schedulers (own work off one
// end, thieves take from the other), undo/redo pairs, and any bounded history buffer
// that discards from the front as it grows at the back.
//
// The classic bug: the two ends disagreeing about a wrap. PushFront from slot 0 and
// PopBack when the run has wrapped are the two places the index arithmetic can be
// off by one in opposite directions, and neither shows up in a test that only ever
// uses one end. The suite catches it two ways: DequeTests strengthens AssertMatches
// so that *every* inherited case round-trips an element through both ends, and the
// mixed-traffic test drives all four operations at random until the ring has wrapped
// many times over.
//
// Time:  PushFront / PushBack amortised O(1), PopFront / PopBack / PeekFront /
//        PeekBack / Count O(1)
//        ToArray / Contains O(n)
// Space: O(Capacity) -- one int per slot, plus the head index
//
// ---------------------------------------------------------------------------
// When you port this to C++
// ---------------------------------------------------------------------------
//   * (_head - 1 + Capacity) % Capacity has to be written differently. Sizes and
//     indices there are std::size_t, which is unsigned: head_ - 1 at head_ == 0
//     wraps to a colossal positive number rather than -1, and adding capacity_ to
//     it overflows again. Write it as a conditional instead --
//     head_ = (head_ == 0 ? capacity_ : head_) - 1 -- which never leaves the valid
//     range in the first place.
//   * (_head + _size - 1) has the same hazard when _size is 0, which is why the
//     emptiness check has to come first rather than being an afterthought.
//   * The buffer is a raw new[]/delete[] there, so Grow copies then frees, in that
//     order, and the destructor is the only place the memory actually goes back.

namespace Dsa.Queues;

public sealed class Deque : IQueue
{
    private int[] _data = [];

    /// <summary>The slot holding the front element. Meaningless while _size is 0.</summary>
    private int _head;

    private int _size;

    public int Count => _size;

    /// <summary>Slots available before the next grow. Same policy as CircularQueue.</summary>
    public int Capacity => _data.Length;

    public bool IsEmpty => _size == 0;

    // ------------------------------------------------------------------
    // The four ends
    // ------------------------------------------------------------------

    /// <summary>Adds <paramref name="value"/> at the back. Amortised O(1).</summary>
    public void PushBack(int value)
    {
        // Identical to CircularQueue.Enqueue: grow if _size ==
        // Capacity, write into (_head + _size) % Capacity, bump _size. _head does not
        // move.
        if(_size == Capacity) Grow();
        var tailIndex = (_head + _size) % Capacity;
        _data[tailIndex] = value;
        _size++;
    }

    /// <summary>Adds <paramref name="value"/> at the front. Amortised O(1).</summary>
    public void PushFront(int value)
    {
        // Grow first if _size == Capacity -- as with Enqueue, that
        // is also what guarantees Capacity is non-zero before you take a modulo.
        //
        // Then move _head back one slot, wrapping from 0 round to Capacity - 1:
        // _head = (_head - 1 + Capacity) % Capacity. Write the value into the slot
        // _head now names, and bump _size.
        //
        // Order matters and only one order works: move the head first, then write.
        // Writing before moving puts the value in the slot the *old* front occupies.
        if (_size == Capacity) Grow();
        _head = (_head - 1 + Capacity) % Capacity;
        _data[_head] = value;
        _size++;
    }

    /// <summary>Removes and returns the front element. O(1).</summary>
    public int PopFront()
    {
        // Identical to CircularQueue.Dequeue: throw
        // InvalidOperationException when empty, read _data[_head], advance _head to
        // (_head + 1) % Capacity, drop _size.
        if(_size == 0) throw new InvalidOperationException();
        var rs = _data[_head];
        _head = (_head + 1) % Capacity;
        _size--;
        return rs;
    }

    /// <summary>Removes and returns the back element. O(1).</summary>
    public int PopBack()
    {
        // Throw InvalidOperationException when empty. Otherwise read
        // the last slot -- (_head + _size - 1) % Capacity -- drop _size by one, and
        // return what you read.
        //
        // _head is not involved. Shortening the run from the back is entirely a
        // matter of _size, which is the payoff for storing a size instead of a tail
        // index: the back moves for free.
        //
        // Compute the index before decrementing _size, or decrement first and use
        // (_head + _size) % Capacity afterwards. Both are correct; pick one and do
        // not half-do the other.
        if(_size == 0) throw new InvalidOperationException();
        var rs = _data[(_head + _size - 1) % Capacity];
        _size--;
        return rs;
    }

    /// <summary>The front element, without removing it. O(1).</summary>
    public int PeekFront()
    {
        // Emptiness check, then _data[_head].
        if(_size == 0) throw new InvalidOperationException();
        return _data[_head];
    }

    /// <summary>The back element, without removing it. O(1).</summary>
    public int PeekBack()
    {
        // Emptiness check, then the same last-slot index PopBack
        // computes, without touching _size.
        if(_size == 0) throw new InvalidOperationException();
        return _data[(_head + _size - 1) % Capacity];
    }

    // ------------------------------------------------------------------
    // IQueue -- a deque is a queue with the extra ends left unused
    // ------------------------------------------------------------------
    //
    // Written out rather than stubbed: these are the adaptor, and the adaptor is the
    // point being made, not an exercise. std::queue is three lines exactly like these.

    public void Enqueue(int value) => PushBack(value);

    public int Dequeue() => PopFront();

    public int Peek() => PeekFront();

    // ------------------------------------------------------------------
    // Bookkeeping
    // ------------------------------------------------------------------

    /// <summary>Drops every element. Keeps the buffer.</summary>
    public void Clear()
    {
        // _size = 0 and _head = 0, exactly as CircularQueue.Clear.
        _head = 0;
        _size = 0;
    }

    /// <summary>The contents, front first.</summary>
    public int[] ToArray()
    {
        // result[i] = _data[(_head + i) % Capacity], i from 0 to
        // _size - 1. The same logical walk as CircularQueue.ToArray -- a deque whose
        // front has wrapped backwards past 0 is no different to read than a queue
        // whose back has wrapped forwards past the end.
        var rs = new int[_size];
        int i = 0;
        while (i < _size)
        {
            rs[i] = _data[(_head + i) % Capacity];
            i++;
        }
        return rs;
    }

    public bool Contains(int value)
    {
        // The same walk, returning true on the first match. Live
        // range only: PopBack and PopFront both leave their value sitting in a slot
        // that is no longer part of the run.
        int i = 0;
        while (i < _size)
        {
            if (value == _data[(_head + i) % Capacity]) return true;
            i++;
        }
        return false;
    }

    /// <summary>Allocates a bigger buffer and copies the live elements across.</summary>
    private void Grow()
    {
        // Identical to CircularQueue.Grow: 1 when Capacity is 0,
        // otherwise double it; copy in logical order with fresh[i] =
        // _data[(_head + i) % Capacity]; point _data at the new buffer; set _head
        // to 0.
        //
        // A deque reaches a grow from PushFront as well as PushBack, so it hits the
        // wrapped case far sooner than a queue does -- a single PushFront into a
        // fresh deque already wraps. If Grow copies slot for slot, this is where it
        // shows.
        if(Capacity == 0)
        {
            _data = new int[1];
        }
        else
        {
            var newArr = new int[Capacity * 2];
            int i = 0;
            while (i < _size)
            {
                newArr[i] = _data[(_head + i) % Capacity];
                i++;
            }
            _data = newArr;
            _head = 0;
        }
    }
}
