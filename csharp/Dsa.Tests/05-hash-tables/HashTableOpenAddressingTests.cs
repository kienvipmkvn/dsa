using Dsa.HashTables;

namespace Dsa.Tests.HashTables;

/// <summary>
/// Runs the whole shared contract against HashTableOpenAddressing, plus the cases that
/// only mean anything when there is nowhere else to put a colliding key.
///
/// <para>
/// This is the class that strengthens the shared suite. AssertMatches below adds one
/// assertion -- Count is strictly less than Capacity -- and that one line is the
/// reason every probe loop in the implementation is allowed to have no termination
/// guard. A probe walks forward until it hits an empty slot; if the table can ever
/// fill completely, a lookup for an absent key wraps around forever and the test
/// process hangs rather than failing. Asserting it after every operation in the
/// inherited suite turns that hang into a normal red test at the operation that caused
/// it.
/// </para>
/// </summary>
public class HashTableOpenAddressingTests : HashTableContractTests<HashTableOpenAddressing>
{
    protected override HashTableOpenAddressing WithCapacity(int capacity) => new(capacity);

    protected override void AssertMatches(HashTableOpenAddressing table, Dictionary<string, int> expected)
    {
        base.AssertMatches(table, expected);

        // The invariant that makes probing terminate. Live entries plus tombstones
        // must also leave room, which is the stronger form and what the load factor
        // actually enforces -- but Count < Capacity is the part that is a hard
        // correctness requirement rather than a performance one.
        Assert.True(
            table.Count < table.Capacity,
            $"{table.Count} live entries in {table.Capacity} slots -- a probe for an absent key cannot terminate");

        Assert.True(
            table.Count + table.Tombstones <= table.Capacity,
            $"{table.Count} entries plus {table.Tombstones} tombstones exceeds {table.Capacity} slots");

        Assert.True(table.Tombstones >= 0, "tombstone count went negative -- _used and _count disagree");
    }

    // ------------------------------------------------------------------
    // Growth
    // ------------------------------------------------------------------

    [Fact]
    public void CapacityDoublesWhenTheLoadFactorIsExceeded()
    {
        // Pins down the exact predicate the file specifies: grow when
        // (_used + 1) / Capacity would be strictly greater than 0.5.
        //
        // Starting at 4: the first put takes it to 0.25 and the second to exactly 0.5,
        // neither of which exceeds 0.5. The third would make it 0.75 and grows.
        //
        // The threshold is lower than the chaining table's on purpose -- primary
        // clustering makes linear probing slow long before the array is full -- so the
        // two implementations deliberately do not grow at the same moment, and this is
        // why the growth cases live in the per-implementation files.
        var table = new HashTableOpenAddressing(4);
        Assert.Equal(4, table.Capacity);

        table.Put("a", 1);
        Assert.Equal(4, table.Capacity);

        table.Put("b", 2);
        Assert.Equal(4, table.Capacity);

        table.Put("c", 3);
        Assert.Equal(8, table.Capacity);

        table.Put("d", 4);
        Assert.Equal(8, table.Capacity);

        table.Put("e", 5);
        Assert.Equal(16, table.Capacity);

        AssertMatches(table, Model(("a", 1), ("b", 2), ("c", 3), ("d", 4), ("e", 5)));
    }

    [Fact]
    public void ThereIsAlwaysAtLeastOneFreeSlot()
    {
        // Stated separately from AssertMatches because it is the thing the whole
        // design rests on, and because this version watches it through a workload of
        // removals as well as insertions -- where the count that matters is entries
        // plus tombstones, not entries alone.
        var table = new HashTableOpenAddressing(2);

        for (int i = 0; i < 1000; i++)
        {
            table.Put($"k{i}", i);
            if (i % 3 == 0)
            {
                table.Remove($"k{i / 2}");
            }

            Assert.True(
                table.Count + table.Tombstones < table.Capacity,
                $"no free slot left after {i + 1} puts: {table.Count} entries + {table.Tombstones} tombstones in {table.Capacity}");
        }
    }

    // ------------------------------------------------------------------
    // Tombstones
    // ------------------------------------------------------------------

    [Fact]
    public void RemovingLeavesATombstoneRatherThanAHole()
    {
        // The mechanism, checked directly rather than only through its consequences.
        // A Remove that empties the slot reports zero tombstones here and then loses
        // keys somewhere else entirely, which is a much harder failure to read.
        var table = new HashTableOpenAddressing();
        for (int i = 0; i < 20; i++)
        {
            table.Put($"k{i}", i);
        }

        Assert.Equal(0, table.Tombstones);

        table.Remove("k5");
        Assert.Equal(1, table.Tombstones);
        Assert.Equal(19, table.Count);

        table.Remove("k6");
        table.Remove("k7");
        Assert.Equal(3, table.Tombstones);
        Assert.Equal(17, table.Count);

        // Removing something absent creates nothing.
        Assert.False(table.Remove("k5"));
        Assert.False(table.Remove("nope"));
        Assert.Equal(3, table.Tombstones);
    }

