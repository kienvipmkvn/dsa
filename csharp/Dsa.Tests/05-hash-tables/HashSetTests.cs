using Dsa.HashTables;

namespace Dsa.Tests.HashTables;

/// <summary>
/// HashSet's own suite. There is no shared contract to close over -- HashSet does not
/// implement IHashTable, because a set has no values and so cannot offer Put or Get --
/// and there is only one implementation, so an abstract base with a single subclass
/// would be doing no work.
///
/// <para>
/// It is also a deliberately short file, and that is the point of the item. HashSet
/// owns a HashTableChaining that has already been tested to death by
/// HashTableChainingTests, so nothing here re-tests hashing, collisions, growth or
/// rehashing. What is left is exactly the part composition did not give away for free:
/// that Add reports newness, and that the three set operations combine two sets
/// correctly without disturbing either.
/// </para>
///
/// <para>
/// Compare this file's length with the one it delegates to. That ratio is the argument
/// for composition, stated in tests rather than in prose.
/// </para>
/// </summary>
public class HashSetTests
{
    private static HashSet SetOf(params string[] values)
    {
        var set = new HashSet();
        foreach (string value in values)
        {
            set.Add(value);
        }

        return set;
    }

    private static void AssertHolds(HashSet set, params string[] expected)
    {
        Assert.Equal(expected.Length, set.Count);
        Assert.Equal(expected.Length == 0, set.IsEmpty);
        Assert.Equal(expected.Order(), set.ToArray().Order());

        foreach (string value in expected)
        {
            Assert.True(set.Contains(value), $"'{value}' should be in the set");
        }
    }

    // ------------------------------------------------------------------
    // Empty set
    // ------------------------------------------------------------------

    [Fact]
    public void FreshSetIsEmpty()
    {
        var set = new HashSet();
        AssertHolds(set);
        Assert.Empty(set.ToArray());
        Assert.False(set.Contains("anything"));
        Assert.False(set.Remove("anything"));
    }

    // ------------------------------------------------------------------
    // Add -- the only method that is not a delegation
    // ------------------------------------------------------------------

    [Fact]
    public void AddReportsWhetherTheValueWasNew()
    {
        // The whole reason Add returns bool. `if (set.Add(x))` is how "have I seen
        // this before?" is written, and a set that always returns true -- or that
        // returns whatever Put returned, which is nothing -- makes the idiom useless
        // while still storing the right values.
        var set = new HashSet();

        Assert.True(set.Add("cat"));
        Assert.True(set.Add("dog"));
        Assert.False(set.Add("cat"));
        Assert.False(set.Add("cat"));

        AssertHolds(set, "cat", "dog");
    }

    [Fact]
    public void AddingADuplicateDoesNotChangeTheCount()
    {
        // A set is not a bag. Adding "cat" a hundred times leaves one "cat", and any
        // implementation that let the count drift would show it here first.
        var set = new HashSet();
        for (int i = 0; i < 100; i++)
        {
            set.Add("cat");
        }

        AssertHolds(set, "cat");
        Assert.Single(set.ToArray());
    }

    [Fact]
    public void ValuesAreComparedByContent()
    {
        var set = SetOf("deploy-service");
        string built = string.Concat("deploy", "-", "service");

        Assert.False(ReferenceEquals("deploy-service", built));
        Assert.True(set.Contains(built));
        Assert.False(set.Add(built));
        Assert.Equal(1, set.Count);
    }

    [Fact]
    public void TheEmptyStringIsAPerfectlyGoodValue()
    {
        var set = SetOf("", "a");
        AssertHolds(set, "", "a");
        Assert.True(set.Remove(""));
        AssertHolds(set, "a");
    }

    [Fact]
    public void NullValuesAreRejected()
    {
        var set = new HashSet();
        Assert.Throws<ArgumentNullException>(() => set.Add(null!));
        Assert.Throws<ArgumentNullException>(() => set.Contains(null!));
        Assert.Throws<ArgumentNullException>(() => set.Remove(null!));
    }

