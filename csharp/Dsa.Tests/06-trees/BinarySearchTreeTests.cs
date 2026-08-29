using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// Runs the whole shared contract against the plain BinarySearchTree, plus the cases
/// that are about the thing this class deliberately does <b>not</b> do.
///
/// <para>
/// Note that AssertMatches is not overridden. There is no balance invariant to add,
/// because this tree has none -- and the cases below assert the *absence* of one, which
/// is unusual and is the point. A test that says "this structure degenerates on sorted
/// input" is documenting the reason the next item exists.
/// </para>
/// </summary>
public class BinarySearchTreeTests : BinarySearchTreeContractTests<BinarySearchTree>
{
    [Fact]
    public void SortedInputProducesALinkedList()
    {
        // The chapter's whole argument, measured. A thousand values inserted in order,
        // and every one of them is larger than everything before it, so every one goes
        // right -- and the tree is a thousand levels tall.
        //
        // Nothing is broken. Every assertion in the shared suite passes: the contents are
        // right, the ordering rule holds at every node, Min and Max are correct. It is a
        // perfectly valid binary search tree in which every lookup is O(n).
        //
        // AvlTreeTests has the same case with the same input and asserts a height of at
        // most 15. That pair of numbers -- 1000 against 15 -- is the reason the AVL item
        // is in the catalogue.
        var tree = new BinarySearchTree();
        for (int i = 1; i <= 1000; i++)
        {
            tree.Insert(i);
        }

        Assert.Equal(1000, tree.Count);
        Assert.Equal(1000, tree.Height);
        Assert.False(BinaryTreeTraversals.IsBalanced(tree.Root));

        // A right spine and nothing else: no node anywhere has a left child.
        for (TreeNode? node = tree.Root; node is not null; node = node.Right)
        {
            Assert.Null(node.Left);
        }
    }

    [Fact]
    public void ReverseSortedInputProducesTheMirrorImage()
    {
        var tree = new BinarySearchTree();
        for (int i = 1000; i >= 1; i--)
        {
            tree.Insert(i);
        }

        Assert.Equal(1000, tree.Height);

        for (TreeNode? node = tree.Root; node is not null; node = node.Left)
        {
            Assert.Null(node.Right);
        }
    }

    [Fact]
    public void ShuffledInputProducesAReasonableTree()
    {
        // The other half of the picture, and the reason a plain BST is not simply a bad
        // structure. Random insertion order gives an expected height of about
        // 3 * log2(n) -- around 30 for a thousand nodes -- so a BST fed genuinely
        // unordered data is fine.
        //
        // The bound below is loose because the height is a random variable. What it rules
        // out is the degenerate case, and the case above is what proves the degenerate
        // case is reachable.
        var random = new Random(20260828);
        var tree = new BinarySearchTree();

        foreach (int value in Enumerable.Range(0, 1000).OrderBy(_ => random.Next()))
        {
            tree.Insert(value);
        }

        Assert.Equal(1000, tree.Count);
        Assert.True(tree.Height < 40, $"a shuffled thousand gave a height of {tree.Height}");
        Assert.True(tree.Height > 10, "a plain BST cannot be perfectly balanced by luck");
    }

    [Fact]
    public void TheShapeIsExactlyWhatTheInsertionOrderSaysItIs()
    {
        // Pins down the structure rather than just the contents, so that "Insert
        // descends and hangs the new node off the bottom" is actually asserted rather
        // than assumed -- and so that the difference from AvlTree, which rearranges, is
        // visible in a small case you can read.
        //
        //         50
        //        /  \
        //      30    70
        //        \
        //         40
        var tree = new BinarySearchTree();
        tree.Insert(50);
        tree.Insert(30);
        tree.Insert(70);
        tree.Insert(40);

        Assert.Equal(50, tree.Root!.Value);
        Assert.Equal(30, tree.Root.Left!.Value);
        Assert.Equal(70, tree.Root.Right!.Value);
        Assert.Equal(40, tree.Root.Left.Right!.Value);
        Assert.Null(tree.Root.Left.Left);

        Assert.Equal([50, 30, 40, 70], BinaryTreeTraversals.PreOrder(tree.Root));
    }

    [Fact]
    public void RemovingDoesNotRebalance()
    {
        // The negative of the AVL case. Remove the root of a small tree and the
        // successor is promoted into its place -- the shape changes because it has to,
        // not because anything is trying to balance it.
        var tree = new BinarySearchTree();
        foreach (int value in new[] { 50, 30, 70, 60, 80, 55 })
        {
            tree.Insert(value);
        }

        tree.Remove(50);

        // 55 is the in-order successor of 50 and takes its value.
        Assert.Equal(55, tree.Root!.Value);
        Assert.Equal([55, 30, 70, 60, 80], BinaryTreeTraversals.PreOrder(tree.Root));
        AssertMatches(tree, 30, 55, 60, 70, 80);
    }
}
