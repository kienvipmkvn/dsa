// Hash Set  [structure]
//
// A collection of strings with no duplicates and no order, answering one question in
// constant time: have I seen this before?
//
// It is a hash table with the values thrown away. That is not a simplification for the
// sake of the chapter -- it is genuinely what a set is, in every standard library there
// has ever been. Python's set is its dict with the values elided; Java's HashSet holds
// a HashMap and stores the same dummy object in every entry, which is exactly what this
// file does.
//
//     entries_:  "cat" -> 0
//                "dog" -> 0        the 0 is never read by anything, ever
//                "emu" -> 0
//
// The composition point
// ---------------------
// This class stores nothing itself. No array, no nodes, no count_ -- it owns one table
// and its whole job is deciding what to ask it. HashSet *has* a table; it is not a
// *kind of* table that inherits one. Same argument MinStack made in chapter 3.
//
// And it is the argument chapter 4 could not make. Deque needed *more* than
// CircularQueue exposed -- pushing at the front meant moving head_, which is precisely
// what a queue hides -- so composition was impossible and the file was written
// longhand. A set needs strictly *less* than a table: every operation here is a table
// operation with an argument dropped or a return value ignored. You can build a
// narrower structure out of a wider one, never the reverse.
//
// Which is why most of this file is written out rather than left as an exercise. A
// one-line delegation is not a data structures problem. Four methods are stubbed: add,
// where the set semantics actually live, and the three set operations.
//
// ---------------------------------------------------------------------------
// Why this composes the open addressing table and the C# file composes the chaining one
// ---------------------------------------------------------------------------
// Read that heading twice, because it is the most useful thing in this file.
//
// The claim both files make about composition is that swapping the member's type is a
// one-line change. This file is the proof: it holds a HashTableOpenAddressing where
// csharp\Dsa\05-hash-tables\HashSet.cs holds a HashTableChaining, nothing else differs,
// and both are correct.
//
// But the swap is not arbitrary here -- it is forced, and by something C# does not have.
// The three set operations return a HashSet **by value**. For `return result;` to
// compile, HashSet must be movable. HashSet is movable only if every member is. And
// HashTableChaining owns raw nodes, so it has a destructor, so it has no implicit move
// constructor, and its copy constructor is deleted -- which makes it neither copyable
// nor movable, which would make HashSet neither, which would make these three functions
// fail to compile.
//
// HashTableOpenAddressing owns a std::vector of self-contained slots, so it needs no
// destructor and gets copy and move for free, and HashSet inherits both.
//
// The lesson generalises well beyond this file: **in C++ a class's special members are
// determined by its members**. Composition is not free the way it is in a garbage
// collected language -- what you hold decides what you are. C# never has to think about
// this, which is why its version of this file gets to pick either table on a coin flip.
//
// (The other way out would be to give HashTableChaining a move constructor. That is the
// right fix in a real library, and it is chapter 5's optional extra credit.)
//
// The set operations
// ------------------
// union, intersect and except are what a set is *for*. Each returns a new set and
// leaves both operands alone:
//
//     a = {1, 2, 3}        a.set_union(b)  = {1, 2, 3, 4, 5}
//     b = {3, 4, 5}        a.intersect(b)  = {3}
//                          a.except(b)     = {1, 2}
//
// Each is a loop over one set's elements testing membership in the other. Note what
// that costs and what it does not: intersect is O(a + b) because contains is O(1),
// which is the entire reason anyone builds a set rather than sorting two lists. The
// same thing with arrays is O(a * b), and it is a difference people actually notice.
//
// Note also which set to loop over. a.intersect(b) and b.intersect(a) hold the same
// elements, but looping over the *smaller* one does less work -- and except is not
// symmetric at all, so its loop is forced.
//
// `set_union` rather than `union`, because `union` is a C++ keyword. C# has no such
// problem, which is why that file's method is called Union. Small, and the kind of
// thing that decides an API.
//
// Time:  add / contains / remove          O(1) average, O(n) worst case
//        size / empty                     O(1)
//        to_vector / clear                O(capacity + size)
//        set_union / intersect / except   O(size of the sets involved)
// Space: whatever the inner table costs, plus one int per entry that nobody reads. A
//        real implementation would store nothing in the value slot at all.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "hash-table-open-addressing.hpp"

