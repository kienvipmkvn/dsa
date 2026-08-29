// Hash Table (separate chaining)  [structure]
//
// Every structure in this repo so far has been O(1) by *position* and O(n) by
// *content*. DynamicArray answers "what is at index 7?" instantly and "where is 42?"
// only by looking at everything; contains() has been a loop in every chapter. A hash
// table is the answer to that, and it is the most useful data structure there is.
//
// The idea is one sentence: turn the key into a number, and use that number as an
// index. Everything else is dealing with the consequences.
//
//     "banana"  --hash-->  1189352348...  --% 8-->  4
//
// The consequence is collisions. The hash is a huge number and the array is small, so
// `% capacity` throws almost all of it away, and two keys will want the same slot --
// not occasionally but constantly. With 23 keys in 365 slots the odds of a collision
// are already better than even; that is the birthday paradox, and it is why "use a
// bigger array" is not an answer.
//
// This file is the first of the two plans for dealing with it, and the simpler one:
// let both keys have the slot. A bucket does not hold an entry, it holds the head of a
// linked list of every entry that landed there -- chapter 2's singly linked list, one
// per bucket, usually zero or one node long:
//
//     buckets_:  [0] -> nullptr
//                [1] -> ("cat", 3) -> nullptr
//                [2] -> nullptr
//                [3] -> ("dog", 7) -> ("emu", 1) -> nullptr      <-- a collision
//                [4] -> nullptr
//                [5] -> ("fox", 9) -> nullptr
//
// Every operation is the same three steps: compute the bucket, walk its chain
// comparing keys, then do the thing -- read it, overwrite it, unlink it, or prepend a
// new node. New nodes go at the *front*: it is O(1) instead of O(n), nothing depends
// on chain order, and it is why a bucket needs no tail pointer. Same argument
// LinkedStack made for pushing at the head.
//
// O(1) is conditional, and the condition is the load factor
// ---------------------------------------------------------
// "Constant time" holds only while the table is mostly empty. n keys in n slots
// average one node per chain; n keys in 4 slots average n/4, and get() is a linear
// scan wearing a hat.
//
// count_ / capacity() is the **load factor**, and keeping it below a threshold -- 0.75
// here, as in java.util.HashMap -- is the entire difference between O(1) and O(n).
// Crossing it allocates a bigger array and puts every key back. That is a **rehash**,
// not a copy: a key's bucket depends on the capacity, so after a resize nearly every
// key belongs somewhere different. It is the most expensive thing this file does and
// the most common thing to get wrong.
//
// Why this chapter has no HashTableBase
// -------------------------------------
// Same answer as the stacks and queues chapters. This file walks chains of nodes; the
// open addressing file does index arithmetic on a flat array and has a concept -- the
// tombstone -- that this one has never heard of. Not one shared line. The only thing
// they genuinely share is the hash, which is why it lives in hashing.hpp.
//
// The classic bugs, and which case catches each
// ---------------------------------------------
//   * put() appends a second node for a key that is already present instead of
//     overwriting it. Two entries for one key, a wrong count, and a get() that
//     returns whichever the chain reaches first. Caught by "overwrite".
//   * remove() forgets the head case, where there is no previous node to repoint and
//     the bucket array itself must be updated. Caught by "remove every key one at a
//     time", which is why the collision cases build chains three deep.
//   * rehash() puts entries back at their old bucket index, or relinks nodes without
//     capturing node->next first and splices unrelated chains together. Caught by
//     "growing rehashes every key".
//   * clear() drops the bucket pointers without deleting the nodes. That is not a bug
//     in C# -- it is exactly what the C# file does, and the garbage collector takes
//     the chain with the head -- and here it is a leak of every node in the table.
//     No test can see it. -fsanitize=address can, and that is what it is for.
//
// Time:  put / get / try_get / contains_key / remove   O(1) average, O(n) worst case
//        keys / clear                                  O(capacity + size)
// Space: O(capacity) for the bucket array, plus one node per entry. That per-node
//        allocation is the price chaining pays and open addressing does not.
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   std::vector<Node *>        two kinds of ownership in one class, and it is worth
//                              being explicit about which is which. The vector owns
//                              the *array*: it allocates it, resizes it, frees it, and
//                              the destructor below never touches it. This class owns
//                              the *nodes*: they are raw `new`, the vector knows
//                              nothing about them, and every one has to be deleted by
//                              hand. Getting that split clear in your head is most of
//                              what makes C++ memory management tractable.
//
//   ~HashTableChaining()       and therefore a destructor, and therefore a deleted
//   ... = delete;              copy constructor and assignment -- the rule of three
//                              from chapter 2, arriving again for the same reason.
//                              See cpp\notes\special-members.cpp.
//
//   std::invalid_argument      a third exception type. This repo has used
//                              std::out_of_range for everything so far because an
//                              unsigned index catches both "too big" and "negative" in
//                              one comparison. A capacity of 0 is neither: it is not an
//                              index at all, it is an argument that makes no sense. The
//                              <stdexcept> family has a type that says so, and using it
//                              is how a caller can tell the two apart in a catch.
//
// There are no null keys here. std::string is a value, so the C# file's
// ArgumentNullException cases have no counterpart -- one of the few places C++ has
// strictly fewer failure modes than C#.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "hashing.hpp"

