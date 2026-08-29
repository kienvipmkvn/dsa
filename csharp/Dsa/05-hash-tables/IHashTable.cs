// Hash Table -- the contract both implementations share  [structure]
//
// Every structure in this repo so far has been O(1) by *position* and O(n) by
// *content*. DynamicArray answers "what is at index 7?" instantly and "where is 42?"
// only by looking at everything. The linked list, the stack, the queue -- all the
// same. Contains has been a loop in every single chapter.
//
// A hash table is the answer to that, and it is the most useful data structure there
// is. It answers "what is stored under this key?" in constant time, where the key can
// be anything -- a string, a URL, a user id -- rather than a position you happened to
// remember.
//
// The idea is one sentence: turn the key into a number, and use that number as an
// index. Everything else in this chapter is dealing with the consequences.
//
//     "banana"  --hash-->  1189352348  --% 8-->  4
//
//                _buckets:  [ ][ ][ ][ ][banana][ ][ ][ ]
//                                        ^
//                                        index 4, computed rather than remembered
//
// The consequence is collisions
// -----------------------------
// The hash of a key is a huge number and the array is small, so squeezing it into
// range with `% Capacity` throws almost all of it away. Two different keys will land
// in the same slot -- not occasionally, but constantly. With 23 keys in a table of
// 365 slots the odds of at least one collision are already better than even; that is
// the birthday paradox, and it is why "just use a bigger array" is not an answer.
//
// So a hash table is not really "an array indexed by hash". It is an array indexed by
// hash, *plus a plan for when two keys want the same slot*. There are exactly two
// plans, and this chapter writes both:
//
//   HashTableChaining         Each slot holds a linked list. Colliding keys join the
//                             list. Chapter 2's singly linked list, one per bucket.
//   HashTableOpenAddressing   Each slot holds one entry. A colliding key walks
//                             forward until it finds a free slot. No lists, no nodes,
//                             no allocation per entry -- and a much harder Remove.
//
// The third item builds on them:
//
//   HashSet                   A table with the values thrown away. Owns one, stores
//                             nothing itself.
//
// The other consequence is that O(1) is conditional
// -------------------------------------------------
// "Constant time" is true only while the table is mostly empty. Put n keys into a
// table with n slots and the average chain is one entry long; put them into a table
// with 4 slots and the average chain is n/4, and Get is a linear scan wearing a hat.
//
// The ratio Count / Capacity is the **load factor**, and keeping it below a threshold
// -- 0.75 is the usual choice, and is what both files here use -- is the entire
// difference between O(1) and O(n). When the table crosses it, it allocates a bigger
// array and puts every existing key back in. That is a **rehash**, not a copy: the
// bucket index of a key depends on Capacity, so every single key belongs somewhere
// different in the new array. It is the most expensive thing either file does and the
// most common thing to get wrong.
//
// Why this chapter has no HashTableBase
// -------------------------------------
// Same answer as the stacks and queues chapters. HashTableChaining walks a chain of
// nodes; HashTableOpenAddressing does index arithmetic on a flat array and has a
// concept -- the tombstone -- that the other has never heard of. Not one shared line,
// so what they share is a contract, and a contract with no implementation behind it
// is an interface.
//
// The one thing they genuinely do share is the hash function itself, which is why it
// lives in Hashing.cs rather than being written twice.
//
// Why this chapter *does* have a composition item, unlike chapter 4
// -----------------------------------------------------------------
// Chapter 4 had no composition item and said why: Deque needed *more* than
// CircularQueue exposed, and you cannot build a wider structure out of a narrower one.
// HashSet is the opposite case, and is the same shape as MinStack. A set needs
// strictly *less* than a table already offers -- it is a table whose values nobody
// looks at -- so it can hold one and delegate. It stores nothing itself.
//
// Where you will meet this: Dictionary<K,V> and HashSet<T> in C#, unordered_map and
// unordered_set in C++, dict and set in Python, objects and Maps in JavaScript. Also
// every database index that is not a B-tree, every cache, every "have I seen this
// before?" check, and the de-duplication step of nearly every pipeline. It is
// probably the structure you will use most and implement least.
//
// Time (average, at a load factor below the threshold):
//        Put / Get / TryGet / ContainsKey / Remove   O(1)
//        Count / Capacity / IsEmpty                  O(1)
//        Keys / Clear                                O(Capacity)
// Time (worst case, all keys colliding):
//        everything above becomes                    O(n)
// Space: O(Capacity), plus one node per entry for chaining and nothing extra for
//        open addressing
//
// That worst case is not hypothetical. It is what a bad hash function gives you, and
// it is a denial-of-service attack against any server that hash-tables untrusted keys
// -- which is why real implementations seed their hash with a per-process random
// value. This chapter does not, because a deterministic hash is testable, but the
// tests do check that the hash spreads keys out rather than piling them up.
//
// Porting this to C++
// -------------------
//   * The bucket index is a trap in C# that C++ does not have. Hashing.HashOf returns
//     an int here, which can be negative, and `negative % capacity` is negative in C#
//     -- an immediate IndexOutOfRangeException. The C++ hash returns std::size_t,
//     which is unsigned, so the modulo is always in range. See Hashing.BucketOf.
//   * TryGet's `out` parameter becomes a reference parameter. C++ has no `out`, so
//     the C++ contract is `bool try_get(const std::string &key, int &out) const`.
//   * There is no null string in C++ -- std::string is a value -- so the
//     ArgumentNullException cases here have no counterpart there. An empty key is
//     still a perfectly good key on both sides, and both suites check it.

