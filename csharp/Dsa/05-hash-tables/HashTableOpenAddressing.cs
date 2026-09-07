// Hash Table (open addressing)  [structure]
//
// The second answer to "what if two keys want the same slot?", and it is the opposite
// of the first: there are no chains, no nodes, and no second place to put anything.
// Every entry lives directly in the array. If the slot a key wants is taken, the key
// goes somewhere else in the *same array* -- it walks forward until it finds a free
// slot. That walk is a **probe sequence**, and this file uses the simplest one there
// is: try the next slot, and the next, wrapping at the end. Linear probing.
//
//     put "dog" (bucket 3)     put "emu" (bucket 3, taken)   put "fox" (bucket 5, taken)
//
//     [ ][ ][ ][dog][ ][ ]     [ ][ ][ ][dog][emu][ ]        [ ][ ][ ][dog][emu][fox]
//                ^                        ^   ^                            probed twice
//                its bucket               taken, so try 4
//
// Finding a key is the same walk: go to its bucket, and step forward comparing keys
// until you find it -- or until you hit an **empty** slot, which is what proves the
// key is not there. That last part is the whole structure in one sentence, and it is
// why Remove is hard.
//
// Why this exists when chaining already worked
// --------------------------------------------
// Everything is in one flat array. No node per entry, so no allocation per insert and
// no pointer chasing on lookup -- and, much more importantly, a probe sequence walks
// *adjacent memory*, which the CPU cache is extremely good at. Following a chain of
// nodes scattered across the heap is a cache miss per step. In practice open
// addressing is comfortably faster at low load factors, which is why almost every
// modern standard library uses it. (C#'s Dictionary is the notable exception; it
// chains, but into a flat array rather than into allocated nodes.)
//
// The price is that it degrades much worse. Chaining at load factor 0.9 has chains
// averaging just under one. Linear probing at 0.9 has probe sequences averaging about
// fifty, because full slots cluster: any key landing anywhere in a run has to walk to
// the end of it, which makes the run longer, which makes the next one worse. That
// feedback loop is called **primary clustering**, and it is why the load factor
// threshold matters far more here than it did in the last file.
//
// Remove, and the tombstone
// -------------------------
// This is the hard part of the chapter and the reason the item exists.
//
// A lookup stops when it hits an empty slot. So if Remove simply empties the slot it
// removed from, it can cut a probe sequence in half:
//
//     [ ][ ][ ][dog][emu][fox]      remove "emu" by emptying slot 4
//     [ ][ ][ ][dog][ E ][fox]      now look up "fox": bucket 5? no -- bucket 3.
//                                   Start at 3: "dog", no. Slot 4: EMPTY, so stop.
//                                   "fox" is not found, and it is sitting right there.
//
// Nothing is corrupted, nothing throws, and the table quietly loses entries. It is
// exactly the kind of bug that survives a hand-written test suite, which is why the
// mixed-traffic case in this chapter is worth more than everything else in it.
//
// The fix is a third slot state. A removed slot is not Empty, it is **Deleted** -- a
// tombstone. A tombstone says "nothing lives here, but keep walking":
//
//     lookup  passes over a tombstone and carries on
//     insert  may reuse a tombstone -- but only after checking the rest of the
//             sequence, because the key might already exist further along
//
//     _slots:  [ E ][ E ][ E ][dog][ D ][fox]      D = tombstone, E = empty
//
// And that creates the second problem. Tombstones never go away on their own, so a
// table that has a million puts and removes at a steady size fills up with them.
// Lookups still walk them, so every operation gets slower even though Count never
// changed. The fix is to count them: _used is occupied *plus* deleted, and it is
// _used -- not _count -- that decides when to rehash. A rehash rebuilds the array
// from the live entries only, and every tombstone evaporates.
//
// That distinction is the single most important line in this file. A table that grows
// on _count alone passes every correctness test in the suite and degrades to O(n)
// under exactly the workload it is meant to be good at.
//
// The classic bugs, and which test catches each
// ---------------------------------------------
//   * Remove empties the slot instead of tombstoning it. Caught by
//     RemovingBreaksNoOtherKeysProbeSequence, and everywhere in the mixed-traffic run.
//   * A lookup stops at a tombstone. Same failure from the other direction, same test.
//   * Put reuses the first tombstone it sees without finishing the probe, so a key
//     that already exists further along gets a second entry. Caught by
//     PutOverAKeyThatMovedPastATombstone.
//   * The rehash trigger uses _count. Caught by TombstonesAreReclaimedByGrowing,
//     which churns the table and then checks the tombstone count actually came down.
//   * No free slot is ever guaranteed, so a lookup for an absent key wraps around
//     forever. This is an infinite loop, not an exception, and it is why the load
//     factor threshold is a correctness requirement here and only a performance one
//     in the chaining file. HashTableOpenAddressingTests overrides AssertMatches to
//     assert Count &lt; Capacity after literally every operation in the shared suite.
//
// Time:  Put / Get / TryGet / ContainsKey / Remove   O(1) average, O(n) worst case
//        Keys / Clear                                O(Capacity)
// Space: O(Capacity) -- one slot per bucket and nothing else. No nodes, no pointers,
//        no per-entry allocation. The whole table is one contiguous block.
//
// Porting this to C++
// -------------------
//   * No nodes means no destructor, no deleted copy constructor and no delete: the
//     std::vector of slots owns everything. This is the only structure since chapter 1
//     where the C++ file is *shorter* than the C# one, and it is worth noticing why.
//   * The slot state is an enum class there, which -- unlike a C# enum -- will not
//     implicitly convert to an int, so a switch that forgets a case gets a warning.
//   * An empty slot has no key. C# uses a null string reference; C++ has no null
//     std::string, so the state field is the only thing that says whether the key
//     field means anything. That is true in C# too, and relying on the state rather
//     than on a null check is the better habit in both.