namespace dsa {

/// A hash table from string keys to int values, resolving collisions by chaining.
class HashTableChaining {
public:
    /// Grow once (size + 1) / capacity would strictly exceed this.
    static constexpr double max_load_factor = 0.75;

    /// A table with `capacity` buckets. Written out, not stubbed: a guard and an
    /// allocation, no part of which is the exercise.
    ///
    /// The default of 8 is arbitrary but not silly -- big enough that a handful of
    /// entries never collide, small enough that an empty table is cheap, and a power
    /// of two so the growth sequence stays a doubling.
    ///
    /// The parameter exists mainly so the tests can build a table far too small for
    /// what they are about to put in it, and so guarantee collisions no matter how
    /// good the hash turns out to be.
    explicit HashTableChaining(std::size_t capacity = 8) {
        if (capacity == 0) throw std::invalid_argument("capacity must be at least 1");
        buckets_.assign(capacity, nullptr);
    }

    ~HashTableChaining() {
        // A destructor must never let an exception escape -- doing so calls
        // std::terminate -- and clear() throws while it is still a stub, hence the
        // guard. Delete the try/catch once clear() is written; the finished version
        // cannot throw.
        //
        // Note that this is clear() and not something weaker. Every node in every
        // chain is a raw `new` and has to be deleted, and the vector will not do it
        // for you: it owns an array of pointers, not the things they point at.
        try {
            clear();
        } catch (const std::logic_error &) {
        }
    }

    // Copying is disabled: the default copy would duplicate every Node pointer and
    // hand two tables the same nodes, so both destructors would delete them. Rule of
    // three, exactly as in chapter 2. See cpp\notes\special-members.cpp.
    HashTableChaining(const HashTableChaining &) = delete;
    HashTableChaining &operator=(const HashTableChaining &) = delete;

    std::size_t size() const { return count_; }

    std::size_t capacity() const { return buckets_.size(); }

    bool empty() const { return count_ == 0; }

    /// count / capacity -- how full the table is. The number the whole performance
    /// argument rests on.
    double load_factor() const {
        return static_cast<double>(count_) / static_cast<double>(buckets_.size());
    }

    /// The length of the longest chain. Not part of the shared contract -- open
    /// addressing has no chains -- and here because it is the only way to check that
    /// the hash actually spreads keys out rather than piling them up.
    std::size_t longest_chain() const {
        // TODO: implement. Walk every bucket, count the nodes in each chain, return
        // the largest. An empty table's longest chain is 0.
        throw std::logic_error("HashTableChaining::longest_chain");
    }

