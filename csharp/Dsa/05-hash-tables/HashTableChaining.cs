// Hash Table (separate chaining)  [structure]
//
// The first of the two answers to "what if two keys want the same slot?", and the
// simpler one: let them both have it.
//
// Each bucket does not hold an entry. It holds the *head of a linked list* of every
// entry whose key hashed to that bucket -- chapter 2's singly linked list, one per
// bucket, usually zero or one node long:
//
//     _buckets:  [0] -> null
//                [1] -> ("cat", 3) -> null
//                [2] -> null
//                [3] -> ("dog", 7) -> ("emu", 1) -> null       <-- a collision
//                [4] -> null
//                [5] -> ("fox", 9) -> null
//                [6] -> null
//                [7] -> null
//
// "dog" and "emu" both hashed to bucket 3. Neither had to move, neither displaced the
// other, and finding either one is: compute the bucket, then walk a list that is
// almost always one node long. That "almost always" is the load factor doing its job.
//
// Every operation is the same three steps
// ---------------------------------------
//   1. bucket = Hashing.BucketOf(key, Capacity)
//   2. walk _buckets[bucket] comparing keys
//   3. do the thing -- read it, overwrite it, unlink it, or prepend a new node
//
// Step 2 is why FindNode exists: Get, TryGet and ContainsKey are all step 3 with a
// different ending, so they are written out below in terms of one shared walk. Put
// and Remove need the walk *and* the node before it, so they do their own.
//
// New nodes go at the *front* of the chain, not the back. It is O(1) instead of O(n),
// nothing depends on chain order, and it is the reason a bucket's list needs no tail
// pointer -- exactly the argument LinkedStack made for pushing at the head.
//
// The classic bugs, and which test catches each
// ---------------------------------------------
//   * Put appends a second node for a key that is already present, instead of
//     overwriting the one that is there. The table now has two entries for one key,
//     Count is wrong, and which one Get finds depends on chain order. Caught by
//     PutOverwritesAnExistingKey and, loudly, by the mixed-traffic run.
//   * Remove unlinks by pointing the previous node past the wrong node, or forgets
//     the head case where there is no previous node. Caught by
//     RemovingTheHeadOfAChain and RemovingTheMiddleOfAChain, which is why the
//     collision tests build chains three deep rather than two.
//   * Count is maintained separately from the chains and drifts out of step -- Put
//     incrementing it on an overwrite, or Remove decrementing it for a key that was
//     not there. Caught everywhere, because AssertMatches checks Count against the
//     model after every operation.
//   * Rehash puts the entries back at their *old* bucket index. The bucket depends on
//     Capacity, so every key belongs somewhere new after a grow; reusing the old
//     index means the keys are all still findable only if you look in the wrong place
//     consistently, which Get does not. Caught by GrowingRehashesEveryKey.
//   * Rehash reuses the existing Node objects but forgets to null their Next pointers
//     before relinking, splicing unrelated chains together. Caught by the same test,
//     as a Count that has silently doubled.
//
// Time:  Put / Get / TryGet / ContainsKey / Remove   O(1) average, O(n) worst case
//        Keys / Clear                                O(Capacity + Count)
// Space: O(Capacity) for the bucket array, plus one node per entry -- a reference,
//        a string reference, an int, and object overhead. That per-node allocation
//        is the price chaining pays and open addressing does not.
//
// Porting this to C++
// -------------------
//   * The nodes are raw pointers there, so the C++ version has a destructor, a
//     deleted copy constructor, and a Clear that actually deletes rather than just
//     dropping references. That is chapter 2's linked list all over again, once per
//     bucket, and it is the reason the C++ file is the longer of the two.
//   * The bucket array is a std::vector<Node *>, so the vector owns the array and the
//     class owns the nodes -- two different kinds of ownership in one structure,
//     which is worth noticing.

namespace Dsa.HashTables;

/// <summary>
/// A hash table that resolves collisions by chaining: each bucket is the head of a
/// linked list of the entries that landed there.
/// </summary>
public sealed class HashTableChaining : IHashTable
{
    /// <summary>
    /// One entry, and the link to the next entry in the same bucket. A private nested
    /// class because nothing outside this file has any business holding one.
    /// </summary>
    private sealed class Node(string key, int value)
    {
        public readonly string Key = key;

        /// <summary>Not readonly: Put overwrites this in place rather than relinking.</summary>
        public int Value = value;

        public Node? Next;
    }

    /// <summary>
    /// Eight is arbitrary but not silly: big enough that a handful of entries never
    /// collide, small enough that an empty table is cheap. A power of two so that the
    /// growth sequence stays a doubling.
    /// </summary>
    private const int DefaultCapacity = 8;

