// Dynamic Array (resizable)  [structure]
//
// Idea: a fixed-size buffer plus a count of how many slots are actually in use.
// Pushing into a full buffer allocates a bigger one, copies everything across,
// and drops the old one. Because each grow doubles the capacity, those expensive
// copies get rarer as the array gets larger -- the cost spread over n pushes is a
// constant, which is what "amortised O(1)" means.
//
// The catch in JavaScript: `Array` is already resizable *and* sparse -- writing
// `a[100]` on a 2-element array just works and silently stretches it. So the
// buffer below is only ever created at a chosen length with `new Array(n).fill(0)`
// and written by slot index; never `push`, never `length =`. `capacity` is
// `this.#data.length`; `count` is the separate `#size`. That is the same split C#
// has between `_data.Length` and `_size`.
//
// Growth policy used here: capacity goes 0 -> 1 -> 2 -> 4 -> 8 -> ... The tests
// assert this exact sequence, so grow to `capacity === 0 ? 1 : capacity * 2`.
//
// Time:  pushBack amortised O(1), worst case O(n) on a grow
//        popBack / get / count  O(1)
// Space: O(capacity)
//
// Porting from csharp/Dsa/01-arrays/DynamicArray.cs -- what changes:
//
//   int[] _data                 -> #data, a private field on the class
//   _data.Length                -> this.#data.length
//   Count / Capacity / IsEmpty  -> get count() / get capacity() / get isEmpty()
//   this[int] { get; set; }     -> get(i) / set(i, v)   JS cannot overload []
//                                  without a Proxy, and a Proxy would hide the
//                                  very indexing work this exercise is about
//   InvalidOperationException   -> RangeError
//   ArgumentOutOfRangeException -> RangeError
//   garbage collector           -> garbage collector    (same -- nothing to free)
//
//   Two hazards with no C# counterpart. Reading past the end of a JS array gives
//   you `undefined` instead of throwing, so `get` cannot lean on the runtime the
//   way the C# indexer leans on the CLR's bounds check. And negative indexes are
//   simply object keys here -- `buffer[-1]` reads a property named "-1" and
//   yields undefined -- so `at` has to reject them itself.

class DynamicArray {
  // Starts as a zero-length array rather than null, so every method can index
  // into it without a null check -- same reason as the C# and C++ versions.
  #data = [];
  #size = 0;

  /** How many elements are live. */
  get count() {
    return this.#size;
  }

  /** How many slots the buffer has room for before the next grow. */
  get capacity() {
    return this.#data.length;
  }

  get isEmpty() {
    return this.#size === 0;
  }

  /** Appends `value`, growing the buffer if it is full. */
  pushBack(value) {
    // TODO: if this.#size === this.capacity, #grow() first, then store into slot
    // this.#size and bump the size.
    if(this.#size === this.capacity){
      this.#grow();
    }
    this.set(this.#size++, value)
  }

  /** Removes and returns the last element. Throws RangeError if empty. */
  popBack() {
    // TODO: throw a RangeError when empty, otherwise shrink the size by one and
    // return the element that was sitting there. Do not shrink the buffer here --
    // capacity stays put.
    if(this.count === 0){
      throw RangeError();
    }
    return this.get(--this.#size);
  }

  /**
   * Fast-path read. Checked against capacity rather than count, so reading unused
   * capacity gives you a stale 0 rather than an error -- exactly the hole `at`
   * closes. Note JS will not check anything for you: past the end you get
   * `undefined`, not an exception.
   */
  get(index) {
    // TODO: return the slot at `index`.
    return this.#data[index];
  }

  set(index, value) {
    // TODO: assign into the slot at `index`.
    this.#data[index] = value;
  }

  /** Bounds-checked read. Throws RangeError past the end. */
  at(index) {
    // TODO: validate against this.count (not capacity), then reuse get().
    // Remember index can be negative here, and the buffer would not object --
    // it would just hand back undefined.
    if(index < 0 || index >= this.count){
      throw RangeError();
    }
    return this.get(index);
  }

  /** Allocates a bigger buffer and copies the live elements into it. */
  #grow() {
    // TODO: new capacity is 1 when capacity is 0, otherwise capacity * 2.
    //       allocate new Array(newCapacity).fill(0) -> copy this.#size elements
    //       across -> point this.#data at the new buffer.
    // The GC reclaims the old buffer; in C++ this is where you delete[] it, and
    // the order matters -- copy before you free.
    const newCapacity = this.capacity === 0 ? 1 : this.capacity * 2;
    let newArr = new Array(newCapacity).fill(0);
    for (let i = 0; i < this.#data.length; i++) {
      newArr[i] = this.#data[i];
    }
    this.#data = newArr;
  }
}

module.exports = { DynamicArray };