namespace Dsa.HashTables;

/// <summary>
/// A hash table that resolves collisions by probing: colliding keys walk forward to
/// the next free slot in the same array.
/// </summary>
public sealed class HashTableOpenAddressing : IHashTable
{
    /// <summary>
    /// What is in a slot. Three states, not two -- see the tombstone discussion at
    /// the top of the file.
    /// </summary>
    private enum SlotState : byte
    {
        /// <summary>Never used. A probe stops here: the key is not in the table.</summary>
        Empty = 0,

        /// <summary>Holds a live entry.</summary>
        Occupied = 1,

        /// <summary>Held an entry that was removed. A probe walks straight past.</summary>
        Deleted = 2,
    }

    private struct Slot
    {
        public SlotState State;

        /// <summary>Meaningless unless State is Occupied.</summary>
        public string? Key;

        /// <summary>Meaningless unless State is Occupied.</summary>
        public int Value;
    }

    private const int DefaultCapacity = 8;

    /// <summary>
    /// Grow once (_used + 1) / Capacity would exceed this. Lower than the chaining
    /// table's, and deliberately: primary clustering makes 0.75 already slow here,
    /// and the array is cheap because there are no nodes to go with it.
    /// </summary>
    private const double MaxLoadFactor = 0.5;

    private Slot[] _slots;

    /// <summary>Live entries. What Count reports.</summary>
    private int _count;

    /// <summary>
    /// Slots that are not Empty -- live entries plus tombstones. The number that
    /// decides when to rehash, and the reason this class has two counters instead of
    /// one. See the top of the file.
    /// </summary>
    private int _used;

    public HashTableOpenAddressing() : this(DefaultCapacity)
    {
    }

    /// <summary>
    /// A table with a chosen starting capacity. Written out: a guard and an
    /// allocation, no part of which is the exercise. It exists so the tests can force
    /// collisions by making the table too small for what goes into it.
    /// </summary>
    public HashTableOpenAddressing(int capacity)
    {
        if (capacity < 1)
        {
            throw new ArgumentOutOfRangeException(nameof(capacity), capacity, "capacity must be at least 1");
        }

        _slots = new Slot[capacity];
    }

    public int Count => _count;

    public int Capacity => _slots.Length;

    public bool IsEmpty => _count == 0;

    /// <summary>
    /// How many slots hold tombstones. Not part of IHashTable -- chaining has no such
    /// concept -- and here so that HashTableOpenAddressingTests can prove that a
    /// churned table actually reclaims them rather than silently filling up.
    /// </summary>
    public int Tombstones => _used - _count;

    /// <summary>
    /// Fraction of slots that are not free. Note that this counts tombstones: they
    /// occupy the array and slow down every probe, so for the purpose of deciding
    /// when to grow they are just as bad as live entries.
    /// </summary>
    public double LoadFactor => (double)_used / _slots.Length;

    /// <summary>
    /// Stores <paramref name="value"/> under <paramref name="key"/>, replacing any
    /// existing value. Amortised O(1).
    /// </summary>
    public void Put(string key, int value)
    {
        if((_used + 1) > _slots.Length * MaxLoadFactor)
        {
            Rehash();
        }

        var slotIndex = Hashing.BucketOf(key, _slots.Length);
        var firstTombStone = -1;
        var index = slotIndex;
        for(int i = 0; i < _slots.Length; i++)
        {
            index = (slotIndex + i) % _slots.Length;
            if(_slots[index].Key == key && _slots[index].State == SlotState.Occupied)
            {
                _slots[index].Value = value;
                return;
            }
            if(_slots[index].State == SlotState.Deleted && firstTombStone == -1)
            {
                firstTombStone = index;
            }
            if(_slots[index].State == SlotState.Empty)
            {
                break;
            }
        }
        if(firstTombStone != -1) index = firstTombStone;
        _slots[index].Key = key;
        _slots[index].Value = value;
        if(_slots[index].State == SlotState.Empty)
        {
            _used++;
        }
        _slots[index].State = SlotState.Occupied;
        _count++;
    }