    /// <summary>
    /// Grow once Count / Capacity would exceed this. 0.75 is the conventional choice
    /// and is what Dictionary&lt;K,V&gt; and java.util.HashMap both use: high enough
    /// that most of the array is in use, low enough that most chains are one node.
    /// </summary>
    private const double MaxLoadFactor = 0.75;

    private Node?[] _buckets;

    private int _count;

    /// <summary>A table with the default capacity.</summary>
    public HashTableChaining() : this(DefaultCapacity)
    {
    }

    /// <summary>
    /// A table with a chosen starting capacity. Written out rather than stubbed: it
    /// is a guard and an allocation, and no part of it is the exercise.
    ///
    /// <para>
    /// It exists mainly so that the tests can build a table too small for what they
    /// are about to put in it, and so guarantee collisions no matter how good the
    /// hash function turns out to be. Ten keys in four buckets collide by pigeonhole,
    /// and there is no other way to force that from outside.
    /// </para>
    /// </summary>
    public HashTableChaining(int capacity)
    {
        if (capacity < 1)
        {
            throw new ArgumentOutOfRangeException(nameof(capacity), capacity, "capacity must be at least 1");
        }

        _buckets = new Node?[capacity];
    }

    public int Count => _count;

    public int Capacity => _buckets.Length;

    public bool IsEmpty => _count == 0;

    /// <summary>
    /// Count divided by Capacity -- how full the table is. The number the whole
    /// performance argument rests on: below the threshold chains are short and
    /// everything is O(1); let it climb and this degenerates into a linked list.
    /// </summary>
    public double LoadFactor => (double)_count / _buckets.Length;

    /// <summary>
    /// The length of the longest chain. Not part of IHashTable -- open addressing has
    /// no chains -- and not something a caller should want. It is here because it is
    /// the only way to test that the hash function actually spreads keys out:
    /// HashTableChainingTests puts a thousand sequential keys in and checks that no
    /// chain got unreasonably long, which a correct-but-useless hash would fail.
    /// </summary>
    public int LongestChain
    {
        // TODO: implement. Walk every bucket, count the nodes in each chain, return
        // the largest count. O(Capacity + Count), and an empty table has a longest
        // chain of 0.
        get => throw new NotImplementedException();
    }

