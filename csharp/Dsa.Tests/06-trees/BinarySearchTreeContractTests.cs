using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// Every behaviour both search trees must share, written once. BinarySearchTreeTests
/// and AvlTreeTests each close the type parameter, and xunit discovers the inherited
/// [Fact]s separately for each -- so one edit here retests both.
///
/// <para>
/// The hook that makes this pull its weight is AssertMatches, which AvlTreeTests
/// overrides to also assert IsBalanced at every node. That single added line turns the
/// whole of this file into an AVL suite for free: every insert, every remove, the
/// sorted-input case and the 2000-step random run all silently verify the balance
/// invariant, at the operation that broke it rather than three tests later.
/// </para>
///
/// <para>
/// AssertMatches also re-derives everything the tree caches -- the stored Count against
/// a recount, the stored Height against a recomputed one -- and re-checks the ordering
/// rule at every node. All three are caches maintained by hand on the way back up out
/// of a recursion, which is the classic place for one branch to be forgotten, and none
/// of them are visible from Contains or ToArray.
/// </para>
///
/// <para>
/// This suite depends on BinaryTreeTraversals, so write that first. Nothing here can go
/// green until it does.
/// </para>
/// </summary>
public abstract class BinarySearchTreeContractTests<TTree> where TTree : BinarySearchTree, new()
{
    protected static TTree TreeOf(params int[] values)
    {
        var tree = new TTree();
        foreach (int value in values)
        {
            tree.Insert(value);
        }

        return tree;
    }

    /// <summary>
    /// Asserts the tree holds exactly <paramref name="expected"/> -- given in any order,
    /// compared sorted -- and that everything it caches still agrees with the tree it
    /// actually has. Overridden by AvlTreeTests to add the balance invariant.
    /// </summary>
    protected virtual void AssertMatches(TTree tree, params int[] expected)
    {
        int[] sorted = [.. expected.Order()];

        Assert.Equal(sorted.Length, tree.Count);
        Assert.Equal(sorted.Length == 0, tree.IsEmpty);

        // In-order traversal of a search tree is sorted order. That is the definition
        // restated, and it is the single most useful assertion in the file.
        Assert.Equal(sorted, tree.ToArray());

        foreach (int value in sorted)
        {
            Assert.True(tree.Contains(value), $"{value} should be in the tree");
        }

        if (sorted.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => tree.Min());
            Assert.Throws<InvalidOperationException>(() => tree.Max());
            Assert.Null(tree.Root);
        }
        else
        {
            Assert.Equal(sorted[0], tree.Min());
            Assert.Equal(sorted[^1], tree.Max());
        }

