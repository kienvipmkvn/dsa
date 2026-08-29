using Dsa.HashTables;

namespace Dsa.Tests.HashTables;

/// <summary>
/// Every behaviour both hash tables must share, written once. HashTableChainingTests
/// and HashTableOpenAddressingTests each close the type parameter, and xunit discovers
/// the inherited [Fact]s separately for each -- so one edit here retests both.
///
/// <para>
/// The hook that makes this pull its weight is AssertMatches, which
/// HashTableOpenAddressingTests overrides to also assert Count &lt; Capacity. That
/// looks like a trivial extra line and is not: it is the invariant that guarantees an
/// empty slot exists, and an empty slot is the only thing that terminates a probe
/// loop. Every case below -- including the 2000-step random run -- silently checks
/// that the table can never be probed forever, without a single duplicated test.
/// Chaining has no such requirement and does not override.
/// </para>
///
/// <para>
/// Every case compares Keys() as a <b>sorted</b> array. The contract promises no
/// order, the real order depends on the bucket layout, and the bucket layout changes
/// on every rehash -- so a suite that compared them unsorted would be asserting
/// something the structure explicitly does not offer, and would break the first time
/// the growth policy changed.
/// </para>
///
/// <para>
/// Note how many cases here go through a resize and then keep using the table. That is
/// not padding. A rehash recomputes every key's home, so it is the single most likely
/// place for a table to lose entries, and a table that never grows past its first
/// array will not show you.
/// </para>
/// </summary>
public abstract class HashTableContractTests<TTable> where TTable : IHashTable, new()
{
    /// <summary>
    /// A table starting at a chosen capacity. The two implementations have different
    /// load-factor thresholds and so grow at different moments, which is why the
    /// growth *sequence* is tested per implementation and only its *effects* are
    /// tested here.
    /// </summary>
    protected abstract TTable WithCapacity(int capacity);

    protected static TTable TableOf(params (string Key, int Value)[] entries)
    {
        var table = new TTable();
        foreach ((string key, int value) in entries)
        {
            table.Put(key, value);
        }

        return table;
    }

    /// <summary>
    /// Asserts the table holds exactly <paramref name="expected"/>, checked through
    /// every read path there is: Count, IsEmpty, Keys, Get, TryGet, ContainsKey.
    /// Overridden by HashTableOpenAddressingTests to add the free-slot invariant.
    /// </summary>
    protected virtual void AssertMatches(TTable table, Dictionary<string, int> expected)
    {
        Assert.Equal(expected.Count, table.Count);
        Assert.Equal(expected.Count == 0, table.IsEmpty);

        string[] keys = table.Keys();
        Assert.Equal(expected.Count, keys.Length);

        string[] actualSorted = [.. keys.Order()];
        string[] expectedSorted = [.. expected.Keys.Order()];
        Assert.Equal(expectedSorted, actualSorted);

        foreach ((string key, int value) in expected)
        {
            Assert.True(table.ContainsKey(key), $"'{key}' should be present");
            Assert.Equal(value, table.Get(key));
            Assert.True(table.TryGet(key, out int fetched));
            Assert.Equal(value, fetched);
        }

        // A key nobody ever inserted, checked every time. Cheap, and it is what
        // catches a FindIndex that returns a slot it should have rejected.
        Assert.False(table.ContainsKey("absent-sentinel"));
        Assert.False(table.TryGet("absent-sentinel", out _));
    }

    /// <summary>A model dictionary, for the cases that build one up alongside.</summary>
    protected static Dictionary<string, int> Model(params (string Key, int Value)[] entries)
    {
        var model = new Dictionary<string, int>();
        foreach ((string key, int value) in entries)
        {
            model[key] = value;
        }

        return model;
    }

    // ------------------------------------------------------------------
    // Empty table
    // ------------------------------------------------------------------

