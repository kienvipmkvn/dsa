using Dsa.Trees;

namespace Dsa.Tests.Trees;

/// <summary>
/// The traversals are tested against trees built by hand rather than by a
/// BinarySearchTree, on purpose: this item comes first, nothing else in the chapter can
/// be checked until it works, and a suite that built its input with the structure it is
/// about to verify would be circular.
///
/// <para>
/// Hand-built trees also let the cases include shapes a search tree would never produce
/// -- unordered values, a tree leaning entirely one way, a single spine with one branch
/// -- which is what separates a traversal that walks the structure from one that has
/// accidentally learned to sort.
/// </para>
/// </summary>
public class BinaryTreeTraversalsTests
{
    /// <summary>
    /// The example from the file header, and the tree most cases below use.
    ///
    /// <code>
    ///              50
    ///            /    \
    ///          30      70
    ///         /  \    /  \
    ///       20    40 60    80
    /// </code>
    /// </summary>
    private static TreeNode Balanced7()
    {
        var root = new TreeNode(50)
        {
            Left = new TreeNode(30) { Left = new TreeNode(20), Right = new TreeNode(40) },
            Right = new TreeNode(70) { Left = new TreeNode(60), Right = new TreeNode(80) },
        };

        return root;
    }

    /// <summary>
    /// A tree that leans entirely right -- 1 -> 2 -> 3 -> ... -- which is what a plain
    /// BST built from sorted input becomes, and the shape that breaks recursion at depth.
    /// </summary>
    private static TreeNode RightSpine(int count)
    {
        var root = new TreeNode(1);
        TreeNode tail = root;
        for (int i = 2; i <= count; i++)
        {
            tail.Right = new TreeNode(i);
            tail = tail.Right;
        }

        return root;
    }

    // ------------------------------------------------------------------
    // The empty tree
    // ------------------------------------------------------------------

    [Fact]
    public void EveryTraversalOfNothingIsEmpty()
    {
        // The base case of all four, and the one people forget until a null root
        // arrives. An empty array, not null, and no exception.
        Assert.Empty(BinaryTreeTraversals.PreOrder(null));
        Assert.Empty(BinaryTreeTraversals.InOrder(null));
        Assert.Empty(BinaryTreeTraversals.PostOrder(null));
        Assert.Empty(BinaryTreeTraversals.LevelOrder(null));
        Assert.Empty(BinaryTreeTraversals.InOrderIterative(null));

        Assert.Equal(0, BinaryTreeTraversals.Height(null));
        Assert.Equal(0, BinaryTreeTraversals.CountNodes(null));
        Assert.True(BinaryTreeTraversals.IsBalanced(null));
    }

    [Fact]
    public void EveryTraversalOfOneNodeIsThatNode()
    {
        var root = new TreeNode(42);

        Assert.Equal([42], BinaryTreeTraversals.PreOrder(root));
        Assert.Equal([42], BinaryTreeTraversals.InOrder(root));
        Assert.Equal([42], BinaryTreeTraversals.PostOrder(root));
        Assert.Equal([42], BinaryTreeTraversals.LevelOrder(root));
        Assert.Equal([42], BinaryTreeTraversals.InOrderIterative(root));

        Assert.Equal(1, BinaryTreeTraversals.Height(root));
        Assert.Equal(1, BinaryTreeTraversals.CountNodes(root));
        Assert.True(BinaryTreeTraversals.IsBalanced(root));
    }

    // ------------------------------------------------------------------
    // The four orders
    // ------------------------------------------------------------------

    [Fact]
    public void TheFourOrdersOfTheSameTree()
    {
        // All four in one case, side by side, because the point is that they differ.
        // Any two of them agreeing on this tree means one of them is the other.
        TreeNode root = Balanced7();

        Assert.Equal([50, 30, 20, 40, 70, 60, 80], BinaryTreeTraversals.PreOrder(root));
        Assert.Equal([20, 30, 40, 50, 60, 70, 80], BinaryTreeTraversals.InOrder(root));
        Assert.Equal([20, 40, 30, 60, 80, 70, 50], BinaryTreeTraversals.PostOrder(root));
        Assert.Equal([50, 30, 70, 20, 40, 60, 80], BinaryTreeTraversals.LevelOrder(root));
    }

