"""Dynamic Array (resizable)  [structure]

Idea: a fixed-size buffer plus a count of how many slots are actually in use.
Pushing into a full buffer allocates a bigger one, copies everything across, and
drops the old one. Because each grow doubles the capacity, those expensive copies
get rarer as the array gets larger -- the cost spread over n pushes is a constant,
which is what "amortised O(1)" means.

The catch in Python: ``list`` is *already* a dynamic array, so calling ``append``
here would just delegate to CPython's own version of this exercise and teach you
nothing. So the list below is treated as a **fixed-size buffer**: it is created at
a chosen length with ``[0] * n``, written to by slot index, and never appended to
or resized in place. ``capacity`` is ``len(self._data)``; ``len(self)`` is
``self._size``. That is the same split C# has between ``_data.Length`` and
``_size``.

Growth policy used here: capacity goes 0 -> 1 -> 2 -> 4 -> 8 -> ... The tests
assert this exact sequence, so grow to ``1 if capacity == 0 else capacity * 2``.

Time:  push_back amortised O(1), worst case O(n) on a grow
       pop_back / __getitem__ / len  O(1)
Space: O(capacity)

Porting from csharp/Dsa/01-arrays/DynamicArray.cs -- what changes:

  int[] _data                 -> list[int] used as a fixed buffer, [0] * n
  _data.Length                -> len(self._data)
  Count                       -> __len__            so len(a) works
  Capacity / IsEmpty          -> capacity property / is_empty()
  this[int] { get; set; }     -> __getitem__ / __setitem__
  InvalidOperationException   -> IndexError         ("pop from empty array")
  ArgumentOutOfRangeException -> IndexError
  garbage collector           -> garbage collector  (same -- nothing to free)

  One hazard with no C# counterpart: Python's negative indexes. ``buffer[-1]``
  is legal and silently reads from the end rather than raising, so ``at`` has to
  reject ``index < 0`` explicitly -- exactly like the C# version, but for the
  opposite reason (there it would throw on its own, here it would *not*).
"""


class DynamicArray:
    # A list of length 0 rather than None, so every method can index into it
    # without a None check -- the same reason the C# version starts at `[]` and
    # the C++ one at nullptr.
    def __init__(self) -> None:
        self._data: list[int] = []
        self._size: int = 0

    def __len__(self) -> int:
        """How many elements are live."""
        return self._size

    @property
    def capacity(self) -> int:
        """How many slots the buffer has room for before the next grow."""
        return len(self._data)

    def is_empty(self) -> bool:
        return self._size == 0

    def push_back(self, value: int) -> None:
        """Append `value`, growing the buffer if it is full."""
        # TODO: if self._size == self.capacity, _grow() first, then store into
        # slot self._size and bump the size.
        raise NotImplementedError("TODO: implement push_back")

    def pop_back(self) -> int:
        """Remove and return the last element. Raises IndexError if empty."""
        # TODO: raise IndexError when empty, otherwise shrink the size by one and
        # return the element that was sitting there. Do not shrink the buffer --
        # capacity stays put.
        raise NotImplementedError("TODO: implement pop_back")

    def __getitem__(self, index: int) -> int:
        """Fast-path read.

        Like the C# indexer this is checked against *capacity*, not count -- the
        list does that for us. Reading unused capacity gives you a stale 0 rather
        than an error, which is exactly the hole `at` closes.
        """
        # TODO: return the slot at `index`.
        raise NotImplementedError("TODO: implement __getitem__")

    def __setitem__(self, index: int, value: int) -> None:
        # TODO: assign into the slot at `index`.
        raise NotImplementedError("TODO: implement __setitem__")

    def at(self, index: int) -> int:
        """Bounds-checked read. Raises IndexError past the end."""
        # TODO: validate against len(self) (not capacity), then reuse __getitem__.
        # Remember index can be negative here, and unlike C++ size_t a negative
        # index will not blow up on its own -- the list would happily wrap it.
        raise NotImplementedError("TODO: implement at")

    def _grow(self) -> None:
        """Allocate a bigger buffer and copy the live elements into it."""
        # TODO: new capacity is 1 when capacity is 0, otherwise capacity * 2.
        #       allocate [0] * new_capacity -> copy self._size elements across ->
        #       point self._data at the new buffer.
        # The GC reclaims the old buffer; in C++ this is where you delete[] it.
        raise NotImplementedError("TODO: implement _grow")
