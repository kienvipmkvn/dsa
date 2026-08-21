// Dynamic Array (resizable)  [structure]
//
// Idea: a fixed-size array plus a count of how many slots are actually in use.
// Pushing into a full buffer allocates a bigger one, copies everything across, and
// drops the old one. Because each grow doubles the capacity, those expensive copies
// get rarer as the array gets larger -- the cost spread over n pushes is a constant,
// which is what "amortised O(1)" means. This is what List<T> does under the hood
// (and std::vector in C++).
//
// Growth policy used here: capacity goes 0 -> 1 -> 2 -> 4 -> 8 -> ... The tests
// assert this exact sequence, so grow to `_data.Length == 0 ? 1 : _data.Length * 2`.
//
// Time:  PushBack amortised O(1), worst case O(n) on a grow
//        PopBack / this[] / Count  O(1)
// Space: O(Capacity)
//
// Porting this to cpp/01-arrays/dynamic-array.hpp afterwards -- what changes:
//
//   int[] _data              -> int *data_          bare pointer; `new int[n]`, `delete[] p`
//   _data.Length             -> a capacity_ field   a pointer does not know its own length
//   int index                -> std::size_t index   unsigned, so `_size - 1` at size 0 wraps
//                                                   to a huge number instead of going negative
//   garbage collector        -> ~DynamicArray()     the destructor must delete[] the buffer
//   this[int] { get; set; }  -> int &operator[]     returns a reference to the slot itself
//   ArgumentOutOfRange...    -> std::out_of_range
//   Count / Capacity / IsEmpty -> size() / capacity() / empty()

namespace Dsa.Arrays;

public class DynamicArray
{
    // Starts as a zero-length array rather than null, so every method can index into
    // it without a null check. The C++ version starts at nullptr instead -- and
    // `delete[] nullptr` is explicitly safe, so it needs no special case either.
    private int[] _data = [];
    private int _size;

    /// <summary>How many elements are live.</summary>
    public int Count => _size;

    /// <summary>How many slots the buffer has room for before the next grow.</summary>
    public int Capacity => _data.Length;

    public bool IsEmpty => _size == 0;

    /// <summary>Appends <paramref name="value"/>, growing the buffer if it is full.</summary>
    public void PushBack(int value)
    {
        // TODO: if _size == Capacity, Grow() first, then store and bump _size.
        if(_size == Capacity){
            this.Grow();
        }
        _data[_size] = value;
        _size++;
    }

    /// <summary>Removes and returns the last element. Throws if empty.</summary>
    public int PopBack()
    {
        // TODO: throw InvalidOperationException when IsEmpty, otherwise shrink _size
        // by one and return the element that was sitting there. Do not shrink the
        // buffer here -- capacity stays put.
        if(IsEmpty){
            throw new InvalidOperationException();
        }

        int rs = _data[_size - 1];
        _size--;
        return rs;
    }

    /// <summary>
    /// Fast-path access. C# always bounds-checks the underlying array, so unlike the
    /// C++ operator[] this cannot be genuinely unchecked -- but note it is checked
    /// against Capacity, not Count, so reading unused capacity gives you a stale 0
    /// rather than an exception. That is exactly the hole At() closes.
    /// </summary>
    public int this[int index]
    {
        // TODO: return / assign the slot at `index`.
        get => _data[index];
        set => _data[index] = value;
    }

    /// <summary>Bounds-checked access. Throws past the end.</summary>
    public int At(int index)
    {
        // TODO: validate against Count (not Capacity), then reuse the indexer.
        // Remember index can be negative here -- C++ size_t cannot.
        if(index >= _size || index < 0){
            throw new ArgumentOutOfRangeException();
        }

        return this[index];
    }

    /// <summary>Allocates a bigger buffer and copies the live elements into it.</summary>
    private void Grow()
    {
        // TODO: new capacity is 1 when Capacity is 0, otherwise Capacity * 2.
        //       allocate -> copy _size elements across -> point _data at the new one.
        // The GC reclaims the old buffer; in C++ this is where you delete[] it, and
        // the order matters -- copy before you free.

        if(Capacity == 0){
            _data = new int[1];
            return;
        }

        int[] newArr = new int[Capacity * 2];
        for(int i = 0; i <= _size - 1; i++){
            newArr[i] = _data[i];
        }
        _data = newArr;
    }
}
