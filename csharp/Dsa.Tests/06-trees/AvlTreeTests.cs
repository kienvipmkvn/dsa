using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// Runs the whole shared contract against AvlTree -- and strengthens it.
///
/// <para>
/// The override below adds one line, and that line is why this file is short. Every
/// [Fact] inherited from BinarySearchTreeContractTests now also asserts that the tree is
/// balanced at every node: every insert, every remove, the sorted-input case, the
/// remove-everything-one-at-a-time case, the 2000-step random run. A rotation that fires
/// at the wrong moment, or a height left stale by one branch of Remove, fails at the
/// operation that caused it rather than surfacing as a mysteriously tall tree later.
/// </para>
///
/// <para>
/// The cases that remain are the ones about balancing specifically: that it happens at
/// all, that each of the four rotation cases produces the right shape, and the
/// measurement that is the whole reason for the item.
/// </para>
/// </summary>
public class AvlTreeTests : BinarySearchTreeContractTests<AvlTree>
{
    protected override void AssertMatches(AvlTree tree, params int[] expected)
    {
        base.AssertMatches(tree, expected);

        // The AVL invariant, at every node rather than only at the root. See
        // BinaryTreeTraversalsTests.IsBalancedChecksEveryNodeNotJustTheRoot for why the
        // distinction is load-bearing.
        Assert.True(
            BinaryTreeTraversals.IsBalanced(tree.Root),
            $"tree is not balanced: height {tree.Height} holding {tree.Count} values");

        // A height bound follows from the invariant and is worth stating separately,
        // because it catches a Balance that keeps the tree *locally* legal while letting
        // it grow. An AVL tree of n nodes is at most 1.44 * log2(n + 2) tall; the bound
        // below is that with room to spare.
        if (tree.Count > 0)
        {
            int bound = (int)(2 * Math.Log2(tree.Count + 1)) + 2;
            Assert.True(
                tree.Height <= bound,
                $"height {tree.Height} for {tree.Count} values exceeds the AVL bound of {bound}");
        }
    }

    // ------------------------------------------------------------------
    // The measurement the item exists for
    // ------------------------------------------------------------------

    [Fact]
    public void SortedInputStaysShort()
    {
        // The same input as BinarySearchTreeTests.SortedInputProducesALinkedList, which
        // comes out 1000 tall. Read the two side by side: identical loop, identical
        // values, one line of difference in the implementation, and the height goes from
        // 1000 to about 10.
        //
        // log2(1000) is just under 10, and an AVL tree is at most about 1.44 times that,
        // so 15 is a real bound rather than a generous one.
        var tree = new AvlTree();
        for (int i = 1; i <= 1000; i++)
        {
            tree.Insert(i);
        }

        Assert.Equal(1000, tree.Count);
        Assert.True(tree.Height <= 15, $"sorted input gave a height of {tree.Height}");
        Assert.True(BinaryTreeTraversals.IsBalanced(tree.Root));
        Assert.Equal([.. Enumerable.Range(1, 1000)], tree.ToArray());
    }

    [Fact]
    public void ReverseSortedInputStaysShort()
    {
        var tree = new AvlTree();
        for (int i = 1000; i >= 1; i--)
        {
            tree.Insert(i);
        }

        Assert.True(tree.Height <= 15, $"reverse sorted input gave a height of {tree.Height}");
        Assert.Equal([.. Enumerable.Range(1, 1000)], tree.ToArray());
    }

    [Fact]
    public void TenThousandSortedValuesStayShort()
    {
        // The bound is logarithmic, so ten times the data costs three or four levels.
        // This is also the case that would take a plain BST ten thousand stack frames to
        // traverse, which is uncomfortably close to overflowing.
        var tree = new AvlTree();
        for (int i = 0; i < 10_000; i++)
        {
            tree.Insert(i);
        }

        Assert.Equal(10_000, tree.Count);
        Assert.True(tree.Height <= 20, $"ten thousand sorted values gave a height of {tree.Height}");
        Assert.True(BinaryTreeTraversals.IsBalanced(tree.Root));
    }

