// Hash Table (open addressing)  [structure]
//
// The second answer to "what if two keys want the same slot?", and the opposite of the
// first: there are no chains, no nodes, and no second place to put anything. Every
// entry lives directly in the array. If the slot a key wants is taken, the key goes
// somewhere else in the *same array* -- it walks forward until it finds a free slot.
// That walk is a **probe sequence**, and this file uses the simplest one there is: try
// the next slot, and the next, wrapping at the end. Linear probing.
//
//     put "dog" (bucket 3)     put "emu" (bucket 3, taken)   put "fox" (bucket 5, taken)
//
//     [ ][ ][ ][dog][ ][ ]     [ ][ ][ ][dog][emu][ ]        [ ][ ][ ][dog][emu][fox]
//                ^                        ^   ^                            probed twice
//                its bucket               taken, so try 4
//
// Finding a key is the same walk: go to its bucket and step forward comparing keys
// until you find it -- or until you hit an **empty** slot, which is what proves the key
// is not there. That last part is the whole structure in one sentence, and it is why
// remove() is hard.
//
// Why this exists when chaining already worked
// --------------------------------------------
// Everything is in one flat array. No node per entry, so no allocation per insert and
// no pointer chasing on lookup -- and, much more importantly, a probe sequence walks
// *adjacent memory*, which the CPU cache is extremely good at. Following a chain of
// nodes scattered across the heap is a cache miss per step. In practice open addressing
// is comfortably faster at low load factors, which is why almost every modern standard
// library uses it. (std::unordered_map is required by the standard to be chained, which
// is a large part of why it has a reputation for being slow.)
//
// The price is that it degrades much worse. Chaining at load factor 0.9 has chains
// averaging just under one. Linear probing at 0.9 has probe sequences averaging about
// fifty, because full slots cluster: any key landing anywhere in a run has to walk to
// the end of it, which makes the run longer, which makes the next one worse. That
// feedback loop is **primary clustering**, and it is why the threshold here is 0.5
// where the chaining file could afford 0.75.
//
// Remove, and the tombstone
// -------------------------
// This is the hard part of the chapter and the reason the item exists separately.
//
// A lookup stops when it hits an empty slot. So if remove() simply empties the slot it
// removed from, it can cut a probe sequence in half:
//
//     [ ][ ][ ][dog][emu][fox]      remove "emu" by emptying slot 4
//     [ ][ ][ ][dog][ E ][fox]      now look up "fox": its bucket is 3, not 5.
//                                   Start at 3: "dog", no. Slot 4: EMPTY, so stop.
//                                   "fox" is not found, and it is sitting right there.
//
// Nothing is corrupted, nothing throws, and the table quietly loses entries. Exactly
// the kind of bug that survives a hand-written suite, which is why the mixed-traffic
// case is worth more than everything else in this chapter combined.
//
// The fix is a third slot state. A removed slot is not Empty, it is **Deleted** -- a
// tombstone -- which says "nothing lives here, but keep walking":
//
//     lookup  passes over a tombstone and carries on
//     insert  may reuse a tombstone -- but only after checking the rest of the
//             sequence, because the key might already exist further along
//
// And that creates the second problem. Tombstones never go away on their own, so a
// table with a million puts and removes at a steady size fills with them. Lookups still
// walk them, so every operation gets slower even though size() never changed. The fix
// is to count them: used_ is occupied *plus* deleted, and it is used_ -- not count_ --
// that decides when to rehash. A rehash rebuilds from the live entries only, and every
// tombstone evaporates.
//
// That distinction is the single most important line in this file. A table that grows
// on count_ alone passes every correctness case in the suite and degrades to O(n) under
// exactly the workload it is meant to be good at.
//
// The classic bugs, and which case catches each
// ---------------------------------------------
//   * remove() empties the slot instead of tombstoning it, or a lookup stops at a
//     tombstone. Caught by "removing breaks no other key's lookup", and everywhere in
//     the mixed-traffic run.
//   * put() reuses the first tombstone it sees without finishing the probe, so a key
//     that already exists further along gets a second entry. Caught by "put over a key
//     past a tombstone".
//   * The rehash trigger uses count_. Caught by "tombstones are reclaimed by growing".
//   * No free slot is ever guaranteed, so a lookup for an absent key wraps forever.
//     This is a hang, not an exception, and it is why the load factor is a
//     *correctness* requirement here and only a performance one in the chaining file.
//     The test driver's match function asserts size() < capacity() after literally
//     every operation in the shared suite.
//
// Time:  put / get / try_get / contains_key / remove   O(1) average, O(n) worst case
//        keys / clear                                  O(capacity)
// Space: O(capacity) -- one slot per bucket and nothing else. The whole table is one
//        contiguous block.
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   enum class SlotState       a *scoped* enum. Unlike a C# enum -- and unlike C++'s
//                              own older plain `enum` -- it will not implicitly convert
//                              to an int, so `if (slot.state)` does not compile and a
//                              comparison against the wrong enum type is an error
//                              rather than a silent 0 == 0. The names are scoped too:
//                              SlotState::Empty, never a bare Empty.
//
//   std::vector<Slot>          the vector owns everything, because a Slot owns its own
//                              string. No nodes, no `new`, no `delete`. So this class
//                              has no destructor, no deleted copy constructor and no
//                              rule of three at all -- and it is copyable and movable
//                              for free, which hash-set.hpp turns out to need.
//
//                              This is the only structure since chapter 1 where the
//                              C++ file is *shorter* than the C# one. Worth noticing
//                              why: C# pays a per-node allocation and a GC for
//                              chaining, and here there is nothing to manage.
//
// There are no null keys here -- std::string is a value -- so the C# file's
// ArgumentNullException cases have no counterpart. An empty key is still a perfectly
// good key on both sides, and both suites check it.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "hashing.hpp"