    [Fact]
    public void PuttingAKeyBackReusesItsTombstone()
    {
        // A tombstone is a free slot for insertion purposes, and reusing it is what
        // stops a table that churns one key from growing forever. A Put that always
        // insists on an Empty slot leaves the tombstone count climbing on every cycle.
        var table = new HashTableOpenAddressing();
        for (int i = 0; i < 20; i++)
        {
            table.Put($"k{i}", i);
        }

        int capacity = table.Capacity;

        for (int round = 0; round < 500; round++)
        {
            table.Remove("k5");
            Assert.Equal(19, table.Count);

            table.Put("k5", round);
            Assert.Equal(20, table.Count);
            Assert.Equal(round, table.Get("k5"));
        }

        Assert.Equal(capacity, table.Capacity);
        Assert.True(
            table.Tombstones <= 1,
            $"{table.Tombstones} tombstones after 500 remove/put cycles on one key -- they are not being reused");
    }

    [Fact]
    public void PutOverAKeyThatMovedPastATombstone()
    {
        // The subtle half of Put. When the probe passes a tombstone it has to remember
        // it and *keep going*, because the key may already exist further along the
        // sequence. A Put that stops at the first tombstone and inserts there ends up
        // with two slots claiming the same key: Count is one too high, and which value
        // Get returns depends on which slot the probe reaches first.
        //
        // Built by filling a small table, punching holes in it, and then overwriting
        // every key that is still there. With this many keys in this few slots, some
        // of those overwrites certainly probe past a tombstone.
        var table = new HashTableOpenAddressing(2);
        var model = new Dictionary<string, int>();

        for (int i = 0; i < 300; i++)
        {
            table.Put($"k{i}", i);
            model[$"k{i}"] = i;
        }

        for (int i = 0; i < 300; i += 2)
        {
            table.Remove($"k{i}");
            model.Remove($"k{i}");
        }

        Assert.True(table.Tombstones > 0, "expected tombstones to probe past");

        foreach (string key in model.Keys.ToArray())
        {
            table.Put(key, 999);
            model[key] = 999;
            Assert.Equal(model.Count, table.Count);
        }

        AssertMatches(table, model);
    }

    [Fact]
    public void TombstonesAreReclaimedByGrowing()
    {
        // The reason the rehash trigger watches _used rather than _count. Churn a
        // table hard: Count stays put, but every remove leaves a tombstone and every
        // put may add one more not-free slot. A table that grows on _count alone never
        // rehashes, never reclaims, and ends up walking a trail of dead slots on every
        // single lookup -- a table that is technically correct and unusably slow.
        //
        // A table that grows on _used does rehash, and a rehash drops every tombstone
        // on the floor. So the tombstone count has to come back down, repeatedly.
        var table = new HashTableOpenAddressing();
        int reclaimed = 0;
        int previous = 0;

        for (int i = 0; i < 5000; i++)
        {
            table.Put($"k{i}", i);
            if (i >= 30)
            {
                table.Remove($"k{i - 30}");
            }

            if (table.Tombstones < previous)
            {
                reclaimed++;
            }

            previous = table.Tombstones;
        }

        Assert.True(reclaimed > 0, "tombstones were never reclaimed -- the rehash trigger is watching Count");
        Assert.Equal(30, table.Count);

        // And the thirty that are supposed to be there still are, after all of it.
        for (int i = 4970; i < 5000; i++)
        {
            Assert.Equal(i, table.Get($"k{i}"));
        }
    }

    [Fact]
    public void ClearRemovesTombstonesToo()
    {
        var table = new HashTableOpenAddressing();
        for (int i = 0; i < 20; i++)
        {
            table.Put($"k{i}", i);
        }

        for (int i = 0; i < 20; i += 2)
        {
            table.Remove($"k{i}");
        }

        Assert.True(table.Tombstones > 0);

        table.Clear();
        Assert.Equal(0, table.Count);
        Assert.Equal(0, table.Tombstones);
        AssertMatches(table, Model());
    }

    [Fact]
    public void TheLoadFactorCountsTombstones()
    {
        // A tombstone occupies the array and slows every probe that walks it, so for
        // the purpose of "how full is this table?" it is exactly as bad as a live
        // entry. A LoadFactor computed from Count alone reports a nearly empty table
        // that is in fact nearly full.
        var table = new HashTableOpenAddressing(16);
        for (int i = 0; i < 6; i++)
        {
            table.Put($"k{i}", i);
        }

        double full = table.LoadFactor;
        Assert.True(full > 0);

        table.Remove("k0");
        table.Remove("k1");

        Assert.Equal(4, table.Count);
        Assert.Equal(2, table.Tombstones);
        Assert.Equal(full, table.LoadFactor);
    }
}