    // ------------------------------------------------------------------
    // The four rotation cases, each with its shape pinned down
    // ------------------------------------------------------------------

    [Fact]
    public void LeftLeftRotatesRight()
    {
        // Insert 30, 20, 10. Without balancing this is a left spine; one right rotation
        // at the root makes 20 the root.
        //
        //     30            20
        //     /            /  \
        //    20     ->   10    30
        //    /
        //  10
        var tree = new AvlTree();
        tree.Insert(30);
        tree.Insert(20);
        tree.Insert(10);

        Assert.Equal(20, tree.Root!.Value);
        Assert.Equal(10, tree.Root.Left!.Value);
        Assert.Equal(30, tree.Root.Right!.Value);
        Assert.Equal(2, tree.Height);
        AssertMatches(tree, 10, 20, 30);
    }

    [Fact]
    public void RightRightRotatesLeft()
    {
        //  10                20
        //    \              /  \
        //     20     ->   10    30
        //       \
        //        30
        var tree = new AvlTree();
        tree.Insert(10);
        tree.Insert(20);
        tree.Insert(30);

        Assert.Equal(20, tree.Root!.Value);
        Assert.Equal(10, tree.Root.Left!.Value);
        Assert.Equal(30, tree.Root.Right!.Value);
        Assert.Equal(2, tree.Height);
    }

    [Fact]
    public void LeftRightNeedsTwoRotations()
    {
        // The inside case. 20 goes into 30's left subtree, but on that subtree's *right*
        // -- so a single right rotation at 30 would just move the problem across. The
        // first rotation (left, at 10) turns this into a left-left case; the second does
        // the real work.
        //
        //     30           30            20
        //     /            /            /  \
        //   10      ->   20      ->   10    30
        //     \          /
        //     20       10
        var tree = new AvlTree();
        tree.Insert(30);
        tree.Insert(10);
        tree.Insert(20);

        Assert.Equal(20, tree.Root!.Value);
        Assert.Equal(10, tree.Root.Left!.Value);
        Assert.Equal(30, tree.Root.Right!.Value);
        Assert.Equal(2, tree.Height);
    }

    [Fact]
    public void RightLeftNeedsTwoRotations()
    {
        //  10           10               20
        //    \            \             /  \
        //     30    ->     20     ->  10    30
        //     /              \
        //   20                30
        var tree = new AvlTree();
        tree.Insert(10);
        tree.Insert(30);
        tree.Insert(20);

        Assert.Equal(20, tree.Root!.Value);
        Assert.Equal(10, tree.Root.Left!.Value);
        Assert.Equal(30, tree.Root.Right!.Value);
        Assert.Equal(2, tree.Height);
    }

    [Fact]
    public void ABalancedTreeIsNotRotated()
    {
        // The thresholds are 1 and -1, not 0. A tree already within the invariant must be
        // left completely alone -- a Balance that rotates at a factor of 1 produces a
        // factor of -1 on the other side and oscillates forever, growing no taller and
        // achieving nothing.
        //
        //         20
        //        /  \
        //      10    30      inserting 5 makes the root's factor 1, which is legal
        //      /
        //     5
        var tree = new AvlTree();
        tree.Insert(20);
        tree.Insert(10);
        tree.Insert(30);
        tree.Insert(5);

        Assert.Equal(20, tree.Root!.Value);
        Assert.Equal(10, tree.Root.Left!.Value);
        Assert.Equal(5, tree.Root.Left.Left!.Value);
        Assert.Equal(30, tree.Root.Right!.Value);
        Assert.Equal(3, tree.Height);
    }