    /// <summary>
    /// Stores <paramref name="value"/> under <paramref name="key"/>, replacing any
    /// existing value. Amortised O(1).
    /// </summary>
    public void Put(string key, int value)
    {
        // TODO: implement. Four steps, and the order of the first two matters.
        //
        // 1. Look for the key first. If a node with this key already exists, assign
        //    its Value and return -- do NOT touch _count, and do NOT grow. An
        //    overwrite is not a new entry. Getting this wrong is the classic bug of
        //    the method: the table ends up with two nodes claiming the same key.
        // 2. Only now consider growing. If (_count + 1) would push LoadFactor past
        //    MaxLoadFactor, call Rehash first -- which changes Capacity, and
        //    therefore changes which bucket the new key belongs in, so the bucket
        //    index must be computed after the rehash and not before.
        // 3. Prepend a new Node to the front of its bucket: the new node's Next is
        //    the current head, and the bucket then points at the new node. Front, not
        //    back -- O(1) instead of O(n), and nothing depends on chain order.
        // 4. Increment _count.
        //
        // Note that HashOf does the null check, so a null key throws from step 1
        // without any explicit guard here.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The value stored under <paramref name="key"/>.
    ///
    /// <para>
    /// Written out, not stubbed: it is FindNode with an ending. Note the exception --
    /// KeyNotFoundException, which is neither of the two this repo has used so far.
    /// "Pop from an empty stack" was a bad *state*; "index 7 of 3" was a bad
    /// *argument*; a missing key is neither, because the same call would have been
    /// perfectly fine a moment ago and the caller may have had no way to know. The
    /// BCL gives it its own type, and so does this.
    /// </para>
    /// </summary>
    public int Get(string key)
    {
        Node? node = FindNode(key);
        if (node is null)
        {
            throw new KeyNotFoundException($"no entry for key '{key}'");
        }

        return node.Value;
    }

    /// <summary>The value under <paramref name="key"/>, if there is one.</summary>
    public bool TryGet(string key, out int value)
    {
        Node? node = FindNode(key);
        value = node?.Value ?? 0;
        return node is not null;
    }

    /// <summary>Whether anything is stored under <paramref name="key"/>.</summary>
    public bool ContainsKey(string key) => FindNode(key) is not null;

    /// <summary>
    /// Removes the entry under <paramref name="key"/>. Returns whether there was one.
    /// </summary>
    public bool Remove(string key)
    {
        // TODO: implement. Find the bucket, then walk its chain keeping a reference to
        // the node *before* the one you are looking at -- the same two-pointer walk
        // RemoveAt used in chapter 2's singly linked list, and for the same reason: a
        // singly linked node cannot unlink itself.
        //
        // When the key is found, unlink it. Two cases, and forgetting the first is the
        // classic bug:
        //   * it is the head of the chain, so `previous` is still null -- point
        //     _buckets[bucket] at node.Next.
        //   * it is further along -- point previous.Next at node.Next.
        //
        // Then decrement _count and return true. Return false without touching _count
        // if the walk runs off the end: removing an absent key is a no-op, not an
        // error, which is why this returns bool rather than throwing.
        //
        // Deliberately not shrinking the table. Capacity only ever goes up, for the
        // same reason every other structure in this repo keeps its buffer: a removal
        // is very often followed by an insertion, and shrinking at the threshold makes
        // a table hovering there rehash on every other operation.
        throw new NotImplementedException();
    }

    /// <summary>Drops every entry. Keeps the bucket array.</summary>
    public void Clear()
    {
        // TODO: implement. Set every bucket to null and _count to 0.
        //
        // Nulling the buckets is what lets go of the chains: nothing else references
        // those nodes, so the garbage collector takes the whole chain with the head.
        // In C++ this same method has to walk each chain deleting node by node, which
        // is the clearest single illustration in the repo of what a GC is doing for
        // you -- compare the two files side by side at this method.
        //
        // Array.Clear(_buckets) is the tidy way to write it. Deliberately not
        // reallocating a smaller array: a Clear is usually followed by a refill.
        throw new NotImplementedException();
    }

    /// <summary>Every key, in no particular order.</summary>
    public string[] Keys()
    {
        // TODO: implement. Allocate string[_count], then walk every bucket and every
        // node in every chain, writing keys into the array as you go.
        //
        // Two loops, nested, and the result is O(Capacity + Count) rather than
        // O(Count) -- a mostly empty table still has to look at every empty bucket to
        // know it is empty. That is real, and it is why enumerating a hash table that
        // was once huge and is now nearly empty is slower than it looks.
        //
        // The order the keys come out in is whatever the bucket layout happens to
        // give, which changes on every rehash. Do not sort them here to make it look
        // tidier: the contract says "no particular order" and the tests sort before
        // comparing, precisely so that nobody writes code depending on it.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The node holding <paramref name="key"/>, or null. The shared walk that Get,
    /// TryGet and ContainsKey are each one line on top of.
    /// </summary>
    private Node? FindNode(string key)
    {
        // TODO: implement. Compute the bucket with Hashing.BucketOf(key, Capacity),
        // then walk from _buckets[bucket] following Next until either the key matches
        // or the chain runs out.
        //
        // Compare keys with == (or string.Equals), which compares *contents* in C#.
        // ReferenceEquals would be wrong: a key read from a file or built by
        // concatenation is a different object with the same characters, and a table
        // that cannot find it is useless. ContainsComparesContentsNotReferences is
        // there to catch it.
        //
        // Comparing the hash first and the string only on a hash match is the standard
        // optimisation -- it turns most chain steps into an int comparison instead of
        // a string one. It needs the hash cached on the node, which this file does not
        // do. Worth knowing about, not worth writing yet.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Doubles the bucket array and puts every entry back where it now belongs.
    /// </summary>
    private void Rehash()
    {
        // TODO: implement. Keep a reference to the old bucket array, allocate a new
        // one of twice the length, point _buckets at it, then walk every chain of the
        // old array and re-insert each entry into the new one.
        //
        // "Re-insert", not "copy". This is the method's whole lesson: a key's bucket
        // is BucketOf(key, Capacity), and Capacity has just changed, so nearly every
        // key belongs somewhere different now. Copying the old array into the new one
        // slot for slot produces a table where every lookup computes an index nothing
        // was ever stored at.
        //
        // Two ways to do the re-insert, and one of them has a trap:
        //   * Call Put for each entry. Simple, correct, and does redundant work: Put
        //     checks for an existing key that cannot possibly be there, and checks the
        //     load factor on a table that was just resized. It also needs _count reset
        //     to 0 first or the count doubles.
        //   * Relink the existing Node objects into the new array. Faster, allocates
        //     nothing -- and you must capture node.Next *before* overwriting it, or
        //     you lose the rest of the chain the moment you splice the node in. Write
        //     this version, carefully: it is the same "save the next pointer before
        //     you clobber it" discipline chapter 2's Reverse needed.
        //
        // Leave _count alone if you relink; it has not changed. The entries are the
        // same entries in different places.
        throw new NotImplementedException();
    }
}