    [Fact]
    public void FreshTableIsEmpty()
    {
        var table = new TTable();
        AssertMatches(table, Model());
        Assert.Empty(table.Keys());
        Assert.True(table.Capacity > 0);
    }

    [Fact]
    public void GettingFromAnEmptyTableThrows()
    {
        var table = new TTable();
        Assert.Throws<KeyNotFoundException>(() => table.Get("nothing"));
        Assert.False(table.TryGet("nothing", out int value));
        Assert.Equal(0, value);
        Assert.False(table.ContainsKey("nothing"));
    }

    [Fact]
    public void RemovingFromAnEmptyTableIsFalseNotAnError()
    {
        // Removing something absent is a no-op, not an exception. That is a design
        // choice and it is why Remove returns bool -- "delete if present" is by far
        // the common case, and forcing every caller to check first would be worse.
        var table = new TTable();
        Assert.False(table.Remove("nothing"));
        AssertMatches(table, Model());
    }

    // ------------------------------------------------------------------
    // Put and Get
    // ------------------------------------------------------------------

    [Fact]
    public void PutThenGetReturnsTheValue()
    {
        var table = new TTable();

        table.Put("cat", 1);
        AssertMatches(table, Model(("cat", 1)));

        table.Put("dog", 2);
        AssertMatches(table, Model(("cat", 1), ("dog", 2)));

        table.Put("emu", 3);
        AssertMatches(table, Model(("cat", 1), ("dog", 2), ("emu", 3)));
    }

    [Fact]
    public void PutOverwritesAnExistingKey()
    {
        // The classic Put bug in one case. A table that appends instead of overwriting
        // has two entries for "cat", a Count of 3, and a Get that returns whichever of
        // them the chain or probe order happens to reach first.
        var table = TableOf(("cat", 1), ("dog", 2));

        table.Put("cat", 99);
        AssertMatches(table, Model(("cat", 99), ("dog", 2)));
        Assert.Equal(2, table.Count);

        table.Put("cat", 100);
        table.Put("cat", 101);
        Assert.Equal(2, table.Count);
        Assert.Equal(101, table.Get("cat"));
    }

    [Fact]
    public void OverwritingRepeatedlyDoesNotGrowTheTable()
    {
        // A Put that treats an overwrite as an insertion also feeds the load factor,
        // so a table hammered with updates to one key resizes forever and fills with
        // duplicates. Capacity is the cheapest place to see it.
        var table = TableOf(("key", 0));
        int capacity = table.Capacity;

        for (int i = 0; i < 500; i++)
        {
            table.Put("key", i);
        }

        Assert.Equal(1, table.Count);
        Assert.Equal(499, table.Get("key"));
        Assert.Equal(capacity, table.Capacity);
    }

    [Fact]
    public void DifferentKeysWithTheSameValueAreSeparateEntries()
    {
        // Keys are unique; values are not, and nothing may deduplicate on value.
        var table = TableOf(("a", 7), ("b", 7), ("c", 7));

        AssertMatches(table, Model(("a", 7), ("b", 7), ("c", 7)));
        Assert.Equal(3, table.Count);
    }

    [Fact]
    public void TheEmptyStringIsAPerfectlyGoodKey()
    {
        // It hashes like anything else and must not be special-cased -- not as
        // "missing", not as "null", not as a sentinel. A HashOf that guards against
        // an empty key, or a table using "" to mean an unused slot, fails here.
        var table = TableOf(("", 42), ("a", 1));

        Assert.True(table.ContainsKey(""));
        Assert.Equal(42, table.Get(""));
        AssertMatches(table, Model(("", 42), ("a", 1)));

        Assert.True(table.Remove(""));
        AssertMatches(table, Model(("a", 1)));
    }