    [Fact]
    public void RotationAtADeeperLevelDoesNotDisturbTheRoot()
    {
        // Every case above rotates at the root, which hides a real bug: a Balance whose
        // return value the recursion ignores works perfectly as long as the rotation
        // happens at the top, because Insert reassigns the root anyway.
        //
        // Here the rotation is two levels down, so the fix only survives if the parent
        // reassigns its child from what Balance returned. That is the "recursion returns
        // the subtree" idea from BinarySearchTree.cs, and this is the case that proves it
        // is actually being used.
        var tree = new AvlTree();
        foreach (int value in new[] { 50, 25, 75, 10, 30, 60, 90, 5 })
        {
            tree.Insert(value);
        }

        int rootBefore = tree.Root!.Value;

        // 1, 2 down the left of 5 forces a rotation inside the left subtree.
        tree.Insert(2);
        tree.Insert(1);

        Assert.Equal(rootBefore, tree.Root.Value);
        AssertMatches(tree, 1, 2, 5, 10, 25, 30, 50, 60, 75, 90);
    }

    // ------------------------------------------------------------------
    // Balancing during removal
    // ------------------------------------------------------------------

    [Fact]
    public void RemovingRebalances()
    {
        // An insert can unbalance one node; a remove can unbalance every node on the path
        // back to the root, so it may rotate at several levels. Both are handled by the
        // same override, because the base class calls Balance at every level on the way
        // up in either case.
        //
        // This tree is balanced; removing the single node on the right forces a rotation
        // at the root.
        //
        //        20                    10
        //       /  \                   / \
        //     10    30       ->       5   20
        //     /
        //    5
        var tree = new AvlTree();
        foreach (int value in new[] { 20, 10, 30, 5 })
        {
            tree.Insert(value);
        }

        tree.Remove(30);

        Assert.Equal(2, tree.Height);
        Assert.True(BinaryTreeTraversals.IsBalanced(tree.Root));
        AssertMatches(tree, 5, 10, 20);
    }

    [Fact]
    public void RemovingHalfOfALargeTreeStaysBalanced()
    {
        // Where removal balancing really gets exercised: build a tall tree from sorted
        // input, then take out every other value, checking the invariant after each. If
        // Balance is only reached from Insert -- because Remove returns early somewhere,
        // or skips the height update on one branch -- this drifts out of balance
        // gradually and the failure names the removal that did it.
        var tree = new AvlTree();
        for (int i = 0; i < 1000; i++)
        {
            tree.Insert(i);
        }

        for (int i = 0; i < 1000; i += 2)
        {
            Assert.True(tree.Remove(i));
            Assert.True(
                BinaryTreeTraversals.IsBalanced(tree.Root),
                $"unbalanced after removing {i}");
        }

        Assert.Equal(500, tree.Count);
        Assert.True(tree.Height <= 14, $"height {tree.Height} after removing half");
        AssertMatches(tree, [.. Enumerable.Range(0, 1000).Where(v => v % 2 == 1)]);
    }

    [Fact]
    public void InsertingAndRemovingTenThousandTimesStaysBalanced()
    {
        // The endurance case: a tree held at a steady size while ten thousand values pass
        // through it, which is where a rotation that is *almost* right accumulates. The
        // invariant is checked periodically rather than every step, because IsBalanced is
        // O(n^2) as written and this would otherwise dominate the suite.
        var random = new Random(20260828);
        var tree = new AvlTree();
        var model = new SortedSet<int>();

        for (int step = 0; step < 10_000; step++)
        {
            int value = random.Next(500);

            if (random.Next(2) == 0)
            {
                Assert.Equal(model.Add(value), tree.Insert(value));
            }
            else
            {
                Assert.Equal(model.Remove(value), tree.Remove(value));
            }

            if (step % 500 == 0)
            {
                Assert.True(BinaryTreeTraversals.IsBalanced(tree.Root), $"unbalanced at step {step}");
            }
        }

        Assert.Equal(model.Count, tree.Count);
        Assert.Equal([.. model], tree.ToArray());
        AssertMatches(tree, [.. model]);
    }
}