namespace dsa {

/// A hash table from string keys to int values, resolving collisions by probing.
class HashTableOpenAddressing {
public:
    /// Grow once (used + 1) / capacity would strictly exceed this. Lower than the
    /// chaining table's, and deliberately: primary clustering makes 0.75 already slow
    /// here, and the array is cheap because there are no nodes to go with it.
    static constexpr double max_load_factor = 0.5;

    /// Returned by find_index when the key is not present. The repo's standing
    /// convention for "no such index", and the reason this class does not return -1:
    /// std::size_t is unsigned, so -1 is not available as a sentinel and would
    /// silently become the largest index there is.
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    /// A table with `capacity` slots. Written out: a guard and an allocation.
    explicit HashTableOpenAddressing(std::size_t capacity = 8) {
        if (capacity == 0) throw std::invalid_argument("capacity must be at least 1");
        slots_.assign(capacity, Slot{});
    }

    // No destructor, no deleted copy constructor, no deleted assignment -- deliberate,
    // not an omission. slots_ owns its storage and each Slot owns its string, so every
    // compiler-generated special member is already correct. This table is copyable and
    // movable, which the chaining one is not.

    std::size_t size() const { return count_; }

    std::size_t capacity() const { return slots_.size(); }

    bool empty() const { return count_ == 0; }

    /// How many slots hold tombstones. Not part of the shared contract -- chaining has
    /// no such concept -- and here so the tests can prove a churned table actually
    /// reclaims them rather than silently filling up.
    std::size_t tombstones() const { return used_ - count_; }

    /// Fraction of slots that are not free. Note that this counts tombstones: they
    /// occupy the array and slow every probe that walks them, so for the purpose of
    /// deciding when to grow they are exactly as bad as live entries.
    double load_factor() const {
        return static_cast<double>(used_) / static_cast<double>(slots_.size());
    }