    /// Stores `value` under `key`, replacing any existing value. Amortised O(1).
    void put(const std::string &key, int value) {
        // TODO: implement. Four steps, and the order of the first two matters.
        //
        // 1. Look for the key first. If a node with this key exists, assign its value
        //    and return -- do NOT touch count_, and do NOT grow. An overwrite is not
        //    a new entry. This is the classic bug of the method.
        // 2. Only now consider growing. If (count_ + 1) / capacity() would strictly
        //    exceed max_load_factor, rehash() first -- which changes the capacity and
        //    therefore changes which bucket the key belongs in, so compute the bucket
        //    *after* the rehash.
        // 3. Prepend a new node: `new Node{key, value, buckets_[b]}` and then point
        //    buckets_[b] at it. Front, not back.
        // 4. Increment count_.
        //
        // Watch the arithmetic in step 2. Both operands are std::size_t, so
        // `(count_ + 1) / capacity() > max_load_factor` does integer division first
        // and compares 0 against 0.75 -- a condition that is false until the table is
        // already overfull. Cast to double before dividing. (The integer-only version,
        // `(count_ + 1) * 4 > capacity() * 3`, is exact and avoids the question
        // entirely; write whichever you can read, but write one of them deliberately.)
        (void)key;
        (void)value;
        throw std::logic_error("HashTableChaining::put");
    }

    /// The value stored under `key`. Throws std::out_of_range when there is none.
    ///
    /// Written out, not stubbed: it is find_node with an ending. std::out_of_range is
    /// what std::map::at throws for exactly this, which is the parallel worth keeping.
    int get(const std::string &key) const {
        Node *node = find_node(key);
        if (node == nullptr) throw std::out_of_range("no entry for key '" + key + "'");
        return node->value;
    }

    /// The value under `key`, if there is one. Returns false rather than throwing.
    ///
    /// A reference out-parameter, because C++ has no `out` keyword -- this is the
    /// direct translation of the C# TryGet. `out` is written to only on success, so a
    /// caller can leave it uninitialised, and the tests check that.
    bool try_get(const std::string &key, int &out) const {
        Node *node = find_node(key);
        if (node == nullptr) return false;
        out = node->value;
        return true;
    }

    bool contains_key(const std::string &key) const { return find_node(key) != nullptr; }

    /// Removes the entry under `key`. Returns whether there was one.
    bool remove(const std::string &key) {
        // TODO: implement. Find the bucket, then walk its chain keeping a pointer to
        // the node *before* the one you are looking at -- the same two-pointer walk
        // remove_at used in chapter 2, and for the same reason: a singly linked node
        // cannot unlink itself.
        //
        // When the key is found, unlink it. Two cases, and forgetting the first is the
        // classic bug:
        //   * it is the head, so `previous` is still nullptr -- point buckets_[b] at
        //     node->next.
        //   * it is further along -- point previous->next at node->next.
        //
        // Then `delete node`, decrement count_, return true. The delete is the line
        // with no counterpart in the C# file, and forgetting it leaks one node per
        // removal with nothing to show for it until a sanitizer says so.
        //
        // Return false without touching count_ if the walk runs off the end: removing
        // an absent key is a no-op, not an error, which is why this returns bool
        // rather than throwing.
        //
        // Deliberately not shrinking the table. Capacity only goes up, for the same
        // reason every other structure in this repo keeps its buffer.
        (void)key;
        throw std::logic_error("HashTableChaining::remove");
    }

    /// Drops every entry. Keeps the bucket array.
    void clear() {
        // TODO: implement. For each bucket, walk its chain deleting node by node, then
        // set the bucket to nullptr. Finally set count_ to 0.
        //
        // Capture node->next *before* deleting node. Reading a field of an object you
        // have already deleted is undefined behaviour -- it very often appears to work,
        // which is what makes it dangerous -- so the loop needs a local:
        //
        //     Node *node = buckets_[i];
        //     while (node != nullptr) { Node *next = node->next; delete node; node = next; }
        //
        // Now open csharp\Dsa\05-hash-tables\HashTableChaining.cs at its Clear and put
        // the two side by side. That method is two lines: null the buckets, zero the
        // count. This one is a nested loop with a delete in it and a trap in the order
        // of two statements. Nothing else in this repo shows as plainly what a garbage
        // collector is actually doing for you.
        //
        // Deliberately not reallocating the bucket array: a clear is usually followed
        // by a refill, and buckets_.assign(capacity, nullptr) would keep the size
        // anyway.
        throw std::logic_error("HashTableChaining::clear");
    }

