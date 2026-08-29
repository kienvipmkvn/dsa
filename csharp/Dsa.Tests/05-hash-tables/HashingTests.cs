using Dsa.HashTables;

namespace Dsa.Tests.HashTables;

/// <summary>
/// The shared hash function gets its own file because both tables depend on it and
/// neither one can test it: a table whose hash returns a constant is still completely
/// correct, and every case in HashTableContractTests passes. Only the speed changes,
/// and a test suite cannot see speed.
///
/// <para>
/// So this file tests the two things that are checkable -- that the hash is
/// deterministic, and that BucketOf always lands inside the array -- and then does the
/// one statistical assertion in the whole repo: that a thousand similar keys land in
/// several hundred different buckets. That is not a proof of a good hash. It is a
/// proof that the hash is not one of the two bad ones people actually write.
/// </para>
/// </summary>
public class HashingTests
{
    // ------------------------------------------------------------------
    // The two properties a hash function must have
    // ------------------------------------------------------------------

    [Fact]
    public void HashingTheSameKeyTwiceGivesTheSameAnswer()
    {
        // Determinism, which sounds too obvious to test until you remember that a hash
        // seeded from the clock, or from an object's identity, compiles fine. A key
        // stored under one hash and looked up under another is simply gone.
        foreach (string key in new[] { "", "a", "cat", "a longer key with spaces", "9" })
        {
            Assert.Equal(Hashing.HashOf(key), Hashing.HashOf(key));
            Assert.Equal(Hashing.HashOf(key), Hashing.HashOf(key));
        }
    }

    [Fact]
    public void EqualKeysHashEqually()
    {
        // Two distinct string objects with the same characters. A hash computed from
        // the reference rather than the contents passes the determinism case above and
        // fails here, which is the whole reason that case is not enough on its own.
        string built = string.Concat("de", "ploy");
        Assert.False(ReferenceEquals("deploy", built));
        Assert.Equal(Hashing.HashOf("deploy"), Hashing.HashOf(built));
    }

    [Fact]
    public void TheEmptyStringHashesWithoutComplaint()
    {
        // Not special, not an error, not a sentinel. The loop simply does not run.
        int hash = Hashing.HashOf("");
        Assert.Equal(hash, Hashing.HashOf(""));
        Assert.InRange(Hashing.BucketOf("", 8), 0, 7);
    }

    [Fact]
    public void NullKeysAreRejected()
    {
        Assert.Throws<ArgumentNullException>(() => Hashing.HashOf(null!));
        Assert.Throws<ArgumentNullException>(() => Hashing.BucketOf(null!, 8));
    }

    [Fact]
    public void SimilarKeysHashDifferently()
    {
        // Not a requirement in the strict sense -- a hash function is allowed to
        // collide on any pair -- but a hash that gives these the same answer is doing
        // no mixing at all, and the whole structure rests on it doing some.
        Assert.NotEqual(Hashing.HashOf("user1"), Hashing.HashOf("user2"));
        Assert.NotEqual(Hashing.HashOf("ab"), Hashing.HashOf("ba"));
        Assert.NotEqual(Hashing.HashOf("a"), Hashing.HashOf("aa"));
        Assert.NotEqual(Hashing.HashOf("cat"), Hashing.HashOf("dog"));
    }

    // ------------------------------------------------------------------
    // BucketOf -- the arithmetic, and the sign
    // ------------------------------------------------------------------

    [Fact]
    public void BucketIsAlwaysInRange()
    {
        // The negative-modulo trap, proved rather than argued. About half of all keys
        // hash to a negative int, and `negative % capacity` is negative in C#, so a
        // BucketOf that forgets the sign produces an index the caller immediately uses
        // to read an array. A hundred thousand keys across several capacities makes
        // that certain to show up, and it is the reason this case exists at all.
        foreach (int capacity in new[] { 1, 2, 3, 7, 8, 16, 1024 })
        {
            for (int i = 0; i < 100_000; i++)
            {
                int bucket = Hashing.BucketOf($"key{i}", capacity);
                Assert.InRange(bucket, 0, capacity - 1);
            }
        }
    }