        AssertStructureIsSound(tree);
    }

    /// <summary>
    /// The checks that look past the contents at the tree itself: the ordering rule at
    /// every node, and the two cached numbers.
    /// </summary>
    protected static void AssertStructureIsSound(TTree tree)
    {
        AssertOrderedSubtree(tree.Root, long.MinValue, long.MaxValue);

        // Count is a field the recursion increments by hand. A recount is the only thing
        // that catches a Remove that decremented twice, which the two-children case
        // makes very easy to do.
        Assert.Equal(tree.Count, BinaryTreeTraversals.CountNodes(tree.Root));

        // Height is a cache maintained on every node on the way back up. Recomputing it
        // from scratch is what catches an UpdateHeight left out of one branch -- which
        // costs the plain BST nothing at all and silently destroys the AVL guarantee.
        AssertStoredHeights(tree.Root);
        Assert.Equal(BinaryTreeTraversals.Height(tree.Root), tree.Height);
    }

    /// <summary>
    /// Checks the search-tree rule at every node, not just locally: every value in a
    /// node's left subtree is below it and every value in its right subtree is above it.
    ///
    /// <para>
    /// The bounds are what make this a real check. Comparing each node only with its two
    /// children accepts trees that are locally fine and globally wrong -- a 60 hanging
    /// off the left spine below a 50, say -- and those are exactly the trees a mishandled
    /// rotation or a wrong Remove produces.
    /// </para>
    /// </summary>
    private static void AssertOrderedSubtree(TreeNode? node, long low, long high)
    {
        if (node is null)
        {
            return;
        }

        Assert.True(
            node.Value > low && node.Value < high,
            $"{node.Value} is out of place: it must be between {low} and {high}");

        AssertOrderedSubtree(node.Left, low, node.Value);
        AssertOrderedSubtree(node.Right, node.Value, high);
    }

    private static void AssertStoredHeights(TreeNode? node)
    {
        if (node is null)
        {
            return;
        }

        Assert.Equal(BinaryTreeTraversals.Height(node), node.Height);
        AssertStoredHeights(node.Left);
        AssertStoredHeights(node.Right);
    }

    // ------------------------------------------------------------------
    // Empty tree
    // ------------------------------------------------------------------

    [Fact]
    public void FreshTreeIsEmpty()
    {
        var tree = new TTree();
        AssertMatches(tree);
        Assert.Empty(tree.ToArray());
        Assert.False(tree.Contains(1));
        Assert.Equal(0, tree.Height);
    }

    [Fact]
    public void MinAndMaxOfAnEmptyTreeThrow()
    {
        var tree = new TTree();
        Assert.Throws<InvalidOperationException>(() => tree.Min());
        Assert.Throws<InvalidOperationException>(() => tree.Max());
    }

    [Fact]
    public void RemovingFromAnEmptyTreeIsFalseNotAnError()
    {
        var tree = new TTree();
        Assert.False(tree.Remove(1));
        AssertMatches(tree);
    }

    // ------------------------------------------------------------------
    // Insert
    // ------------------------------------------------------------------

    [Fact]
    public void InsertingBuildsTheTreeOneValueAtATime()
    {
        var tree = new TTree();

        Assert.True(tree.Insert(50));
        AssertMatches(tree, 50);

        Assert.True(tree.Insert(30));
        AssertMatches(tree, 30, 50);

        Assert.True(tree.Insert(70));
        AssertMatches(tree, 30, 50, 70);

        Assert.True(tree.Insert(20));
        Assert.True(tree.Insert(40));
        Assert.True(tree.Insert(60));
        Assert.True(tree.Insert(80));
        AssertMatches(tree, 20, 30, 40, 50, 60, 70, 80);
    }

    [Fact]
    public void InsertingADuplicateChangesNothing()
    {
        // A search tree here holds a set, not a bag. Insert reports false, the count
        // does not move, and -- less obviously -- no node is created anywhere, which the
        // recount inside AssertMatches is what confirms.
        var tree = TreeOf(50, 30, 70);

        Assert.False(tree.Insert(50));
        Assert.False(tree.Insert(30));
        Assert.False(tree.Insert(70));

        AssertMatches(tree, 30, 50, 70);
        Assert.Equal(3, tree.Count);
    }

    [Fact]
    public void InsertingInSortedOrderStillWorks()
    {
        // It produces a terrible tree in the plain BST and a fine one in the AVL, and
        // both must produce the *same contents*. The height difference is measured in
        // the two per-implementation files; here the point is only that neither loses
        // anything.
        var tree = new TTree();
        for (int i = 1; i <= 50; i++)
        {
            Assert.True(tree.Insert(i));
        }

        AssertMatches(tree, [.. Enumerable.Range(1, 50)]);
        Assert.Equal(1, tree.Min());
        Assert.Equal(50, tree.Max());
    }

    [Fact]
    public void InsertingInReverseSortedOrderStillWorks()
    {
        var tree = new TTree();
        for (int i = 50; i >= 1; i--)
        {
            Assert.True(tree.Insert(i));
        }

        AssertMatches(tree, [.. Enumerable.Range(1, 50)]);
    }

    [Fact]
    public void NegativeAndExtremeValues()
    {
        // Nothing may be using 0 or int.MinValue as a sentinel for "no value". The
        // ordering check in AssertStructureIsSound uses long bounds precisely so that
        // int.MinValue is a legal value here rather than an artefact of the test.
        var tree = TreeOf(0, -5, int.MinValue, int.MaxValue, 5);

        AssertMatches(tree, int.MinValue, -5, 0, 5, int.MaxValue);
        Assert.Equal(int.MinValue, tree.Min());
        Assert.Equal(int.MaxValue, tree.Max());
    }

    // ------------------------------------------------------------------
    // Contains
    // ------------------------------------------------------------------

    [Fact]
    public void ContainsFindsWhatIsThereAndNotWhatIsNot()
    {
        var tree = TreeOf(50, 30, 70, 20, 40, 60, 80);

        foreach (int value in new[] { 20, 30, 40, 50, 60, 70, 80 })
        {
            Assert.True(tree.Contains(value));
        }

        foreach (int value in new[] { 10, 25, 45, 55, 75, 90 })
        {
            Assert.False(tree.Contains(value));
        }
    }

    [Fact]
    public void ContainsDoesNotModifyTheTree()
    {
        // A descent that creates the node it was looking for is a real mistake, and it
        // is easy to make when Contains and Insert share a walk.
        var tree = TreeOf(50, 30, 70);

        tree.Contains(10);
        tree.Contains(50);
        tree.Contains(99);

        AssertMatches(tree, 30, 50, 70);
    }

    // ------------------------------------------------------------------
    // Remove -- the three cases
    // ------------------------------------------------------------------

    [Fact]
    public void RemovingALeaf()
    {
        var tree = TreeOf(50, 30, 70, 20, 40);

        Assert.True(tree.Remove(20));
        AssertMatches(tree, 30, 40, 50, 70);

        Assert.True(tree.Remove(40));
        AssertMatches(tree, 30, 50, 70);
    }

    [Fact]
    public void RemovingANodeWithOneChild()
    {
        // 30 has only a left child. The child has to be promoted into the gap, and it is
        // already on the correct side of 50, which is why the one-child case is a single
        // return rather than a rearrangement.
        var tree = TreeOf(50, 30, 70, 20);

        Assert.True(tree.Remove(30));
        AssertMatches(tree, 20, 50, 70);
        Assert.True(tree.Contains(20));
    }

    [Fact]
    public void RemovingANodeWithTwoChildren()
    {
        // The hard case. 30 has both children, so neither can simply take its place --
        // the in-order successor's value has to be copied in and the successor removed
        // from the right subtree instead.
        var tree = TreeOf(50, 30, 70, 20, 40, 60, 80);

        Assert.True(tree.Remove(30));
        AssertMatches(tree, 20, 40, 50, 60, 70, 80);
        Assert.False(tree.Contains(30));

        // And 40, the successor that got promoted, must appear exactly once. A remove
        // that copies the value but forgets to delete the successor leaves two, which
        // ToArray shows and Contains does not.
        Assert.Equal(1, tree.ToArray().Count(value => value == 40));
    }

    [Fact]
    public void RemovingTheRoot()
    {
        // Every case above removes something below the root, so the root's own
        // reassignment -- which happens in Insert/Remove rather than inside the
        // recursion -- is never exercised by them. All three cases, from the root.
        var single = TreeOf(50);
        Assert.True(single.Remove(50));
        AssertMatches(single);
        Assert.Null(single.Root);

        var oneChild = TreeOf(50, 30);
        Assert.True(oneChild.Remove(50));
        AssertMatches(oneChild, 30);

        var twoChildren = TreeOf(50, 30, 70, 20, 40, 60, 80);
        Assert.True(twoChildren.Remove(50));
        AssertMatches(twoChildren, 20, 30, 40, 60, 70, 80);
    }

    [Fact]
    public void RemovingSomethingAbsentIsFalseAndChangesNothing()
    {
        var tree = TreeOf(50, 30, 70);

        Assert.False(tree.Remove(10));
        Assert.False(tree.Remove(60));
        Assert.False(tree.Remove(99));

        AssertMatches(tree, 30, 50, 70);
        Assert.Equal(3, tree.Count);
    }

    [Fact]
    public void RemovingTheSameValueTwice()
    {
        // The second call must be false and must not decrement the count again. A Remove
        // that adjusts the count outside the "found it" branch fails here rather than
        // in some later test with a mysterious off-by-one.
        var tree = TreeOf(50, 30, 70);

        Assert.True(tree.Remove(30));
        Assert.False(tree.Remove(30));
        AssertMatches(tree, 50, 70);
    }

    [Fact]
    public void RemovingEverythingOneAtATime()
    {
        // Every node removed in a different structural situation, with the whole tree
        // re-verified after each. This is where a Remove that returns the wrong subtree
        // shows up -- the tree stays a valid search tree but silently loses a branch, so
        // only the contents comparison catches it.
        int[] values = [50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45];
        var tree = TreeOf(values);
        var remaining = new List<int>(values);

        foreach (int value in values)
        {
            Assert.True(tree.Remove(value));
            remaining.Remove(value);
            AssertMatches(tree, [.. remaining]);
        }

        AssertMatches(tree);
        Assert.Null(tree.Root);
    }

    [Fact]
    public void RemovingEverythingInReverseOrder()
    {
        int[] values = [50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45];
        var tree = TreeOf(values);
        var remaining = new List<int>(values);

        for (int i = values.Length - 1; i >= 0; i--)
        {
            Assert.True(tree.Remove(values[i]));
            remaining.Remove(values[i]);
            AssertMatches(tree, [.. remaining]);
        }
    }

    [Fact]
    public void InsertingAfterRemovingEverythingRebuildsTheTree()
    {
        var tree = TreeOf(50, 30, 70);
        tree.Remove(50);
        tree.Remove(30);
        tree.Remove(70);
        AssertMatches(tree);

        Assert.True(tree.Insert(10));
        AssertMatches(tree, 10);

        Assert.True(tree.Insert(20));
        Assert.True(tree.Insert(5));
        AssertMatches(tree, 5, 10, 20);
    }

    // ------------------------------------------------------------------
    // Min, Max, Clear
    // ------------------------------------------------------------------

    [Fact]
    public void MinAndMaxTrackTheContents()
    {
        var tree = new TTree();
        var model = new List<int>();

        foreach (int value in new[] { 50, 30, 70, 20, 90, 10, 60 })
        {
            tree.Insert(value);
            model.Add(value);
            Assert.Equal(model.Min(), tree.Min());
            Assert.Equal(model.Max(), tree.Max());
        }

        tree.Remove(10);
        model.Remove(10);
        Assert.Equal(model.Min(), tree.Min());

        tree.Remove(90);
        model.Remove(90);
        Assert.Equal(model.Max(), tree.Max());
    }

    [Fact]
    public void ClearEmptiesAndTheTreeIsReusable()
    {
        var tree = TreeOf(50, 30, 70, 20, 40);

        tree.Clear();
        AssertMatches(tree);
        Assert.Null(tree.Root);
        Assert.False(tree.Contains(30));
        Assert.False(tree.Remove(30));

        tree.Insert(1);
        tree.Insert(2);
        AssertMatches(tree, 1, 2);
    }

    [Fact]
    public void ClearOnAnEmptyTreeIsHarmless()
    {
        var tree = new TTree();
        tree.Clear();
        AssertMatches(tree);
    }

    // ------------------------------------------------------------------
    // Volume and mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void AThousandShuffledValues()
    {
        var random = new Random(20260828);
        int[] values = [.. Enumerable.Range(0, 1000).OrderBy(_ => random.Next())];

        var tree = new TTree();
        foreach (int value in values)
        {
            Assert.True(tree.Insert(value));
        }

        Assert.Equal(1000, tree.Count);
        Assert.Equal([.. Enumerable.Range(0, 1000)], tree.ToArray());
        Assert.Equal(0, tree.Min());
        Assert.Equal(999, tree.Max());
        AssertStructureIsSound(tree);
    }

    [Fact]
    public void MixedTrafficMatchesAReferenceSet()
    {
        // The most useful test in the file: 2000 pseudo-random operations against a
        // SortedSet<int> in lockstep, with the ordering rule, the recount and the
        // recomputed heights all re-checked periodically -- and, through the AvlTreeTests
        // override, the balance invariant too.
        //
        // The value range is deliberately narrow (0..99) so that inserts of values
        // already present, and removes of values absent, are constant rather than rare.
        // That is the traffic that exposes a Count maintained on the wrong branch.
        var random = new Random(20260828);
        var tree = new TTree();
        var model = new SortedSet<int>();

        for (int step = 0; step < 2000; step++)
        {
            int value = random.Next(100);

            switch (random.Next(5))
            {
                case 0:
                case 1:
                case 2:
                    Assert.Equal(model.Add(value), tree.Insert(value));
                    break;

                case 3:
                case 4:
                    Assert.Equal(model.Remove(value), tree.Remove(value));
                    break;
            }

            Assert.Equal(model.Count, tree.Count);
            Assert.Equal(model.Contains(value), tree.Contains(value));

            // The full structural audit every twenty steps rather than every step: it is
            // O(n^2) through IsBalanced, and a hundred audits over a tree that changes
            // between each is more than enough to localise a failure.
            if (step % 20 == 0)
            {
                AssertMatches(tree, [.. model]);
            }
        }

        AssertMatches(tree, [.. model]);
    }
}