    /// Stores `value` under `key`, replacing any existing value. Amortised O(1).
    void put(const std::string &key, int value) {
        // TODO: implement. This is the hardest method in the chapter. Read all of it
        // before writing any of it.
        //
        // Grow first: if (used_ + 1) / capacity() would strictly exceed
        // max_load_factor, rehash(). Do it before computing any index, because the
        // rehash changes the capacity and therefore where the key belongs. Checking
        // used_ rather than count_ is what stops tombstones accumulating. Cast to
        // double before dividing, or the integer division makes the test never fire.
        //
        // Then probe from hashing::bucket_of(key, capacity()), stepping forward one
        // slot at a time and wrapping with % capacity(), carrying one extra piece of
        // state: first_tombstone, the index of the first Deleted slot seen so far, or
        // npos.
        //
        // At each slot:
        //   Occupied, key matches   the key is already here. Assign the value and
        //                           return. Do not touch count_ or used_ -- an
        //                           overwrite adds nothing -- and do not write into
        //                           the tombstone you may have passed, or you will
        //                           have two entries for one key.
        //   Occupied, key differs   a collision. Keep walking.
        //   Deleted                 remember the index if this is the first one, then
        //                           KEEP WALKING. This is the step that is easy to get
        //                           wrong: stopping here and inserting is correct only
        //                           if the key is not further along, and you do not
        //                           know that yet.
        //   Empty                   the key is definitively absent, because a probe
        //                           sequence never skips an empty slot. Stop.
        //
        // On reaching an Empty slot, insert: at first_tombstone if you saw one --
        // reusing a tombstone is free and keeps the sequence short -- otherwise at the
        // Empty slot itself. Set the state to Occupied, store the key and value, and
        // increment count_. Increment used_ only if you took the Empty slot;
        // overwriting a tombstone converts one kind of not-free slot into another, so
        // used_ has not changed.
        //
        // Re-read that last sentence. count_ counts live entries, used_ counts slots
        // that are not Empty, and tombstones() is the difference. If those three ever
        // disagree the table is lying about how full it is, which is how a probe loop
        // ends up with nowhere to stop.
        //
        // The loop needs no explicit termination guard: the load factor is kept below
        // 1, so an Empty slot always exists and the walk always reaches it. That is a
        // *correctness* argument, not a performance one, and it is why the suite
        // asserts size() < capacity() after every operation.
        (void)key;
        (void)value;
        throw std::logic_error("HashTableOpenAddressing::put");
    }

    /// The value stored under `key`. Throws std::out_of_range when there is none.
    int get(const std::string &key) const {
        const std::size_t index = find_index(key);
        if (index == npos) throw std::out_of_range("no entry for key '" + key + "'");
        return slots_[index].value;
    }

    /// The value under `key`, if there is one. `out` is written only on success.
    bool try_get(const std::string &key, int &out) const {
        const std::size_t index = find_index(key);
        if (index == npos) return false;
        out = slots_[index].value;
        return true;
    }

    bool contains_key(const std::string &key) const { return find_index(key) != npos; }

    /// Removes the entry under `key`. Returns whether there was one.
    bool remove(const std::string &key) {
        // TODO: implement. find_index the key; if it is npos, return false and change
        // nothing.
        //
        // Otherwise set that slot's state to SlotState::Deleted, decrement count_, and
        // return true. Leave used_ alone -- the slot is still not Empty, and that is
        // the entire point of a tombstone.
        //
        // Do NOT set the state to Empty. Re-read the diagram at the top of the file if
        // that does not yet feel obviously necessary; the failure it causes is silent,
        // it affects a completely different key, and it is why this item is in the
        // catalogue separately from the chaining one.
        //
        // Clearing the key is worth doing here in a way it was optional in C#. A
        // std::string owns a heap buffer for anything longer than about fifteen
        // characters, and the slot holds that string by value, so a tombstone that
        // keeps its key keeps that buffer alive until the slot is reused or the table
        // is destroyed. `slot.key.clear()` releases it -- or `std::string().swap(...)`
        // if you want the capacity gone too, since clear() is allowed to keep it.
        (void)key;
        throw std::logic_error("HashTableOpenAddressing::remove");
    }

    /// Drops every entry, tombstones included. Keeps the array.
    void clear() {
        // TODO: implement. Reset every slot to a default-constructed Slot -- not
        // Deleted, Empty; there is nothing left to probe past -- and set both count_
        // and used_ to 0.
        //
        // `slots_.assign(slots_.size(), Slot{})` does it in one line and releases the
        // key strings as it goes, which a loop that only rewrites the state field
        // would not. Note that a default Slot is Empty because SlotState::Empty is the
        // first enumerator and so has value 0 -- which is also why the constructor
        // needs no initialisation loop.
        throw std::logic_error("HashTableOpenAddressing::clear");
    }