    /// <summary>The value stored under <paramref name="key"/>.</summary>
    public int Get(string key)
    {
        int index = FindIndex(key);
        if (index < 0)
        {
            throw new KeyNotFoundException($"no entry for key '{key}'");
        }

        return _slots[index].Value;
    }

    /// <summary>The value under <paramref name="key"/>, if there is one.</summary>
    public bool TryGet(string key, out int value)
    {
        int index = FindIndex(key);
        value = index < 0 ? 0 : _slots[index].Value;
        return index >= 0;
    }

    /// <summary>Whether anything is stored under <paramref name="key"/>.</summary>
    public bool ContainsKey(string key) => FindIndex(key) >= 0;

    /// <summary>
    /// Removes the entry under <paramref name="key"/>. Returns whether there was one.
    /// </summary>
    public bool Remove(string key)
    {
        int index = FindIndex(key);
        if(index == -1) return false;

        _slots[index].State = SlotState.Deleted;
        _slots[index].Key = null;
        _count--;

        return true;
    }

    /// <summary>Drops every entry, tombstones included. Keeps the array.</summary>
    public void Clear()
    {
        _count = 0;
        _used = 0;
        for(int i = 0; i < _slots.Length; i++)
        {
            _slots[i].State = SlotState.Empty;
            _slots[i].Key = null;
        }
    }

    /// <summary>Every key, in no particular order.</summary>
    public string[] Keys()
    {
        var rs = new string[_count];
        int index = 0;
        for(int i = 0; i < _slots.Length; i++)
        {
            if(_slots[i].State == SlotState.Occupied) rs[index++] = _slots[i].Key!;
        }
        return rs;
    }

    /// <summary>
    /// The index of the slot holding <paramref name="key"/>, or -1. The shared probe
    /// that Get, TryGet, ContainsKey and Remove are each one line on top of.
    /// </summary>
    private int FindIndex(string key)
    {
        var slot = Hashing.BucketOf(key, _slots.Length);
        while(_slots[slot].State != SlotState.Empty)
        {
            if(_slots[slot].Key == key) return slot;
            slot = (slot + 1) % _slots.Length;
        }
        return -1;
    }

    /// <summary>
    /// Doubles the array and re-inserts every live entry, discarding tombstones.
    /// </summary>
    private void Rehash()
    {
        // Keep the old slot array, size a new one from the number of *live* entries,
        // point _slots at it, reset _count and _used to 0, then walk the old array and
        // Put back every slot whose State is Occupied.
        //
        // Sizing from _count rather than from the old Capacity is what lets one method
        // serve both reasons to rehash. A table that tripped the trigger on live
        // entries has _count near Capacity/2, so the target comes out at twice the old
        // array -- ordinary growth. A table that tripped it on tombstones has _count
        // far below that, so the target comes out smaller and the rehash reclaims
        // without growing. Deriving the new size from the old size can only ever do
        // the first of those.
        //
        // Skipping the Deleted slots is what reclaims them: nothing carries them over,
        // so the new array starts with none. That is the only way a tombstone is ever
        // removed, and it is why the rehash trigger has to watch _used.
        //
        // Calling Put for each entry is the right call here, unlike in the chaining
        // file: there are no nodes to relink, Put is where the probe logic lives, and
        // it recomputes the bucket against the new Capacity for free. Resetting the
        // two counters first is what stops the re-insertions from double-counting --
        // Put will build them back up as it goes.
        //
        // The one thing to check: Put grows when the load factor is exceeded, and it
        // must not do that here. Targeting half of MaxLoadFactor leaves the table a
        // quarter full once the re-insertions finish, comfortably under the
        // threshold, so the recursion cannot happen -- but convince yourself of that
        // rather than taking it on trust, because a Rehash that can call Put that can
        // call Rehash is a stack overflow waiting for the right input.
        var oldSlots = _slots;

        // Room for _count entries at half the threshold load. DefaultCapacity is the
        // floor, and is also what stops a rehash of an empty table asking for a
        // zero-length array and then dividing by zero in BucketOf.
        var newCapacity = Math.Max(DefaultCapacity, (int)(_count / (MaxLoadFactor / 2)));

        _slots = new Slot[newCapacity];
        _used = 0;
        _count = 0;

        for (int i = 0; i < oldSlots.Length; i++)
        {
            if(oldSlots[i].State == SlotState.Occupied)
            {
                Put(oldSlots[i].Key!, oldSlots[i].Value);
            }
        }
    }
}