    [Fact]
    public void InOrderIsNotSortingItIsWalking()
    {
        // The most important case in the file. This tree is *not* a search tree -- the
        // values are deliberately scrambled -- so in-order comes out unsorted, and it
        // must.
        //
        // An implementation that sorts, or that visits children in value order rather
        // than in structural order, passes every other case in this file and fails here.
        // The "in-order gives sorted output" property belongs to the search tree, not to
        // the traversal, and confusing the two is the standard misunderstanding.
        //
        //          9
        //        /   \
        //       4     1
        //      / \
        //     7   3
        var root = new TreeNode(9)
        {
            Left = new TreeNode(4) { Left = new TreeNode(7), Right = new TreeNode(3) },
            Right = new TreeNode(1),
        };

        Assert.Equal([7, 4, 3, 9, 1], BinaryTreeTraversals.InOrder(root));
        Assert.Equal([9, 4, 7, 3, 1], BinaryTreeTraversals.PreOrder(root));
        Assert.Equal([7, 3, 4, 1, 9], BinaryTreeTraversals.PostOrder(root));
        Assert.Equal([9, 4, 1, 7, 3], BinaryTreeTraversals.LevelOrder(root));
    }

    [Fact]
    public void ATreeLeaningOneWay()
    {
        // A right spine: 1 -> 2 -> 3 -> 4. Every node has a right child and no left one,
        // so three of the four traversals collapse onto each other and post-order does
        // not. That asymmetry is a good check that each traversal is visiting the node
        // at its own moment rather than borrowing a neighbour's.
        TreeNode root = RightSpine(4);

        Assert.Equal([1, 2, 3, 4], BinaryTreeTraversals.PreOrder(root));
        Assert.Equal([1, 2, 3, 4], BinaryTreeTraversals.InOrder(root));
        Assert.Equal([4, 3, 2, 1], BinaryTreeTraversals.PostOrder(root));
        Assert.Equal([1, 2, 3, 4], BinaryTreeTraversals.LevelOrder(root));

        Assert.Equal(4, BinaryTreeTraversals.Height(root));
        Assert.False(BinaryTreeTraversals.IsBalanced(root));
    }

    [Fact]
    public void ATreeLeaningTheOtherWay()
    {
        // The mirror: 4 -> 3 -> 2 -> 1 down the left. Now pre-order is the odd one out.
        // Together with the case above this catches a traversal that has left and right
        // swapped, which every other case in the file would pass.
        var root = new TreeNode(4)
        {
            Left = new TreeNode(3) { Left = new TreeNode(2) { Left = new TreeNode(1) } },
        };

        Assert.Equal([4, 3, 2, 1], BinaryTreeTraversals.PreOrder(root));
        Assert.Equal([1, 2, 3, 4], BinaryTreeTraversals.InOrder(root));
        Assert.Equal([1, 2, 3, 4], BinaryTreeTraversals.PostOrder(root));
        Assert.Equal([4, 3, 2, 1], BinaryTreeTraversals.LevelOrder(root));
    }

    [Fact]
    public void LevelOrderGoesRowByRowAcrossAnUnevenTree()
    {
        // Level order on a tree whose rows are ragged. A recursive attempt at
        // level-order -- or one that enqueues right before left -- produces a plausible
        // wrong answer here rather than an obviously wrong one.
        //
        //           1
        //         /   \
        //        2     3
        //         \   /
        //          4 5
        //           \
        //            6
        var root = new TreeNode(1)
        {
            Left = new TreeNode(2) { Right = new TreeNode(4) { Right = new TreeNode(6) } },
            Right = new TreeNode(3) { Left = new TreeNode(5) },
        };

        Assert.Equal([1, 2, 3, 4, 5, 6], BinaryTreeTraversals.LevelOrder(root));
        Assert.Equal([1, 2, 4, 6, 3, 5], BinaryTreeTraversals.PreOrder(root));
        Assert.Equal([2, 4, 6, 1, 5, 3], BinaryTreeTraversals.InOrder(root));
    }

