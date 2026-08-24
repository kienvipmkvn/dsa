// Dynamic Array (resizable)  [structure]
//
// Idea: a fixed-size buffer plus a count of how many slots are actually in use.
// Pushing into a full buffer allocates a bigger one, copies everything across, and
// drops the old one. Because each grow doubles the capacity, those expensive copies
// get rarer as the array gets larger -- the cost spread over n pushes is a constant,
// which is what "amortised O(1)" means.
//
// The catch in Go: a slice header is *already* (pointer, len, cap) -- it is this
// exact data structure, and `append` already does this exact doubling. So the slice
// below is treated as a raw fixed-size buffer: allocated with `make([]int, n)`,
// written by slot index, never appended to. Capacity is `len(a.data)` and the live
// count is the separate `a.size` field. Deliberately ignoring the `cap` half of the
// slice header is the whole point -- you are writing by hand what append does for
// you.
//
// Growth policy used here: capacity goes 0 -> 1 -> 2 -> 4 -> 8 -> ... The tests
// assert this exact sequence, so grow to `1` when capacity is 0, else `capacity * 2`.
// (Real `append` grows by a smaller factor once slices get large -- worth reading
// the runtime source for once this passes.)
//
// Time:  PushBack amortised O(1), worst case O(n) on a grow
//        PopBack / Get / Len  O(1)
// Space: O(capacity)
//
// Porting from csharp/Dsa/01-arrays/DynamicArray.cs -- what changes:
//
//   int[] _data                 -> data []int        a slice used as a flat buffer
//   _data.Length                -> len(a.data)
//   Count / Capacity / IsEmpty  -> Len() / Cap() / IsEmpty()
//   this[int] { get; set; }     -> Get(i) / Set(i, v)   no operator overloading
//   public / private            -> Exported / unexported by first letter's case
//   throw new InvalidOperation.. -> return ErrEmpty        errors are values here:
//   throw new ArgumentOutOfRange -> return ErrOutOfRange   returned, not thrown, so
//                                                         the signatures change too
//   garbage collector           -> garbage collector    (same -- nothing to free)
//
// The error model is the real lesson. C#, C++, Java, Python and JS all signal
// failure by unwinding the stack; Go returns it as an ordinary second value that
// the caller cannot silently ignore. That is why PopBack and At return (int, error)
// while Get and Set do not -- Get leans on the runtime's own slice bounds check,
// which panics, the same way the C# indexer leans on the CLR's.
//
// The zero value is usable on purpose: `var a DynamicArray` is a valid empty array,
// because a nil slice has len 0 and appending is never involved. No constructor
// needed -- another idiom with no C# counterpart.

package arrays

import "errors"

var (
	// ErrEmpty is returned by PopBack when there is nothing left to remove.
	ErrEmpty = errors.New("dynamic array is empty")
	// ErrOutOfRange is returned by At when the index is not a live element.
	ErrOutOfRange = errors.New("index out of range")
)

// DynamicArray is a resizable array of ints. The zero value is ready to use.
type DynamicArray struct {
	data []int // the buffer; len(data) is the capacity, not the element count
	size int   // how many slots of data are live
}

// Len reports how many elements are live.
func (a *DynamicArray) Len() int {
	return a.size
}

// Cap reports how many slots the buffer has room for before the next grow.
func (a *DynamicArray) Cap() int {
	return len(a.data)
}

// IsEmpty reports whether there are no live elements.
func (a *DynamicArray) IsEmpty() bool {
	return a.size == 0
}

// PushBack appends value, growing the buffer if it is full.
func (a *DynamicArray) PushBack(value int) {
	// TODO: if a.size == a.Cap(), grow() first, then store into slot a.size and
	// bump the size.
	panic("TODO: implement PushBack")
}

// PopBack removes and returns the last element, or ErrEmpty if there is none.
func (a *DynamicArray) PopBack() (int, error) {
	// TODO: return 0 and ErrEmpty when empty, otherwise shrink a.size by one and
	// return the element that was sitting there. Do not reslice or reallocate the
	// buffer here -- capacity stays put.
	panic("TODO: implement PopBack")
}

// Get reads the slot at index. Like the C# indexer it is checked against capacity
// rather than the live count, so reading unused capacity gives you a stale 0 rather
// than an error -- exactly the hole At closes. Out of range it panics, because that
// is the runtime's own slice bounds check doing the work.
func (a *DynamicArray) Get(index int) int {
	// TODO: return the slot at index.
	panic("TODO: implement Get")
}

// Set writes value into the slot at index.
func (a *DynamicArray) Set(index, value int) {
	// TODO: assign into the slot at index.
	panic("TODO: implement Set")
}

// At reads the slot at index, returning ErrOutOfRange if it is not a live element.
func (a *DynamicArray) At(index int) (int, error) {
	// TODO: validate against a.size (not a.Cap()), then reuse Get.
	// Remember index can be negative here -- C++ size_t cannot.
	panic("TODO: implement At")
}

// grow allocates a bigger buffer and copies the live elements into it.
func (a *DynamicArray) grow() {
	// TODO: new capacity is 1 when a.Cap() is 0, otherwise a.Cap() * 2.
	//       make([]int, newCap) -> copy a.size elements across -> point a.data at
	//       the new buffer.
	// The builtin copy() does the whole loop in one call, but write the loop first --
	// it is the same loop the C++ version has to write by hand.
	panic("TODO: implement grow")
}