    // ------------------------------------------------------------------
    // Remove and Clear -- delegations, checked once
    // ------------------------------------------------------------------

    [Fact]
    public void RemoveTakesTheValueOutAndReportsIt()
    {
        var set = SetOf("a", "b", "c");

        Assert.True(set.Remove("b"));
        AssertHolds(set, "a", "c");

        Assert.False(set.Remove("b"));
        Assert.Equal(2, set.Count);
    }

    [Fact]
    public void ValuesCanBeAddedBackAfterRemoval()
    {
        var set = SetOf("a", "b");
        set.Remove("a");
        set.Remove("b");
        AssertHolds(set);

        Assert.True(set.Add("a"));
        AssertHolds(set, "a");
    }

    [Fact]
    public void ClearEmptiesAndTheSetIsReusable()
    {
        var set = SetOf("a", "b", "c");

        set.Clear();
        AssertHolds(set);
        Assert.False(set.Contains("a"));

        Assert.True(set.Add("d"));
        Assert.True(set.Add("a"));
        AssertHolds(set, "a", "d");
    }

    // ------------------------------------------------------------------
    // Set operations
    // ------------------------------------------------------------------

    [Fact]
    public void UnionHoldsEverythingFromBoth()
    {
        var a = SetOf("1", "2", "3");
        var b = SetOf("3", "4", "5");

        AssertHolds(a.Union(b), "1", "2", "3", "4", "5");

        // Neither operand was touched. A Union that adds into `this` and returns it is
        // the easy mistake, and it is why every one of these cases re-checks both.
        AssertHolds(a, "1", "2", "3");
        AssertHolds(b, "3", "4", "5");
    }

    [Fact]
    public void IntersectHoldsOnlyWhatIsInBoth()
    {
        var a = SetOf("1", "2", "3");
        var b = SetOf("3", "4", "5");

        AssertHolds(a.Intersect(b), "3");
        AssertHolds(a, "1", "2", "3");
        AssertHolds(b, "3", "4", "5");
    }

    [Fact]
    public void ExceptHoldsWhatIsInThisSetAndNotTheOther()
    {
        var a = SetOf("1", "2", "3");
        var b = SetOf("3", "4", "5");

        AssertHolds(a.Except(b), "1", "2");
        AssertHolds(a, "1", "2", "3");
        AssertHolds(b, "3", "4", "5");
    }

    [Fact]
    public void UnionAndIntersectAreSymmetricAndExceptIsNot()
    {
        // The asymmetry is the thing to notice, and it is why Except's loop has to be
        // over `this` while the other two are free to walk whichever set is smaller.
        var a = SetOf("1", "2", "3");
        var b = SetOf("3", "4", "5");

        Assert.Equal(a.Union(b).ToArray().Order(), b.Union(a).ToArray().Order());
        Assert.Equal(a.Intersect(b).ToArray().Order(), b.Intersect(a).ToArray().Order());

        AssertHolds(a.Except(b), "1", "2");
        AssertHolds(b.Except(a), "4", "5");
    }

    [Fact]
    public void SetOperationsOnDisjointSets()
    {
        var a = SetOf("1", "2");
        var b = SetOf("3", "4");

        AssertHolds(a.Union(b), "1", "2", "3", "4");
        AssertHolds(a.Intersect(b));
        AssertHolds(a.Except(b), "1", "2");
    }

    [Fact]
    public void SetOperationsOnIdenticalSets()
    {
        var a = SetOf("1", "2", "3");
        var b = SetOf("1", "2", "3");

        AssertHolds(a.Union(b), "1", "2", "3");
        AssertHolds(a.Intersect(b), "1", "2", "3");
        AssertHolds(a.Except(b));
    }

