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

Python syntax this file needs, for a C#/Java/JS reader
------------------------------------------------------

Only what the methods below actually use. Delete this section once it is obvious.

**Blocks are indentation, not braces.** A ``def``/``if``/``for`` line ends in a
colon and everything indented under it is the body. Four spaces, consistently.
Unlike the other five languages, getting the indentation wrong changes what the
code *means* rather than just how it looks -- a ``return`` one level out is a
different program, not a formatting nit.

**``self`` is explicit and mandatory.** Every method takes the instance as its
first parameter, and you write ``self._size`` -- never a bare ``_size``. C# and
Java let you drop ``this``; here dropping ``self`` does not fail loudly, it just
creates an unrelated local variable, so a missing ``self.`` looks like the value
"not sticking".

**There is no ``private``.** A single leading underscore (``_data``, ``_grow``)
is a convention meaning "internal", enforced by nothing. JS ``#data`` genuinely
cannot be read from outside the class; ``self._data`` can be read by anyone who
asks. The underscore is a sign, not a lock.

**``@property`` turns a method into an attribute read.** ``capacity`` is written
with ``def`` but called as ``a.capacity`` -- no parentheses. That is why the test
says ``a.capacity`` but ``a.is_empty()``: one is a property, one is a plain
method. Adding parentheses to a property does not error where you wrote it; it
tries to *call the int that came back* and raises ``TypeError`` instead.

**Dunder ("double underscore") methods hook the built-in syntax.** They are how
Python spells C#'s ``Count`` and ``this[int]`` indexer::

    def __len__(self)                 makes  len(a)      work
    def __getitem__(self, index)      makes  a[index]    work
    def __setitem__(self, index, v)   makes  a[index]=v  work

You never call ``a.__len__()`` yourself -- you write ``len(a)`` and Python routes
it. Inside the class, ``len(self)`` works too and reads better than
``self._size`` when you mean "the public count".

**``[0] * n`` is the fixed-size allocation**, the equivalent of ``new int[n]``.
The repetition copies the *value* n times, which is exactly what you want for
ints -- but note ``[[]] * 3`` gives you three references to one list, the same
shared-reference trap that made the JS ``fill()`` bug so confusing.

**``raise`` instead of ``throw``, and no ``new``**::

    raise IndexError("pop from empty array")

**There is no ``++`` or ``--``.** Use ``self._size += 1`` and ``-= 1``. And
``+=`` is a *statement*, not an expression: JS lets you write
``this.set(this.#size++, value)`` in one go, Python makes you bump the size on
its own line, before or after the store as the logic requires.

**The conditional expression reads value-first**, the opposite order to C#::

    new_capacity = 1 if self.capacity == 0 else self.capacity * 2
    # C#:        var newCapacity = Capacity == 0 ? 1 : Capacity * 2;

**``for i in range(n)``** counts ``0`` to ``n - 1`` -- the direct translation of
``for (int i = 0; i < n; i++)``. ``range(a, b)`` counts ``a`` to ``b - 1``.

**Type annotations are documentation.** ``index: int`` and ``-> None`` are not
checked at runtime; Python will happily pass a string. The editor reads them.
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
        if len(self) == self.capacity:
            self._grow()
        self._data[self._size] = value
        self._size += 1

    def pop_back(self) -> int:
        """Remove and return the last element. Raises IndexError if empty."""
        # TODO: raise IndexError when empty, otherwise shrink the size by one and
        # return the element that was sitting there. Do not shrink the buffer --
        # capacity stays put.
        if self.is_empty():
            raise IndexError("pop from empty array")
        rs = self[self._size - 1]
        self._size -= 1
        return rs

    def __getitem__(self, index: int) -> int:
        """Fast-path read.

        Like the C# indexer this is checked against *capacity*, not count -- the
        list does that for us. Reading unused capacity gives you a stale 0 rather
        than an error, which is exactly the hole `at` closes.
        """
        # TODO: return the slot at `index`.
        return self._data[index]

    def __setitem__(self, index: int, value: int) -> None:
        # TODO: assign into the slot at `index`.
        self._data[index] = value

    def at(self, index: int) -> int:
        """Bounds-checked read. Raises IndexError past the end."""
        # TODO: validate against len(self) (not capacity), then reuse __getitem__.
        # Remember index can be negative here, and unlike C++ size_t a negative
        # index will not blow up on its own -- the list would happily wrap it.
        if index < 0 or index >= len(self):
            raise IndexError("index out of range")
        return self[index]

    def _grow(self) -> None:
        """Allocate a bigger buffer and copy the live elements into it."""
        # TODO: new capacity is 1 when capacity is 0, otherwise capacity * 2.
        #       allocate [0] * new_capacity -> copy self._size elements across ->
        #       point self._data at the new buffer.
        # The GC reclaims the old buffer; in C++ this is where you delete[] it.

        new_capacity = 1 if self.capacity == 0 else self.capacity * 2
        new_data = [0] * new_capacity
        for i in range(self._size):
            new_data[i] = self._data[i]
        self._data = new_data