    [Fact]
    public void DuplicateValuesAreVisitedIndependently()
    {
        // A traversal reports positions, not a set. Four nodes holding 7 produce four 7s.
        var root = new TreeNode(7)
        {
            Left = new TreeNode(7) { Left = new TreeNode(7) },
            Right = new TreeNode(7),
        };

        Assert.Equal(4, BinaryTreeTraversals.PreOrder(root).Length);
        Assert.Equal([7, 7, 7, 7], BinaryTreeTraversals.LevelOrder(root));
        Assert.Equal(4, BinaryTreeTraversals.CountNodes(root));
    }

    // ------------------------------------------------------------------
    // Recursive versus iterative
    // ------------------------------------------------------------------

    [Fact]
    public void InOrderIterativeMatchesTheRecursiveVersion()
    {
        // Two implementations of one order, checked against each other on three hundred
        // pseudo-random trees rather than on any single example. Far better than a
        // hand-written case: it covers shapes nobody would think to draw, and the seed
        // is fixed so a failure is reproducible.
        var random = new Random(20260828);

        for (int trial = 0; trial < 300; trial++)
        {
            TreeNode? root = RandomTree(random, random.Next(1, 40));
            Assert.Equal(BinaryTreeTraversals.InOrder(root), BinaryTreeTraversals.InOrderIterative(root));
        }
    }

    [Fact]
    public void TheIterativeVersionSurvivesADeepTree()
    {
        // Ten thousand nodes in a straight line -- exactly what a plain BST built from
        // sorted input becomes. The recursive version is ten thousand call frames deep
        // here, which .NET's default one-megabyte stack does survive; make it a million
        // and it does not, and there is no way to catch a StackOverflowException.
        //
        // The iterative version keeps its stack on the heap, so its only limit is
        // memory. That is the practical reason to know the transformation, and it is why
        // this case exists rather than being folded into the one above.
        TreeNode root = RightSpine(10_000);

        int[] walked = BinaryTreeTraversals.InOrderIterative(root);
        Assert.Equal(10_000, walked.Length);
        Assert.Equal(1, walked[0]);
        Assert.Equal(10_000, walked[^1]);
    }

    // ------------------------------------------------------------------
    // Height, CountNodes, IsBalanced
    // ------------------------------------------------------------------

    [Fact]
    public void HeightCountsLevelsAndALeafIsOne()
    {
        // The convention the whole chapter depends on. A leaf is 1 and a null child is
        // 0, which is what removes the special case from every AVL calculation -- so
        // getting it wrong here puts every rotation off by one later.
        Assert.Equal(0, BinaryTreeTraversals.Height(null));
        Assert.Equal(1, BinaryTreeTraversals.Height(new TreeNode(1)));
        Assert.Equal(3, BinaryTreeTraversals.Height(Balanced7()));
        Assert.Equal(4, BinaryTreeTraversals.Height(RightSpine(4)));
        Assert.Equal(100, BinaryTreeTraversals.Height(RightSpine(100)));
    }

    [Fact]
    public void HeightIsTheLongerSideNotTheShorter()
    {
        // A tree with one deep branch and one shallow one. Taking Min instead of Max --
        // or taking the left side unconditionally -- passes on any symmetric tree and
        // fails here.
        var root = new TreeNode(1)
        {
            Left = new TreeNode(2),
            Right = new TreeNode(3) { Right = new TreeNode(4) { Right = new TreeNode(5) } },
        };

        Assert.Equal(4, BinaryTreeTraversals.Height(root));
    }

