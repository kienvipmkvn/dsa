// Dynamic Array (resizable)  [structure]
//
// Idea: a fixed-size array plus a count of how many slots are actually in use.
// Pushing into a full buffer allocates a bigger one, copies everything across, and
// drops the old one. Because each grow doubles the capacity, those expensive copies
// get rarer as the array gets larger -- the cost spread over n pushes is a constant,
// which is what "amortised O(1)" means. This is what java.util.ArrayList does under
// the hood (and List<T> in C#, and std::vector in C++).
//
// Growth policy used here: capacity goes 0 -> 1 -> 2 -> 4 -> 8 -> ... The tests
// assert this exact sequence, so grow to `capacity() == 0 ? 1 : capacity() * 2`.
//
// Time:  pushBack amortised O(1), worst case O(n) on a grow
//        popBack / get / size  O(1)
// Space: O(capacity)
//
// Porting from csharp/Dsa/01-arrays/DynamicArray.cs -- what changes:
//
//   int[] _data                 -> int[] data       nearly identical; Java arrays
//                                                   also know their own length
//   _data.Length                -> data.length      lowercase, and a field not a
//                                                   property
//   int[] _data = []            -> new int[0]       Java has no collection literal
//                                                   for arrays outside an
//                                                   initialiser
//   Count / Capacity / IsEmpty  -> size() / capacity() / isEmpty()   methods, since
//                                                   Java has no properties
//   this[int] { get; set; }     -> get(i) / set(i, v)   no operator overloading
//   InvalidOperationException   -> IllegalStateException
//   ArgumentOutOfRangeException -> IndexOutOfBoundsException
//   garbage collector           -> garbage collector    (same -- nothing to free)
//
// Java is the closest of the six to C# here: both bounds-check every array access
// themselves, so `get` genuinely cannot read past the buffer the way the C++
// operator[] silently can. The negative-index case still needs handling in `at`,
// exactly as in C#.

package dsa.t01_arrays;

public class DynamicArray {
    // Starts as a zero-length array rather than null, so every method can index
    // into it without a null check. The C++ version starts at nullptr instead --
    // and `delete[] nullptr` is explicitly safe, so it needs no special case.
    private int[] data = new int[0];
    private int size = 0;

    /** How many elements are live. */
    public int size() {
        return size;
    }

    /** How many slots the buffer has room for before the next grow. */
    public int capacity() {
        return data.length;
    }

    public boolean isEmpty() {
        return size == 0;
    }

    /** Appends {@code value}, growing the buffer if it is full. */
    public void pushBack(int value) {
        // TODO: if size == capacity(), grow() first, then store into slot `size`
        // and bump it.
        if(size == data.length){
            grow();
        }
        data[size] = value;
        size++;
    }

    /** Removes and returns the last element. Throws if empty. */
    public int popBack() {
        // TODO: throw IllegalStateException when empty, otherwise shrink size by
        // one and return the element that was sitting there. Do not shrink the
        // buffer here -- capacity stays put.
        if(size == 0){
            throw new IllegalStateException();
        }
        int result = data[size - 1];
        size--;
        return result;
    }

    /**
     * Fast-path read. The JVM always bounds-checks array access, so unlike the C++
     * operator[] this cannot be genuinely unchecked -- but note it is checked
     * against capacity, not size, so reading unused capacity gives you a stale 0
     * rather than an exception. That is exactly the hole {@link #at(int)} closes.
     */
    public int get(int index) {
        // TODO: return the slot at `index`.
        return data[index];
    }

    public void set(int index, int value) {
        // TODO: assign into the slot at `index`.
        data[index] = value;
    }

    /** Bounds-checked read. Throws past the end. */
    public int at(int index) {
        // TODO: validate against size (not capacity), then reuse get().
        // Remember index can be negative here -- C++ size_t cannot.
        if(index < 0 || index >= size){
            throw new IndexOutOfBoundsException();
        }
        return data[index];
    }

    /** Allocates a bigger buffer and copies the live elements into it. */
    private void grow() {
        // TODO: new capacity is 1 when capacity() is 0, otherwise capacity() * 2.
        //       allocate new int[newCapacity] -> copy `size` elements across ->
        //       point data at the new buffer.
        // System.arraycopy does the copy in one call, but write the loop first --
        // it is the same loop the C++ version has to write by hand.
        if(capacity() == 0){
            data = new int[1];
            return;
        }

        var newData = new int[data.length * 2];
        for (int i = 0; i < data.length; i++) {
            newData[i] = data[i];
        }
        data = newData;
    }
}