namespace Dsa.HashTables;

/// <summary>
/// Everything a hash table must do: a map from string keys to int values. Keys are
/// unique; values are not.
///
/// <para>
/// Note what is missing, and that the omission is the structure. There is no order of
/// any kind -- no First, no index, no sorted anything -- and Keys explicitly promises
/// nothing about the order it returns. A hash table trades ordering away for constant
/// time, and any code that starts relying on the order it happens to observe will
/// break the next time the table resizes. That is the single most common way people
/// misuse this structure.
/// </para>
/// </summary>
public interface IHashTable
{
    /// <summary>How many key/value pairs are stored.</summary>
    int Count { get; }

    /// <summary>
    /// How many slots the table currently has. Not something a caller should normally
    /// care about -- it is here because the relationship between Count and Capacity
    /// is the whole performance story, and the tests need to be able to see it.
    /// </summary>
    int Capacity { get; }

    bool IsEmpty { get; }

    /// <summary>
    /// Stores <paramref name="value"/> under <paramref name="key"/>, replacing any
    /// value already stored under that key. Amortised O(1).
    /// </summary>
    void Put(string key, int value);

    /// <summary>
    /// The value stored under <paramref name="key"/>. Throws
    /// <see cref="KeyNotFoundException"/> when there is none.
    /// </summary>
    int Get(string key);

    /// <summary>
    /// The value stored under <paramref name="key"/>, if there is one. Returns false
    /// rather than throwing when there is not.
    ///
    /// <para>
    /// Worth having alongside Get, and not just for tidiness: "look it up, and if it
    /// is missing do something else" is the common case, and writing it with Get
    /// means either two lookups (ContainsKey then Get) or an exception on a path that
    /// is not exceptional. This is why the BCL grew TryGetValue.
    /// </para>
    /// </summary>
    bool TryGet(string key, out int value);

    /// <summary>Whether anything is stored under <paramref name="key"/>.</summary>
    bool ContainsKey(string key);

    /// <summary>
    /// Removes the entry stored under <paramref name="key"/>. Returns true if there
    /// was one, false if the key was not present -- removing something absent is not
    /// an error.
    /// </summary>
    bool Remove(string key);

    /// <summary>Drops every entry.</summary>
    void Clear();

    /// <summary>
    /// Every key in the table, <b>in no particular order</b>. The suite always sorts
    /// this before comparing, because the order really is arbitrary and really does
    /// change when the table resizes.
    /// </summary>
    string[] Keys();
}
