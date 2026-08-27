// Queue (circular buffer)  [structure]
//
// The trick in one sentence: when you remove the front element, do not move the
// other elements down -- move the front.
//
// So the queue keeps a buffer and an index saying where the live elements start.
// The elements occupy _size slots beginning at _head, and when that run walks off
// the end of the buffer it continues at slot 0. The buffer is a ring:
//
//     _data:  [ ][ ][30][40][50][ ][ ][ ]      _head = 2, _size = 3
//                    ^           ^
//                    front       back      next Enqueue writes here --^
//
// After three Dequeues and four Enqueues the run has wrapped:
//
//     _data:  [80][90][ ][ ][ ][ ][60][70]     _head = 6, _size = 4
//              ^                    ^
//              back                 front     reading order: 60 70 80 90
//
// Every index is computed modulo Capacity, which is what turns "walked off the end"
// into "started again at 0". Enqueue writes at (_head + _size) % Capacity; Dequeue
// reads _head and advances it to (_head + 1) % Capacity. Neither touches any other
// element, so both are O(1) -- the same guarantee ArrayStack had, now at both ends.
//
// Full versus empty: the classic bug
// ----------------------------------
// The tempting design is two indices, _head and _tail, and no count. It fails, and
// it fails in a specific way worth knowing. When the queue is empty, _head == _tail.
// When it is completely full the back has wrapped all the way around and
// _head == _tail again. The two states are indistinguishable from the indices alone,
// so the queue either reports full when it is empty or silently overwrites its
// oldest element. There are exactly three ways out:
//
//   1. Keep a count. _size is the source of truth and _head plus _size gives the
//      back. That is what this file does, and it is the only one of the three that
//      lets the buffer be 100% used.
//   2. Keep _tail and deliberately waste one slot, so "full" means one gap left.
//      Saves four bytes and puts every capacity assertion off by one.
//   3. Keep a separate "is full" flag. Two sources of truth that must agree. Do not.
//
// The other classic bug lives in Grow. A wrapped queue is not in buffer order, so
// copying the old buffer slot for slot into the new one preserves the *storage*
// layout and destroys the *reading* order -- the queue comes back with its two runs
// swapped. Grow has to copy logically, front first, and reset _head to 0. The test
// that catches it is the one that deliberately wraps before growing; a queue that
// only ever grows before its first Dequeue passes everything else in the suite.
//
// Time:  Enqueue amortised O(1) (worst case O(n) on a grow), Dequeue / Peek O(1)
//        ToArray / Contains O(n)
// Space: O(Capacity) -- one int per slot, plus the head index
//
// What it costs is what ArrayStack cost, plus arithmetic: every read goes through a
// modulo, which is a division and is not free. Production ring buffers usually force
// Capacity to a power of two so the modulo becomes a bitwise AND. Doubling growth
// keeps the capacities here at powers of two anyway, which is worth noticing and is
// deliberately not relied on.

namespace Dsa.Queues;

public sealed class CircularQueue : IQueue
{
    // Zero-length rather than null, so every method can index without a null check.
    // Capacity 0 also means `% Capacity` would divide by zero -- see the guidance on
    // Enqueue for why no index calculation ever runs while the buffer is empty.
    private int[] _data = [];

    /// <summary>The slot holding the front element. Meaningless while _size is 0.</summary>
    private int _head;

    private int _size;

    public int Count => _size;

    /// <summary>
    /// Slots available before the next grow. Not part of IQueue -- LinkedQueue has no
    /// such concept -- but the growth sequence, and the fact that a long-running queue
    /// stops growing entirely, are real properties of this implementation and
    /// CircularQueueTests pins both down.
    /// </summary>
    public int Capacity => _data.Length;

    public bool IsEmpty => _size == 0;