    /// Every key, in no particular order.
    std::vector<std::string> keys() const {
        // TODO: implement. reserve(count_) once, then walk every slot and push_back
        // the key of each one whose state is Occupied.
        //
        // Test the state, not the key. `!slot.key.empty()` looks equivalent and is
        // wrong twice over: the empty string is a legitimate key, and a tombstoned
        // slot may still hold its old one. The state field is the single source of
        // truth and the only thing that is authoritative.
        throw std::logic_error("HashTableOpenAddressing::keys");
    }

private:
    /// What is in a slot. Three states, not two -- see the tombstone discussion above.
    enum class SlotState : unsigned char {
        /// Never used. A probe stops here: the key is not in the table.
        Empty,

        /// Holds a live entry.
        Occupied,

        /// Held an entry that was removed. A probe walks straight past.
        Deleted,
    };

    struct Slot {
        SlotState state = SlotState::Empty;

        /// Meaningless unless state is Occupied.
        std::string key;

        /// Meaningless unless state is Occupied.
        int value = 0;
    };

    /// The index of the slot holding `key`, or npos. The shared probe that get,
    /// try_get, contains_key and remove are each one line on top of.
    std::size_t find_index(const std::string &key) const {
        // TODO: implement. Probe from hashing::bucket_of(key, capacity()), stepping
        // forward and wrapping with % capacity():
        //
        //   Empty                   stop and return npos. An empty slot proves the key
        //                           is absent, because an insert would have taken this
        //                           slot rather than walking past it.
        //   Deleted                 keep walking. The key may be past here.
        //   Occupied, key matches   return this index.
        //   Occupied, key differs   keep walking.
        //
        // As in put, no explicit bound is needed while the load factor stays below 1 --
        // there is always an Empty slot to stop at. Writing the loop as
        // `for (std::size_t step = 0; step < capacity(); ++step)` is a reasonable
        // belt-and-braces choice and costs nothing; writing it as `while (true)` and
        // relying on the invariant turns a load-factor bug into a hang rather than a
        // wrong answer. Pick one deliberately, and note that in C++ the hang is the
        // worse outcome -- a test process that never returns tells you far less than
        // a failing assertion.
        (void)key;
        throw std::logic_error("HashTableOpenAddressing::find_index");
    }

    /// Doubles the array and re-inserts every live entry, discarding tombstones.
    void rehash() {
        // TODO: implement. Move the existing slots aside, assign slots_ a vector of
        // twice the length of default Slots, reset count_ and used_ to 0, then walk the
        // old vector and put() back every slot whose state is Occupied.
        //
        // Skipping the Deleted slots is what reclaims them: nothing carries them over,
        // so the new array starts with none. That is the only way a tombstone is ever
        // removed, and it is why the rehash trigger has to watch used_.
        //
        // Calling put() for each entry is the right call here, unlike in the chaining
        // file: there are no nodes to relink, put() is where the probe logic lives, and
        // it recomputes the bucket against the new capacity for free. Resetting the two
        // counters first is what stops the re-insertions double-counting.
        //
        // One thing to check: put() grows when the load factor is exceeded, and it must
        // not do that here. Doubling the array and then inserting count_ entries leaves
        // the table at half the old load factor, comfortably under the threshold, so the
        // recursion cannot happen -- but convince yourself of that rather than taking it
        // on trust, because a rehash that can call put that can call rehash is a stack
        // overflow waiting for the right input.
        //
        // `std::vector<Slot> old = std::move(slots_);` takes the old array without
        // copying every string in it, and leaves slots_ valid but unspecified -- so
        // assign to it before reading it.
        throw std::logic_error("HashTableOpenAddressing::rehash");
    }

    std::vector<Slot> slots_;

    /// Live entries. What size() reports.
    std::size_t count_ = 0;

    /// Slots that are not Empty -- live entries plus tombstones. The number that
    /// decides when to rehash, and the reason this class has two counters.
    std::size_t used_ = 0;
};

} // namespace dsa
