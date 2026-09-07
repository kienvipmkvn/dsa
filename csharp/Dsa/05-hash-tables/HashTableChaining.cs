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
        get
        {
            if (_buckets == null || _buckets.Length == 0) return 0;
            int longestChain = 0;
            foreach(Node? bucket in _buckets)
            {
                var temp = bucket;
                var currentChainLength = 0;
                while (temp != null)
                {
                    currentChainLength++;
                    temp = temp.Next;
                }
                if (currentChainLength > longestChain) longestChain = currentChainLength;
            }
            return longestChain;
        }
    }

    /// <summary>
    /// Stores <paramref name="value"/> under <paramref name="key"/>, replacing any
    /// existing value. Amortised O(1).
    /// </summary>
    public void Put(string key, int value)
    {
        var node = FindNode(key);
        if(node != null)
        {
            node.Value = value;
            return;
        }

        if (_count + 1 > _buckets.Length * MaxLoadFactor)
        {
            Rehash();
        }

        var index = Hashing.BucketOf(key, _buckets.Length);
        var bucket = _buckets[index];
        var newNode = new Node(key, value)
        {
            Next = bucket
        };
        _buckets[index] = newNode;
        _count++;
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
        var bucketIndex = Hashing.BucketOf(key, _buckets.Length);
        var node = _buckets[bucketIndex];
        if (node == null) return false;
        if (node.Key == key)
        {
            _buckets[bucketIndex] = node.Next;
            node.Next = null;
            _count--;
            return true;
        }
        while(node.Next != null)
        {
            if (node.Next.Key == key)
            {
                var temp = node.Next;
                node.Next = node.Next.Next;
                temp.Next = null;
                _count--;
                return true;
            }
            node = node.Next;
        }
        return false;
    }

    /// <summary>Drops every entry. Keeps the bucket array.</summary>
    public void Clear()
    {
        for (int i = 0; i < _buckets?.Length; i++)
        {
            _buckets[i] = null;
        }
        _count = 0;
    }

    /// <summary>Every key, in no particular order.</summary>
    public string[] Keys()
    {
        var rs = new string[_count];
        var index = 0;
        for (int i = 0; i < _buckets.Length; i++)
        {
            var bucket = _buckets[i];
            while (bucket != null)
            {
                rs[index++] = bucket.Key;
                bucket = bucket.Next;
            }
        }
        return rs;
    }

    /// <summary>
    /// The node holding <paramref name="key"/>, or null. The shared walk that Get,
    /// TryGet and ContainsKey are each one line on top of.
    /// </summary>
    private Node? FindNode(string key)
    {
        var bucketIndex = Hashing.BucketOf(key, _buckets.Length);
        var bucket = _buckets[bucketIndex];
        while (bucket != null)
        {
            if (bucket.Key == key) break;
            bucket = bucket.Next;
        }
        return bucket;
    }

    /// <summary>
    /// Doubles the bucket array and puts every entry back where it now belongs.
    /// </summary>
    private void Rehash()
    {

        var oldBuckets = _buckets;
        var newCapacity = _buckets.Length * 2;
        _buckets = new Node[newCapacity];
        foreach (Node? oldBucket in oldBuckets)
        {
            var current = oldBucket;
            while (current != null)
            {
                //_count = 0;
                //Put(temp.Key, temp.Value);

                var next = current.Next;

                var bucketIndex = Hashing.BucketOf(current.Key, newCapacity);
                current.Next = _buckets[bucketIndex];
                _buckets[bucketIndex] = current;

                current = next;
            }
        }
    }
}