    /// Every key, in no particular order.
    std::vector<std::string> keys() const {
        // TODO: implement. reserve(count_) once, then walk every bucket and every node
        // in every chain, push_back-ing each key.
        //
        // Two nested loops, and the result is O(capacity + size) rather than O(size) --
        // a mostly empty table still has to look at every empty bucket to know it is
        // empty. That is real, and it is why enumerating a table that was once huge is
        // slower than it looks.
        //
        // The order is whatever the bucket layout gives, and it changes on every
        // rehash. Do not sort it here to look tidy: the contract says "no particular
        // order" and the suite sorts before comparing, precisely so that nobody writes
        // code depending on it.
        throw std::logic_error("HashTableChaining::keys");
    }

private:
    /// One entry, and the link to the next entry in the same bucket.
    ///
    /// A struct with public members, and note that it holds its key *by value*: the
    /// node owns a copy of the string, so the caller's string can go out of scope
    /// immediately. Storing a `const std::string &` here instead would compile and
    /// would leave the table full of dangling references the moment a caller passed a
    /// temporary.
    struct Node {
        std::string key;
        int value;
        Node *next;
    };

    /// The node holding `key`, or nullptr. The shared walk that get, try_get and
    /// contains_key are each one line on top of.
    Node *find_node(const std::string &key) const {
        // TODO: implement. Compute the bucket with hashing::bucket_of(key, capacity()),
        // then walk from buckets_[bucket] following next until either the key matches
        // or the chain runs out.
        //
        // Compare keys with ==, which on std::string compares contents. That is worth
        // stating because the equivalent mistake in C++ looks different from the C#
        // one: `key == node->key` on two std::strings is correct, and would be a
        // pointer comparison if either side were a `const char *`.
        //
        // Comparing a cached hash first and the string only on a hash match is the
        // standard optimisation -- it turns most chain steps into an integer compare
        // rather than a memcmp. It needs the hash stored on the node, which this file
        // does not do. Worth knowing about, not worth writing yet.
        (void)key;
        throw std::logic_error("HashTableChaining::find_node");
    }

    /// Doubles the bucket array and puts every entry back where it now belongs.
    void rehash() {
        // TODO: implement. Move the existing buckets aside, assign buckets_ a vector
        // of twice the length filled with nullptr, then walk every chain of the old
        // array and relink each node into the new one.
        //
        // "Relink", not "copy". This is the method's whole lesson: a key's bucket is
        // bucket_of(key, capacity()), and the capacity has just changed, so nearly
        // every key belongs somewhere different now. Copying the old vector into the
        // new one produces a table where every lookup computes an index nothing was
        // ever stored at.
        //
        // Relinking the existing nodes rather than allocating new ones is the right
        // call here -- it allocates nothing and copies no strings -- and it has the
        // same trap clear() has, in the same shape: capture node->next before you
        // overwrite it, or you lose the rest of the chain the moment you splice the
        // node into its new bucket. Chapter 2's reverse() needed the identical
        // discipline.
        //
        // Leave count_ alone. The entries are the same entries in different places.
        //
        // `std::vector<Node *> old = std::move(buckets_);` is the idiomatic way to take
        // the old array without copying it -- and it leaves buckets_ in a valid but
        // unspecified state, so assign to it before reading it. That is the first move
        // in this repo that is doing real work rather than being incidental.
        throw std::logic_error("HashTableChaining::rehash");
    }

    std::vector<Node *> buckets_;
    std::size_t count_ = 0;
};

} // namespace dsa