    [Fact]
    public void CountNodesCountsEveryNode()
    {
        Assert.Equal(0, BinaryTreeTraversals.CountNodes(null));
        Assert.Equal(1, BinaryTreeTraversals.CountNodes(new TreeNode(1)));
        Assert.Equal(7, BinaryTreeTraversals.CountNodes(Balanced7()));
        Assert.Equal(500, BinaryTreeTraversals.CountNodes(RightSpine(500)));
    }

    [Fact]
    public void IsBalancedChecksEveryNodeNotJustTheRoot()
    {
        // The case that matters, and the reason AvlTreeTests can trust this method.
        //
        // The root's two subtrees are both 3 tall, so a check that only looks at the
        // root says "balanced". Two levels down, node 2 has a left subtree 2 tall and no
        // right subtree at all, so the tree is not balanced and an AVL would never have
        // produced it.
        //
        //            1
        //          /   \
        //         2     3
        //        /       \
        //       4         5
        //      /           \
        //     6             7
        var root = new TreeNode(1)
        {
            Left = new TreeNode(2) { Left = new TreeNode(4) { Left = new TreeNode(6) } },
            Right = new TreeNode(3) { Right = new TreeNode(5) { Right = new TreeNode(7) } },
        };

        Assert.Equal(3, BinaryTreeTraversals.Height(root.Left));
        Assert.Equal(3, BinaryTreeTraversals.Height(root.Right));
        Assert.False(BinaryTreeTraversals.IsBalanced(root));
    }

    [Fact]
    public void IsBalancedAcceptsAOneLevelDifference()
    {
        // The invariant is "differ by at most 1", not "differ by 0". A stricter check
        // rejects trees an AVL legitimately produces -- and since AvlTreeTests asserts
        // this after every operation, a too-strict version would make the AVL suite
        // impossible to pass with a correct implementation.
        var root = new TreeNode(1)
        {
            Left = new TreeNode(2) { Left = new TreeNode(3) },
            Right = new TreeNode(4),
        };

        Assert.Equal(2, BinaryTreeTraversals.Height(root.Left));
        Assert.Equal(1, BinaryTreeTraversals.Height(root.Right));
        Assert.True(BinaryTreeTraversals.IsBalanced(root));
        Assert.True(BinaryTreeTraversals.IsBalanced(Balanced7()));
    }

    // ------------------------------------------------------------------
    // Volume
    // ------------------------------------------------------------------

    [Fact]
    public void AllFourTraversalsAgreeOnTheContents()
    {
        // Different orders, same multiset -- every traversal visits every node exactly
        // once. A traversal that skips a subtree or visits one twice fails here even
        // when its order happens to look right.
        var random = new Random(20260828);

        for (int trial = 0; trial < 200; trial++)
        {
            TreeNode? root = RandomTree(random, random.Next(1, 60));

            int[] pre = [.. BinaryTreeTraversals.PreOrder(root).Order()];
            int[] inOrder = [.. BinaryTreeTraversals.InOrder(root).Order()];
            int[] post = [.. BinaryTreeTraversals.PostOrder(root).Order()];
            int[] level = [.. BinaryTreeTraversals.LevelOrder(root).Order()];

            Assert.Equal(pre, inOrder);
            Assert.Equal(pre, post);
            Assert.Equal(pre, level);
            Assert.Equal(BinaryTreeTraversals.CountNodes(root), pre.Length);
        }
    }

    /// <summary>
    /// A pseudo-random tree of <paramref name="size"/> nodes with arbitrary shape and
    /// arbitrary values -- deliberately not a search tree.
    /// </summary>
    private static TreeNode? RandomTree(Random random, int size)
    {
        if (size == 0)
        {
            return null;
        }

        int left = random.Next(size);
        return new TreeNode(random.Next(100))
        {
            Left = RandomTree(random, left),
            Right = RandomTree(random, size - 1 - left),
        };
    }
}
