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
// Go syntax this file needs, for a C#/Java/JS reader
// ---------------------------------------------------
//
// Only what the methods below actually use. Delete this section once it is obvious.
//
// **There is no `public` or `private` -- the first letter decides.** `PushBack` is
// visible outside the package because it is capitalised; `grow`, `data` and `size`
// are not. Visibility is spelling, checked by the compiler. Renaming `grow` to
// `Grow` silently turns an internal helper into public API, and nothing warns you.
// The test file says `package arrays` too, which is why it can reach `a.data` at
// all -- Go's unit of privacy is the package, not the type.
//
// **Methods live outside the struct, attached by a receiver.** The `(a *DynamicArray)`
// before the name is the parameter C# spells `this` and Python spells `self`:
//
//	func (a *DynamicArray) Len() int { return a.size }
//	//   ^^^^^^^^^^^^^^^^ the receiver; `a` is just a name you chose
//
// You write `a.size`, never a bare `size`. The `*` makes it a **pointer receiver**,
// which is what lets a method mutate the array -- a value receiver `(a DynamicArray)`
// gets a *copy*, so `a.size++` inside it would update the copy and vanish on return.
// That is the single most common Go beginner bug, and it fails silently: the code
// compiles, the test just reports the value "not sticking". Every method here uses
// a pointer receiver, including the read-only ones, because mixing the two on one
// type is its own confusion.
//
// **The zero value is usable, so there is no constructor.** `var a DynamicArray`
// gives you `data == nil, size == 0`, and that is already a valid empty array:
// `len(nil slice)` is 0, not a crash. No `new`, no `NewDynamicArray()`, nothing to
// call first. This is why the tests open with `var a DynamicArray` where the C# and
// Python ports need `new DynamicArray()`.
//
// **Types come after names**, and a shared type is written once:
//
//	func (a *DynamicArray) Set(index, value int)   // both are int
//	var newCap int                                 // C#: int newCap;
//
// **`make([]int, n)` is the fixed-size allocation**, the equivalent of `new int[n]`
// -- n slots, all zeroed. Do not confuse it with `append`, which is the thing this
// exercise exists to write by hand. `len(a.data)` is the buffer length; the third
// argument to `make` and the builtin `cap()` are the slice header's own capacity
// field, which this file deliberately ignores in favour of tracking `size` itself.
//
// **`copy(dst, src)` is a builtin** that moves min(len(dst), len(src)) elements and
// returns how many. Write the `for` loop first anyway -- it is the same loop C++
// has to write by hand -- then note in a comment that `copy` replaces it.
//
// **Errors are returned, not thrown.** There is no `try`, no `catch`, no stack
// unwinding. A function that can fail returns one extra value of type `error`:
//
//	func (a *DynamicArray) PopBack() (int, error) {
//		if a.IsEmpty() {
//			return 0, ErrEmpty   // still must supply *some* int
//		}
//		...
//		return value, nil        // nil means success
//	}
//
// Note the failure path has to return a real int as well -- 0 by convention, and
// the caller is expected to check `err` before touching it. `ErrEmpty` is a
// package-level sentinel value created once with `errors.New`, and the tests
// compare with `errors.Is(err, ErrEmpty)` rather than `==` so wrapped errors still
// match. Compare that with `Get`, which returns a bare `int`: it leans on the
// runtime's slice bounds check, which *panics*. Panic is Go's exception, reserved
// for programmer error; anything a caller could reasonably handle is a returned
// error instead.
//
// **`:=` declares and assigns; `var` declares.** `newCap := 1` infers the type.
// `:=` only works inside a function and only when at least one name on the left is
// new. And an **unused local variable is a compile error**, not a warning -- so is
// an unused import. Go will refuse to build over what every other language here
// treats as lint.
//
// **There is no ternary.** `cond ? a : b` does not exist and there is no plan to
// add it. Write the four-line if/else:
//
//	newCap := 1
//	if a.Cap() != 0 {
//		newCap = a.Cap() * 2
//	}
//
// **`++` and `--` are statements, not expressions.** `a.size++` must stand on its
// own line. The JS trick `this.get(--this.#size)` has no Go translation -- you
// decrement first, then read, on two lines. There is also no `--a`, only `a--`.
//
// **`for` is the only loop keyword.** `for i := 0; i < n; i++ { }` is the C-style
// one; `for i := range n { }` counts 0..n-1 (Go 1.22+); `for { }` is `while(true)`.
//
// **Braces are mandatory and the opening one must be on the same line.** `if x { }`
// with no parentheses around `x`; a one-line body still needs braces. Putting `{`
// on the next line is not a style preference -- the compiler inserts a semicolon at
// the end of the previous line and the code breaks.
//
// **gofmt is not optional.** Tabs, not spaces, and the formatting is decided for
// you: run `gofmt -w .` (or let the editor do it on save) and never argue with it.
// `go vet ./...` catches a further layer of real mistakes; run both before the test.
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
	if a.Len() == a.Cap() {
		a.grow()
	}
	a.data[a.size] = value
	a.size++
}

// PopBack removes and returns the last element, or ErrEmpty if there is none.
func (a *DynamicArray) PopBack() (int, error) {
	// TODO: return 0 and ErrEmpty when empty, otherwise shrink a.size by one and
	// return the element that was sitting there. Do not reslice or reallocate the
	// buffer here -- capacity stays put.
	if a.Len() == 0 {
		return 0, ErrEmpty
	}
	rs := a.Get(a.size - 1)
	a.size--
	return rs, nil
}

// Get reads the slot at index. Like the C# indexer it is checked against capacity
// rather than the live count, so reading unused capacity gives you a stale 0 rather
// than an error -- exactly the hole At closes. Out of range it panics, because that
// is the runtime's own slice bounds check doing the work.
func (a *DynamicArray) Get(index int) int {
	// TODO: return the slot at index.
	return a.data[index]
}

// Set writes value into the slot at index.
func (a *DynamicArray) Set(index, value int) {
	// TODO: assign into the slot at index.
	a.data[index] = value
}

// At reads the slot at index, returning ErrOutOfRange if it is not a live element.
func (a *DynamicArray) At(index int) (int, error) {
	// TODO: validate against a.size (not a.Cap()), then reuse Get.
	// Remember index can be negative here -- C++ size_t cannot.
	if index < 0 || index >= a.Len() {
		return 0, ErrOutOfRange
	}
	return a.Get(index), nil
}

// grow allocates a bigger buffer and copies the live elements into it.
func (a *DynamicArray) grow() {
	// TODO: new capacity is 1 when a.Cap() is 0, otherwise a.Cap() * 2.
	//       make([]int, newCap) -> copy a.size elements across -> point a.data at
	//       the new buffer.
	// The builtin copy() does the whole loop in one call, but write the loop first --
	// it is the same loop the C++ version has to write by hand.
	newCap := 1
	if a.Cap() != 0 {
		newCap = 2 * a.Cap()
	}
	newArr := make([]int, newCap)
	// for i := 0; i < a.Len(); i++ {
	// 	newArr[i] = a.data[i]
	// }
	copy(newArr, a.data[:a.size])
	a.data = newArr
}