    [Fact]
    public void KeysComparedByContentNotByReference()
    {
        // A key read from a file or built by concatenation is a different object with
        // the same characters. A table that compares references cannot find it, which
        // makes the whole structure useless in every real program.
        var table = new TTable();
        table.Put("deploy-service", 1);

        string built = string.Concat("deploy", "-", "service");
        Assert.False(ReferenceEquals("deploy-service", built));

        Assert.True(table.ContainsKey(built));
        Assert.Equal(1, table.Get(built));

        table.Put(built, 2);
        Assert.Equal(1, table.Count);
        Assert.Equal(2, table.Get("deploy-service"));
    }

    [Fact]
    public void NullKeysAreRejected()
    {
        // Not an ArgumentOutOfRangeException and not a KeyNotFoundException: null is
        // not a key that happens to be absent, it is not a key at all. Every entry
        // point has to reject it, and they all do it in one place because they all go
        // through HashOf.
        var table = new TTable();

        Assert.Throws<ArgumentNullException>(() => table.Put(null!, 1));
        Assert.Throws<ArgumentNullException>(() => table.Get(null!));
        Assert.Throws<ArgumentNullException>(() => table.ContainsKey(null!));
        Assert.Throws<ArgumentNullException>(() => table.TryGet(null!, out _));
        Assert.Throws<ArgumentNullException>(() => table.Remove(null!));
    }

    // ------------------------------------------------------------------
    // Missing keys
    // ------------------------------------------------------------------

    [Fact]
    public void GettingAMissingKeyThrowsAndTryGetDoesNot()
    {
        var table = TableOf(("cat", 1), ("dog", 2));

        Assert.Throws<KeyNotFoundException>(() => table.Get("emu"));
        Assert.False(table.TryGet("emu", out int value));
        Assert.Equal(0, value);
        Assert.False(table.ContainsKey("emu"));

        // The failed lookups must not have inserted anything, which a probe or a walk
        // that creates the slot it was looking for very much would.
        AssertMatches(table, Model(("cat", 1), ("dog", 2)));
    }

    [Fact]
    public void AKeyThatIsAPrefixOfAnotherIsADifferentKey()
    {
        // Nothing here should ever be comparing by length, by first character, or by
        // hash alone. Two keys with the same hash must still be told apart by their
        // contents, and these four are deliberately confusable.
        var table = TableOf(("a", 1), ("ab", 2), ("abc", 3), ("abcd", 4));

        Assert.Equal(1, table.Get("a"));
        Assert.Equal(2, table.Get("ab"));
        Assert.Equal(3, table.Get("abc"));
        Assert.Equal(4, table.Get("abcd"));
        Assert.False(table.ContainsKey("abcde"));
        Assert.False(table.ContainsKey("b"));
    }

    // ------------------------------------------------------------------
    // Remove
    // ------------------------------------------------------------------

    [Fact]
    public void RemoveTakesTheEntryOutAndReportsIt()
    {
        var table = TableOf(("cat", 1), ("dog", 2), ("emu", 3));

        Assert.True(table.Remove("dog"));
        AssertMatches(table, Model(("cat", 1), ("emu", 3)));
        Assert.Throws<KeyNotFoundException>(() => table.Get("dog"));

        // Removing it again is false, and must not decrement the count a second time.
        Assert.False(table.Remove("dog"));
        Assert.Equal(2, table.Count);
    }

    [Fact]
    public void RemovingEveryKeyEmptiesTheTable()
    {
        var table = TableOf(("a", 1), ("b", 2), ("c", 3));

        Assert.True(table.Remove("a"));
        Assert.True(table.Remove("b"));
        Assert.True(table.Remove("c"));

        AssertMatches(table, Model());
        Assert.True(table.IsEmpty);
    }

    [Fact]
    public void PuttingAfterRemovingEverythingRebuildsTheTable()
    {
        // The drain-then-refill shape every chapter has, and here it is where an open
        // addressing table full of tombstones has to keep working, and where a
        // chaining table with a mis-unlinked head shows up.
        var table = TableOf(("a", 1), ("b", 2), ("c", 3));
        table.Remove("a");
        table.Remove("b");
        table.Remove("c");
        AssertMatches(table, Model());

        table.Put("d", 4);
        AssertMatches(table, Model(("d", 4)));

        table.Put("a", 9);
        AssertMatches(table, Model(("d", 4), ("a", 9)));
        Assert.Equal(9, table.Get("a"));
    }

