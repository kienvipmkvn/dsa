// Stack (array-backed)  [structure]
//
// A buffer plus a count, with "the top" defined as the last used slot:
//
//     _data:  [10][20][30][ ][ ]      _size = 3
//                       ^
//                       top = _data[_size - 1]
//
// Push writes at _size and increments; Pop decrements and reads. Neither moves any
// other element, which is the entire reason this is the default stack: it is a
// DynamicArray that only ever touches the cheap end.
//
// It is worth being precise about why the array wins here. DynamicArray's expensive
// operations were the ones that shifted elements -- insert or remove near the front,
// O(n) each. A stack never does either. So the only cost left is the occasional grow,
// which doubling amortises away, and in exchange every element sits next to its
// neighbour in memory, which the CPU cache rewards heavily. In practice an array
// stack beats a linked one by a wide margin even though both are "O(1)".
//
// Growth policy is the same as DynamicArray: 0 -> 1 -> 2 -> 4 -> 8 -> ... and the
// tests assert that exact sequence.
//
// Note what does NOT happen: the buffer never shrinks. Pop leaves capacity alone,
// and so does Clear. A stack that shrank on pop would thrash if you sat at the
// boundary pushing and popping the same element -- grow, copy, shrink, copy, grow.
// Holding on to memory you have already paid for is the right call.
//
// Time:  Push amortised O(1) (worst case O(n) on a grow), Pop / Peek / Count O(1)
//        ToArray / Contains O(n)
// Space: O(Capacity) -- one int per slot, nothing per element beyond that
//
// Could this just wrap DynamicArray? Yes, and in production code it probably should
// -- Push is PushBack, Pop is PopBack, and there would be no buffer code here at
// all. It is written out longhand instead because the buffer arithmetic is the thing
// being practised. MinStack, further down the chapter, is where composition is the
// point and gets used.

namespace Dsa.Stacks;

public sealed class ArrayStack : IStack
{
    // Zero-length rather than null, so every method can index without a null check.
    private int[] _data = [];
    private int _size;

    public int Count => _size;

    /// <summary>
    /// Slots available before the next grow. Not part of IStack -- LinkedStack has
    /// no such concept -- but exposed here because the growth sequence is a real
    /// property of this implementation and the tests pin it down.
    /// </summary>
    public int Capacity => _data.Length;

    public bool IsEmpty => _size == 0;

    /// <summary>Puts <paramref name="value"/> on top. Amortised O(1).</summary>
    public void Push(int value)
    {
        // If _size == Capacity, Grow() first. Then write the value
        // into slot _size and bump _size. Two lines once the grow is out of the way
        // -- compare that with LinkedStack.Push, which has to allocate.
        if (_size == Capacity)
        {
            Grow();
        }

        _data[_size] = value;
        _size++;
    }

    /// <summary>Removes and returns the top element. O(1).</summary>
    public int Pop()
    {
        // Throw InvalidOperationException when empty -- popping
        // nothing is a state problem, not a bad argument, same split DynamicArray
        // and the linked lists use. Otherwise read _data[_size - 1], drop _size by
        // one, and return it. Do not touch the buffer: the slot keeps its old value
        // and gets overwritten by the next Push, which is harmless for ints and
        // exactly what you would have to think harder about if this held references.
        if (_size == 0) throw new InvalidOperationException();
        var rs = _data[_size - 1];
        _size--;
        return rs;
    }

    /// <summary>Returns the top element without removing it. O(1).</summary>
    public int Peek()
    {
        // Same emptiness check as Pop, then return _data[_size - 1]
        // without changing anything.
        if (_size == 0) throw new InvalidOperationException();
        var rs = _data[_size - 1];
        return rs;
    }

    /// <summary>Drops every element. Keeps the buffer.</summary>
    public void Clear()
    {
        // Setting _size to 0 is genuinely all of it -- the stale
        // values above the new top are unreachable through every public path there
        // is. Deliberately not reallocating: see the note at the top of the file.
        _size = 0;
    }

    /// <summary>The contents, bottom first.</summary>
    public int[] ToArray()
    {
        // The live elements are already in bottom-to-top order in
        // _data, so this is a straight copy of the first _size slots into a new
        // int[_size]. It is the one place ArrayStack has an easier job than
        // LinkedStack, which has to fill its result backwards.
        var rs = new int[_size];
        //Array.Copy(_data, rs, _size);
        int i = 0;
        while(_size > i)
        {
            rs[i] = _data[i];
            i++;
        }
        return rs;
    }

    public bool Contains(int value)
    {
        // Scan the live range only -- 0 .. _size - 1. Scanning to
        // _data.Length instead would find values that were popped ages ago, which is
        // the bug the "popped values are gone" test is looking for.
        int i = 0;
        while (i < _size)
        {
            if (_data[i] == value) return true;
            i++;
        }
        return false;
    }

    /// <summary>Allocates a bigger buffer and copies the live elements across.</summary>
    private void Grow()
    {
        // New capacity is 1 when Capacity is 0, otherwise
        // Capacity * 2. Allocate, copy _size elements over, point _data at the new
        // buffer. Identical to DynamicArray.Grow -- if it feels like typing it out
        // twice, that is because a real ArrayStack would have wrapped DynamicArray
        // instead of doing this.
        if(_data.Length == 0)
        {
            _data = new int[1];
            return;
        }
        var newArr = new int[_size * 2];
        Array.Copy(_data, newArr, _size);
        _data = newArr;
    }
}