namespace dsa {

/// A set of strings, built out of a hash table by ignoring its values.
class HashSet {
public:
    /// A set with a chosen starting capacity, passed straight through to the table.
    /// The tests use it to force collisions.
    explicit HashSet(std::size_t capacity = 8) : entries_(capacity) {}

    // No destructor and no deleted copy: entries_ manages itself, so every
    // compiler-generated special member is correct. See the discussion at the top of
    // the file for why that is load-bearing rather than incidental.

    std::size_t size() const { return entries_.size(); }

    bool empty() const { return entries_.empty(); }

    /// The inner table's capacity. Here so the tests can see it.
    std::size_t capacity() const { return entries_.capacity(); }

    /// Adds `value`. Returns true if it was added, false if it was already there.
    bool add(const std::string &value) {
        // TODO: implement. The one method where the set differs from the table it is
        // made of, and the whole difference is in the return value.
        //
        // The table's put says nothing about whether the key was new -- it overwrites
        // silently, because for a map that is the sensible behaviour. A set has to
        // report it: `if (set.add(x))` is how "have I seen this before?" is actually
        // written, and it is why this returns bool rather than void.
        //
        // So: if entries_.contains_key(value), return false and change nothing.
        // Otherwise entries_.put(value, present) and return true.
        //
        // That is two lookups for one insert, which is a real cost and is what
        // composition charges you here: a set built *into* the table could report
        // newness from the single probe it was already doing. Whether that matters is
        // a question about your program, not about the structure -- but know that you
        // paid it, and know that the fix is to widen the table's contract rather than
        // to abandon composition.
        (void)value;
        throw std::logic_error("HashSet::add");
    }

    bool contains(const std::string &value) const { return entries_.contains_key(value); }

    /// Removes `value`. Returns whether it was there. Pure delegation: the table
    /// already returns exactly this.
    bool remove(const std::string &value) { return entries_.remove(value); }

    void clear() { entries_.clear(); }

    /// The values, in no particular order.
    std::vector<std::string> to_vector() const { return entries_.keys(); }

    /// A new set holding every value in this set or `other` or both. Neither operand
    /// is modified.
    HashSet set_union(const HashSet &other) const {
        // TODO: implement. Make a local HashSet, add everything from this set's
        // to_vector, add everything from other's, return it.
        //
        // Duplicates need no special handling at all -- adding a value twice is what
        // add is defined to cope with, and it returns false the second time. That is
        // the entire reason this is four lines rather than a merge.
        //
        // `return result;` moves rather than copies. It compiles only because
        // HashTableOpenAddressing is movable; see the heading at the top of the file
        // for why that is the interesting sentence in this method.
        (void)other;
        throw std::logic_error("HashSet::set_union");
    }

    /// A new set holding every value in both this set and `other`.
    HashSet intersect(const HashSet &other) const {
        // TODO: implement. Make a local HashSet, then loop over one set's values adding
        // those the other contains.
        //
        // Which one to loop over is a real choice worth making deliberately: the result
        // is the same either way, but the loop runs once per element of whichever set
        // you walk, so walking the smaller one is strictly less work. Compare size()
        // with other.size() and walk the smaller. Two extra lines, and the difference
        // between O(min) and O(max).
        (void)other;
        throw std::logic_error("HashSet::intersect");
    }

    /// A new set holding every value in this set but not in `other`.
    HashSet except(const HashSet &other) const {
        // TODO: implement. Loop over this set's values, add the ones other does not
        // contain.
        //
        // No choice about which set to walk this time. except is the only one of the
        // three that is not symmetric -- a.except(b) and b.except(a) are different sets
        // -- so the loop is over *this and nothing else will do. Worth pausing on: the
        // asymmetry is why the parameter is named `other` rather than something
        // neutral.
        (void)other;
        throw std::logic_error("HashSet::except");
    }

private:
    /// The value stored under every key. Never read. Named rather than written as a
    /// bare 0 at the call site, so that it is obvious it carries no meaning.
    static constexpr int present = 0;

    /// The whole of this class's state.
    HashTableOpenAddressing entries_;
};

} // namespace dsa