    [Fact]
    public void RemovingBreaksNoOtherKeysLookup()
    {
        // The most important case in the file, and the one the open addressing item
        // exists for. Two hundred keys guarantees collisions by the birthday bound --
        // with that many keys in a few hundred slots, the probability of no collision
        // at all is around 1e-17 for any hash function that is not perfect -- so some
        // of the survivors below are certainly sitting past a removed key in a probe
        // sequence, or further down a chain from one.
        //
        // A Remove that empties its slot instead of tombstoning it, or a lookup that
        // stops at a tombstone, cuts those sequences and loses keys that are still
        // physically present. Nothing throws; the table just quietly forgets things.
        var table = new TTable();
        var model = new Dictionary<string, int>();

        for (int i = 0; i < 200; i++)
        {
            table.Put($"key{i}", i);
            model[$"key{i}"] = i;
        }

        AssertMatches(table, model);

        // Remove every other key, checking after each removal that no survivor was
        // collateral damage. Checking inside the loop is what makes the failure point
        // at the removal that caused it.
        for (int i = 0; i < 200; i += 2)
        {
            Assert.True(table.Remove($"key{i}"));
            model.Remove($"key{i}");

            foreach ((string key, int value) in model)
            {
                Assert.True(table.ContainsKey(key), $"lost '{key}' after removing key{i}");
                Assert.Equal(value, table.Get(key));
            }
        }

        AssertMatches(table, model);
    }

    [Fact]
    public void RemovedKeysCanBePutBack()
    {
        // On an open addressing table this is where a tombstone has to be reusable; on
        // a chaining table it is where a re-prepended node must not collide with a
        // stale link. Both fail here in the same visible way.
        var table = new TTable();
        var model = new Dictionary<string, int>();

        for (int i = 0; i < 100; i++)
        {
            table.Put($"k{i}", i);
            model[$"k{i}"] = i;
        }

        for (int i = 0; i < 100; i += 3)
        {
            table.Remove($"k{i}");
            model.Remove($"k{i}");
        }

        for (int i = 0; i < 100; i += 3)
        {
            table.Put($"k{i}", i * 10);
            model[$"k{i}"] = i * 10;
        }

        AssertMatches(table, model);
    }

    // ------------------------------------------------------------------
    // Clear
    // ------------------------------------------------------------------

    [Fact]
    public void ClearEmptiesAndTheTableIsReusable()
    {
        var table = TableOf(("a", 1), ("b", 2), ("c", 3));

        table.Clear();
        AssertMatches(table, Model());
        Assert.False(table.ContainsKey("a"));
        Assert.Throws<KeyNotFoundException>(() => table.Get("b"));

        table.Put("d", 4);
        table.Put("a", 5);
        AssertMatches(table, Model(("d", 4), ("a", 5)));
    }

    [Fact]
    public void ClearAfterManyRemovalsLeavesNothingBehind()
    {
        // Reaching Clear from a table already full of holes. An open addressing Clear
        // that resets live slots but leaves tombstones behind still reports Count 0 --
        // and then a lookup for an absent key walks all of them, or worse, a
        // half-cleared state leaves _used above _count with nothing live to explain it.
        var table = new TTable();
        for (int i = 0; i < 100; i++)
        {
            table.Put($"k{i}", i);
        }

        for (int i = 0; i < 100; i += 2)
        {
            table.Remove($"k{i}");
        }

        table.Clear();
        AssertMatches(table, Model());

        for (int i = 0; i < 100; i++)
        {
            Assert.False(table.ContainsKey($"k{i}"));
        }

        for (int i = 0; i < 50; i++)
        {
            table.Put($"k{i}", i);
        }

        Assert.Equal(50, table.Count);
        Assert.Equal(7, table.Get("k7"));
    }

