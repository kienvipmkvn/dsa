using Dsa.HashTables;

namespace Dsa.Tests.HashTables;

/// <summary>
/// Runs the whole shared contract against HashTableChaining -- every [Fact] in
/// HashTableContractTests is inherited and discovered here -- plus the cases that only
/// mean anything when the colliding entries live in linked lists.
///
/// <para>
/// Note that AssertMatches is <b>not</b> overridden. Chaining has no invariant to add:
/// a chain can be any length, the table works at any load factor, and nothing here can
/// loop forever. That is genuinely the difference between the two implementations, and
/// the fact that only one of them needs a stronger assertion is worth noticing rather
/// than papering over.
/// </para>
/// </summary>
public class HashTableChainingTests : HashTableContractTests<HashTableChaining>
{
    protected override HashTableChaining WithCapacity(int capacity) => new(capacity);

    // ------------------------------------------------------------------
    // Growth
    // ------------------------------------------------------------------

    [Fact]
    public void CapacityDoublesWhenTheLoadFactorIsExceeded()
    {
        // Pins down the exact predicate the file specifies: grow when
        // (Count + 1) / Capacity would be strictly greater than 0.75.
        //
        // Starting at 4: the first three puts leave the load factor at 0.25, 0.5 and
        // exactly 0.75 -- and 0.75 does not exceed 0.75, so none of them grows. The
        // fourth would make it 1.0 and does.
        //
        // If this fails at the third put rather than the fourth, the comparison is >=
        // where it should be >. If it never fires, the arithmetic is integer division:
        // (Count + 1) / Capacity is 0 for every table that is not already overfull,
        // which is a check that can never be true. Cast to double.
        var table = new HashTableChaining(4);
        Assert.Equal(4, table.Capacity);

        table.Put("a", 1);
        Assert.Equal(4, table.Capacity);

        table.Put("b", 2);
        Assert.Equal(4, table.Capacity);

        table.Put("c", 3);
        Assert.Equal(4, table.Capacity);

        table.Put("d", 4);
        Assert.Equal(8, table.Capacity);

        table.Put("e", 5);
        table.Put("f", 6);
        Assert.Equal(8, table.Capacity);

        table.Put("g", 7);
        Assert.Equal(16, table.Capacity);

        // Everything survived all of it.
        AssertMatches(table, Model(("a", 1), ("b", 2), ("c", 3), ("d", 4), ("e", 5), ("f", 6), ("g", 7)));
    }

    [Fact]
    public void TheLoadFactorReportsWhatItShould()
    {
        var table = new HashTableChaining(8);
        Assert.Equal(0.0, table.LoadFactor);

        table.Put("a", 1);
        table.Put("b", 2);
        Assert.Equal(0.25, table.LoadFactor);

        table.Remove("a");
        Assert.Equal(0.125, table.LoadFactor);
    }

    // ------------------------------------------------------------------
    // Chains
    // ------------------------------------------------------------------

    [Fact]
    public void CollidingKeysBuildChainsAndAllOfThemAreFindable()
    {
        // Six hundred keys in a table that starts at 2 slots. Collisions are certain
        // several times over -- both because the table spends its early life smaller
        // than the number of keys in it, and because 600 keys never distribute
        // perfectly across any array. LongestChain proves it actually happened rather
        // than leaving it as an assumption.
        var table = new HashTableChaining(2);
        for (int i = 0; i < 600; i++)
        {
            table.Put($"key{i}", i);
        }

        Assert.True(table.LongestChain > 1, "600 keys produced no collision at all, which cannot be right");

        for (int i = 0; i < 600; i++)
        {
            Assert.Equal(i, table.Get($"key{i}"));
        }
    }

    [Fact]
    public void ChainsStayShortWithADecentHash()
    {
        // The performance claim, made checkable. At a load factor below 0.75 the
        // average chain is about one node, and the longest should be a handful. A
        // chain of hundreds means the hash is piling keys up, and every operation on
        // this table is really O(n) -- which no correctness test can see.
        //
        // The bound is generous on purpose: the exact maximum depends on the hash, and
        // what this rules out is the hash that does no work at all.
        var table = new HashTableChaining();
        for (int i = 0; i < 5000; i++)
        {
            table.Put($"session-{i}", i);
        }

        Assert.True(
            table.LongestChain < 15,
            $"longest chain is {table.LongestChain} across {table.Capacity} buckets -- the hash is clustering");
    }

    [Fact]
    public void LongestChainIsZeroForAnEmptyTable()
    {
        Assert.Equal(0, new HashTableChaining().LongestChain);

        var cleared = new HashTableChaining();
        cleared.Put("a", 1);
        cleared.Clear();
        Assert.Equal(0, cleared.LongestChain);
    }

    [Fact]
    public void RemovingTheHeadOfAChainKeepsTheRestOfIt()
    {
        // Unlinking has two cases and the head one is the case people forget: there is
        // no previous node to repoint, so the bucket array itself has to be updated.
        // A Remove that only ever writes previous.Next silently does nothing when the
        // match is the head -- the entry stays findable and Count drops, so the table
        // now disagrees with itself.
        //
        // Built by putting many keys into a tiny table so that chains three deep exist,
        // then removing keys one at a time and checking every survivor after each.
        var table = new HashTableChaining(2);
        var model = new Dictionary<string, int>();

        for (int i = 0; i < 60; i++)
        {
            table.Put($"k{i}", i);
            model[$"k{i}"] = i;
        }

        Assert.True(table.LongestChain >= 2, "expected at least one real chain to remove from");

        foreach (string key in model.Keys.ToArray())
        {
            Assert.True(table.Remove(key));
            model.Remove(key);

            Assert.Equal(model.Count, table.Count);
            foreach ((string survivor, int value) in model)
            {
                Assert.Equal(value, table.Get(survivor));
            }
        }

        Assert.True(table.IsEmpty);
        Assert.Equal(0, table.LongestChain);
    }

    [Fact]
    public void RehashingDoesNotSpliceChainsTogether()
    {
        // A rehash that relinks the existing nodes has to capture node.Next before
        // overwriting it. Forget, and the node being moved drags the remainder of its
        // old chain into its new bucket -- so keys become reachable from buckets they
        // do not belong to, Count says one thing and the chains say another, and
        // LongestChain climbs without limit.
        var table = new HashTableChaining(2);
        var model = new Dictionary<string, int>();

        for (int i = 0; i < 400; i++)
        {
            table.Put($"k{i}", i);
            model[$"k{i}"] = i;

            // Count the nodes the long way round and check the table agrees.
            Assert.Equal(model.Count, table.Count);
            Assert.Equal(model.Count, table.Keys().Length);
            Assert.Equal(model.Count, table.Keys().Distinct().Count());
        }

        AssertMatches(table, model);
        Assert.True(
            table.LongestChain < 20,
            $"longest chain is {table.LongestChain} -- chains were spliced during a rehash");
    }
}