    [Fact]
    public void BucketIsDeterministicForAGivenCapacity()
    {
        Assert.Equal(Hashing.BucketOf("cat", 16), Hashing.BucketOf("cat", 16));
        Assert.Equal(Hashing.BucketOf("", 16), Hashing.BucketOf("", 16));
    }

    [Fact]
    public void ACapacityOfOnePutsEverythingInBucketZero()
    {
        // Degenerate but legal, and it must not divide by anything awkward or produce
        // -0 or wrap. Every key lands in the only slot there is.
        foreach (string key in new[] { "", "a", "cat", "user1", "zzzzzzzzzz" })
        {
            Assert.Equal(0, Hashing.BucketOf(key, 1));
        }
    }

    // ------------------------------------------------------------------
    // Spread -- the property that is not required and is the entire point
    // ------------------------------------------------------------------

    [Fact]
    public void SequentialKeysSpreadAcrossBuckets()
    {
        // The one statistical assertion in the repo, and the only test that can tell
        // an O(1) hash table from an O(n) one.
        //
        // A thousand keys into 1024 buckets. A uniform hash fills about 638 of them --
        // that is 1024 * (1 - (1 - 1/1024)^1000), and the gap from 1000 is collisions,
        // which are expected and fine. The bounds below are deliberately generous
        // because the exact number depends on the hash; what they rule out is the two
        // hashes people actually write by accident:
        //
        //   return 0;            1 bucket used, one chain 1000 nodes long
        //   return key.Length;   about 5 buckets used, and this is the sneaky one --
        //                        it is deterministic, it satisfies both of the stated
        //                        requirements, and it makes the table a linked list
        //
        // Sequential keys are the right input because they are the realistic hostile
        // case: "user1", "user2", "session-1000" and so on differ in one or two
        // characters, and a hash that does not smear its low bits upwards puts all of
        // them in a handful of adjacent buckets.
        const int capacity = 1024;
        var counts = new int[capacity];

        for (int i = 0; i < 1000; i++)
        {
            counts[Hashing.BucketOf($"key{i}", capacity)]++;
        }

        int used = counts.Count(c => c > 0);
        int fullest = counts.Max();

        Assert.True(used > 400, $"only {used} of {capacity} buckets used -- the hash is not spreading");
        Assert.True(fullest < 25, $"one bucket holds {fullest} keys -- the hash is clustering");
    }

    [Fact]
    public void KeysDifferingOnlyInTheLastCharacterSpreadOut()
    {
        // The property the multiply in FNV-1a exists for. XOR alone would put these 26
        // keys in 26 adjacent buckets; the multiply smears the changed low bits across
        // the whole word first, so they scatter.
        const int capacity = 64;
        var buckets = new System.Collections.Generic.HashSet<int>();

        for (char c = 'a'; c <= 'z'; c++)
        {
            buckets.Add(Hashing.BucketOf($"prefix-{c}", capacity));
        }

        Assert.True(buckets.Count > 12, $"26 near-identical keys landed in only {buckets.Count} buckets");
    }

    [Fact]
    public void LongKeysStillSpread()
    {
        // A hash that only looks at the first few characters -- a real optimisation in
        // some libraries, and a disaster when the keys are URLs or file paths sharing
        // a long prefix.
        const int capacity = 256;
        var buckets = new System.Collections.Generic.HashSet<int>();

        for (int i = 0; i < 200; i++)
        {
            buckets.Add(Hashing.BucketOf($"https://example.com/very/long/shared/prefix/resource/{i}", capacity));
        }

        Assert.True(buckets.Count > 80, $"200 long keys sharing a prefix landed in only {buckets.Count} buckets");
    }
}