    [Fact]
    public void ClearOnAnEmptyTableIsHarmless()
    {
        var table = new TTable();
        table.Clear();
        AssertMatches(table, Model());
    }

    // ------------------------------------------------------------------
    // Keys
    // ------------------------------------------------------------------

    [Fact]
    public void KeysReturnsEveryKeyExactlyOnce()
    {
        var table = TableOf(("a", 1), ("b", 2), ("c", 3), ("d", 4));
        string[] keys = table.Keys();

        Assert.Equal(4, keys.Length);
        Assert.Equal(4, keys.Distinct().Count());
        Assert.Equal(["a", "b", "c", "d"], keys.Order());
    }

    [Fact]
    public void KeysDoesNotReportRemovedKeys()
    {
        // On an open addressing table the removed key may still be sitting in its
        // slot; Keys has to test the slot state rather than whether the key field
        // looks populated.
        var table = TableOf(("a", 1), ("b", 2), ("c", 3));
        table.Remove("b");

        string[] keys = table.Keys();
        Assert.Equal(2, keys.Length);
        Assert.Equal(["a", "c"], keys.Order());
    }

    [Fact]
    public void KeysIsEmptyForAnEmptyTable()
    {
        Assert.Empty(new TTable().Keys());

        var cleared = TableOf(("a", 1));
        cleared.Clear();
        Assert.Empty(cleared.Keys());
    }

    // ------------------------------------------------------------------
    // Growth and rehashing
    // ------------------------------------------------------------------

    [Fact]
    public void GrowingRehashesEveryKey()
    {
        // A rehash recomputes every key's home, because the home depends on Capacity.
        // A rehash that copies slot for slot leaves a table where every lookup
        // computes an index nothing was stored at -- so this starts small, forces
        // several growths, and checks after each one that everything inserted so far
        // is still findable.
        var table = WithCapacity(2);
        var model = new Dictionary<string, int>();
        int growths = 0;
        int capacity = table.Capacity;

        for (int i = 0; i < 300; i++)
        {
            table.Put($"key{i}", i);
            model[$"key{i}"] = i;

            if (table.Capacity != capacity)
            {
                growths++;
                capacity = table.Capacity;
                AssertMatches(table, model);
            }
        }

        Assert.True(growths >= 5, $"expected several growths from capacity 2, saw {growths}");
        AssertMatches(table, model);
    }

    [Fact]
    public void CapacityOnlyEverGrows()
    {
        // Deliberate: the table never shrinks. Removing does not free the array, and
        // Clear does not either -- a table that shrank at its threshold would rehash
        // on every other operation while hovering there, and a Clear is usually
        // followed by a refill.
        var table = new TTable();
        for (int i = 0; i < 200; i++)
        {
            table.Put($"k{i}", i);
        }

        int grown = table.Capacity;
        Assert.True(grown >= 200);

        for (int i = 0; i < 200; i++)
        {
            table.Remove($"k{i}");
        }

        Assert.Equal(grown, table.Capacity);
        Assert.Equal(0, table.Count);

        table.Clear();
        Assert.Equal(grown, table.Capacity);
    }

    [Fact]
    public void TheTableStaysBelowItsLoadFactorAsItGrows()
    {
        // Whatever threshold an implementation picks, it has to actually enforce it:
        // a table that grows too late is a table whose O(1) claim has quietly stopped
        // being true. Count strictly less than Capacity is the weakest form of that
        // and is a hard requirement for open addressing, where it is what guarantees a
        // probe loop can terminate.
        var table = WithCapacity(2);
        for (int i = 0; i < 500; i++)
        {
            table.Put($"key{i}", i);
            Assert.True(
                table.Count < table.Capacity,
                $"table holds {table.Count} entries in {table.Capacity} slots after {i + 1} puts");
        }
    }