    [Fact]
    public void SetOperationsWithAnEmptySet()
    {
        // The identities, which are where an implementation that assumes both sets are
        // non-empty falls over: union with empty changes nothing, intersect with empty
        // is empty, except empty changes nothing, and empty except anything is empty.
        var a = SetOf("1", "2");
        var empty = new HashSet();

        AssertHolds(a.Union(empty), "1", "2");
        AssertHolds(empty.Union(a), "1", "2");
        AssertHolds(a.Intersect(empty));
        AssertHolds(empty.Intersect(a));
        AssertHolds(a.Except(empty), "1", "2");
        AssertHolds(empty.Except(a));
    }

    [Fact]
    public void SetOperationsWithADifferentlySizedOther()
    {
        // Intersect is allowed to walk whichever set is smaller, so both orderings
        // need to give the same answer -- including when the size difference is large
        // enough that the two code paths definitely differ.
        var small = SetOf("5", "500");
        var large = new HashSet();
        for (int i = 0; i < 1000; i++)
        {
            large.Add(i.ToString());
        }

        AssertHolds(small.Intersect(large), "5", "500");
        AssertHolds(large.Intersect(small), "5", "500");
        Assert.Equal(1000, small.Union(large).Count);
        Assert.Equal(998, large.Except(small).Count);
        AssertHolds(small.Except(large));
    }

    [Fact]
    public void SetOperationsRejectNull()
    {
        var set = SetOf("a");
        Assert.Throws<ArgumentNullException>(() => set.Union(null!));
        Assert.Throws<ArgumentNullException>(() => set.Intersect(null!));
        Assert.Throws<ArgumentNullException>(() => set.Except(null!));
    }

    [Fact]
    public void ASetCanBeCombinedWithItself()
    {
        // Degenerate but legal, and it catches anything that mutates an operand
        // mid-loop: a.Union(a) that adds into `a` while walking `a` either loops
        // forever or reads a rearranged array.
        var a = SetOf("1", "2", "3");

        AssertHolds(a.Union(a), "1", "2", "3");
        AssertHolds(a.Intersect(a), "1", "2", "3");
        AssertHolds(a.Except(a));
        AssertHolds(a, "1", "2", "3");
    }

    // ------------------------------------------------------------------
    // Volume
    // ------------------------------------------------------------------

    [Fact]
    public void DeduplicatingAStreamOfValues()
    {
        // What a set is actually used for. Ten thousand adds drawn from a thousand
        // distinct values leaves a thousand, and Add tells you which nine thousand
        // were repeats.
        var set = new HashSet();
        int accepted = 0;

        for (int i = 0; i < 10_000; i++)
        {
            if (set.Add($"value-{i % 1000}"))
            {
                accepted++;
            }
        }

        Assert.Equal(1000, accepted);
        Assert.Equal(1000, set.Count);
        Assert.Equal(1000, set.ToArray().Length);
        Assert.Equal(1000, set.ToArray().Distinct().Count());
    }

    [Fact]
    public void MixedTrafficMatchesAReferenceSet()
    {
        // 2000 pseudo-random operations against System.Collections.Generic.HashSet
        // in lockstep, with a small value space so that adds and removes of the same
        // value keep colliding. The seed is fixed, so a failure is reproducible.
        var random = new Random(20260828);
        var set = new HashSet();
        var model = new System.Collections.Generic.HashSet<string>();

        for (int step = 0; step < 2000; step++)
        {
            string value = $"v{random.Next(40)}";

            switch (random.Next(6))
            {
                case 0:
                case 1:
                case 2:
                    Assert.Equal(model.Add(value), set.Add(value));
                    break;

                case 3:
                case 4:
                    Assert.Equal(model.Remove(value), set.Remove(value));
                    break;

                case 5 when model.Count > 25:
                    set.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, set.Count);
            Assert.Equal(model.Contains(value), set.Contains(value));
        }

        AssertHolds(set, [.. model]);
    }
}