    /// <summary>Adds <paramref name="value"/> at the back. Amortised O(1).</summary>
    public void Enqueue(int value)
    {
        // If _size == Capacity, Grow() first -- which also covers
        // the fresh-buffer case, so by the time you compute an index Capacity is at
        // least 1 and the modulo is safe. Then write into slot
        // (_head + _size) % Capacity and bump _size.
        //
        // Read that index slowly. _head is where the front is and _size slots are in
        // use, so _head + _size is the first free slot -- and the modulo is what
        // makes "first free slot" mean anything once the run has passed the end of
        // the buffer. _head does not move here. Only Dequeue moves _head.
        if (_size == _data.Length)
        {
            Grow();
        }
        int tailIndex = (_head + _size) % Capacity;
        _data[tailIndex] = value;
        _size++;
    }

    /// <summary>Removes and returns the front element. O(1).</summary>
    public int Dequeue()
    {
        // Throw InvalidOperationException when empty -- dequeuing
        // nothing is a state problem, not a bad argument.
        //
        // Otherwise read _data[_head], advance _head to (_head + 1) % Capacity, drop
        // _size by one, return the value. The point of the structure is what is *not*
        // here: no loop, no shifting, nothing proportional to _size. Compare with
        // DynamicArray.RemoveAt(0), which did all three.
        //
        // Leave the vacated slot alone. It keeps its old value until some later
        // Enqueue wraps around and overwrites it, which is harmless for ints and is
        // exactly why Contains has to scan the live range only.
        if(_size == 0) throw new InvalidOperationException();
        int rs = _data[_head];
        _head = (_head + 1) % Capacity;
        _size--;
        return rs;
    }

    /// <summary>Returns the front element without removing it. O(1).</summary>
    public int Peek()
    {
        // Same emptiness check as Dequeue, then return _data[_head]
        // and change nothing.
        if(_size == 0) throw new InvalidOperationException();
        return _data[_head];
    }

    /// <summary>Drops every element. Keeps the buffer.</summary>
    public void Clear()
    {
        // _size = 0, and put _head back to 0 as well.
        //
        // Strictly, leaving _head where it is would also be correct: an empty queue
        // can start anywhere in the ring and the next Enqueue would work from there.
        // Resetting it is the better habit anyway, because it makes a cleared queue
        // indistinguishable from a fresh one, and a state you cannot distinguish is a
        // state you cannot get wrong.
        //
        // Deliberately not reallocating: the buffer already paid for is the buffer
        // the refill after a Clear is about to want.
        _size = 0;
        _head = 0;
    }

    /// <summary>The contents, front first.</summary>
    public int[] ToArray()
    {
        // Allocate int[_size] and fill it by walking logical
        // positions rather than slots: result[i] = _data[(_head + i) % Capacity] for
        // i from 0 to _size - 1.
        //
        // This is the only place the difference between the two orders is visible,
        // and it is the loop the rest of the file is a variation on -- Contains walks
        // it looking for a value, Grow walks it copying into a bigger buffer.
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
        // The same walk as ToArray, returning true on the first
        // match. Scan the live range only: running from 0 to Capacity - 1 instead
        // would find values that were dequeued ages ago and are still lying in
        // vacated slots, which is the bug the "dequeued values are gone" test is
        // looking for.
        int i = 0;
        while (i < _size)
        {
            if(value == _data[(_head + i) % Capacity]) return true;
            i++;
        }
        return false;
    }

    /// <summary>Allocates a bigger buffer and copies the live elements across.</summary>
    private void Grow()
    {
        // New capacity is 1 when Capacity is 0, otherwise
        // Capacity * 2. Allocate it, copy element by element in *logical* order --
        // fresh[i] = _data[(_head + i) % Capacity] -- point _data at the new buffer,
        // then set _head back to 0.
        //
        // That last line is not tidying up. You have just moved the front to slot 0
        // by construction, so leaving _head pointing wherever it used to be makes
        // every later read start in the middle of nowhere.
        //
        // Array.Copy is not enough here, unlike in ArrayStack. A wrapped queue is two
        // separate runs in the buffer, so a single block copy either preserves the
        // wrong order or turns into two calls with three indices to get right. The
        // element loop is slower and obviously correct. Write that one.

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