    [Fact]
    public void ConstructingWithANonPositiveCapacityThrows()
    {
        Assert.Throws<ArgumentOutOfRangeException>(() => WithCapacity(0));
        Assert.Throws<ArgumentOutOfRangeException>(() => WithCapacity(-1));
    }

    // ------------------------------------------------------------------
    // Volume
    // ------------------------------------------------------------------

    [Fact]
    public void TenThousandKeysAllSurvive()
    {
        // The load-bearing test for "O(1) average". Ten thousand inserts and ten
        // thousand lookups take a moment if the table is doing its job and take
        // minutes if every operation is a linear scan -- which is what a hash function
        // returning a constant, or a table that never grows, actually produces.
        const int n = 10_000;
        var table = new TTable();

        for (int i = 0; i < n; i++)
        {
            table.Put($"key-{i}", i * 2);
        }

        Assert.Equal(n, table.Count);

        for (int i = 0; i < n; i++)
        {
            Assert.Equal(i * 2, table.Get($"key-{i}"));
        }

        Assert.False(table.ContainsKey($"key-{n}"));
        Assert.Equal(n, table.Keys().Length);
        Assert.Equal(n, table.Keys().Distinct().Count());
    }

    [Fact]
    public void ChurnDoesNotDegradeOrLeak()
    {
        // A table held at a constant small size while a hundred thousand keys pass
        // through it -- the shape a cache actually runs at. This is where an open
        // addressing table that never reclaims its tombstones falls over: Count stays
        // at 50, Capacity grows without bound, and every lookup walks an ever longer
        // trail of dead slots. It does not fail an assertion first; it just gets
        // slower until this test is the slowest thing in the suite.
        var table = new TTable();

        for (int i = 0; i < 50; i++)
        {
            table.Put($"k{i}", i);
        }

        for (int i = 50; i < 100_000; i++)
        {
            table.Remove($"k{i - 50}");
            table.Put($"k{i}", i);
            Assert.Equal(50, table.Count);
        }

        Assert.Equal(99_999, table.Get("k99999"));
        Assert.False(table.ContainsKey("k0"));
        Assert.Equal(50, table.Keys().Length);
    }

    // ------------------------------------------------------------------
    // Mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void MixedTrafficMatchesAReferenceDictionary()
    {
        // The most useful test in the file: 2000 pseudo-random operations run against
        // Dictionary<string, int> in lockstep. Every silent failure this chapter can
        // produce -- an overwrite that inserted, a removal that cut someone else's
        // probe sequence, a rehash that dropped a bucket, a count that drifted --
        // surfaces here in a case nobody thought to write by hand. The seed is fixed,
        // so a failure is reproducible.
        //
        // The key space is deliberately tiny (40 keys) so that the same key is put,
        // removed and put again constantly, which is exactly the traffic that fills an
        // open addressing table with tombstones and exposes anything that mishandles
        // them. A test with unique keys throughout would miss all of it.
        var random = new Random(20260828);
        var table = new TTable();
        var model = new Dictionary<string, int>();

        for (int step = 0; step < 2000; step++)
        {
            string key = $"k{random.Next(40)}";

            switch (random.Next(8))
            {
                case 0:
                case 1:
                case 2:
                case 3:
                    int value = random.Next(1000);
                    table.Put(key, value);
                    model[key] = value;
                    break;

                case 4:
                case 5:
                    Assert.Equal(model.Remove(key), table.Remove(key));
                    break;

                case 6:
                    Assert.Equal(model.TryGetValue(key, out int expected), table.TryGet(key, out int actual));
                    if (model.ContainsKey(key))
                    {
                        Assert.Equal(expected, actual);
                    }

                    break;

                case 7 when model.Count > 25:
                    table.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, table.Count);
        }

        AssertMatches(table, model);
    }
}
