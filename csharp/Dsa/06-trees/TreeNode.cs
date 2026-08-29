// Binary trees -- the node every item in this chapter is built on  [structure]
//
// Chapter 2 gave a node one link and got a line. Give it two and you get a tree:
//
//                    50                      Left holds smaller values,
//                  /    \                    Right holds larger ones --
//                30      70                  but only because BinarySearchTree
//               /  \    /  \                 chooses to put them there. A
//             20    40 60    80              TreeNode on its own promises
//                                            nothing about order at all.
//
// That is the entire structural idea, and everything else in the chapter follows from
// one consequence of it: **the path from the root to any node is short**. A line of n
// nodes takes n steps to walk. A tree of n nodes takes as many steps as the tree is
// tall, and a tree that is doing its job is about log2(n) tall -- twenty steps for a
// million nodes. Every structure in this chapter is a different answer to "and how do
// you keep it that tall?".
//
// The five items, and what each one is for
// ----------------------------------------
//   BinaryTreeTraversals  Not a structure -- an algorithm. Four ways to visit every
//                         node, and the four are genuinely different answers rather
//                         than four spellings of one. Do this first: nothing else in
//                         the chapter can be tested without it.
//   BinarySearchTree      The ordering rule that makes the short path *useful*: given
//                         a value, one comparison per level tells you which way to go.
//   AvlTree               A BinarySearchTree that refuses to get tall. Everything
//                         inherited, one method overridden -- and that is the point.
//   SegmentTree           A different use of the same shape: not "where is this
//                         value?" but "what is the sum of this range?".
//   FenwickTree           The same question answered with a quarter of the code and
//                         an index trick that looks like magic until it does not.
//
// Why the first two share this file's node and the last two do not
// ----------------------------------------------------------------
// TreeNode is a real node with real pointers, and BinaryTreeTraversals, BinarySearchTree
// and AvlTree all use it. SegmentTree and FenwickTree do not have nodes at all: they
// are trees flattened into an array, indexed arithmetically -- exactly what the binary
// heap in chapter 7 does. Half of this chapter is about pointers and half is about
// index arithmetic, and noticing which half you are in is most of understanding it.
//
// About the Height field
// ----------------------
// A node stores its own height, and the tree keeps it up to date on the way back up
// out of every insert and remove. That is a cache, and caches can go stale, so it is
// worth being clear about who owns it: **the tree maintains Height, the node only
// stores it**. Nothing outside BinarySearchTree and its subclasses may assign it.
//
// The plain BST does not need it. It is maintained there anyway, for two reasons: it
// makes the AVL subclass a pure addition rather than a redefinition, and it lets the
// tests ask a plain BST how tall it has become -- which is how the chapter's punchline
// gets measured. Insert 1..1000 in order and the BST is 1000 tall, because a sorted
// insertion sequence into an unbalanced tree produces a linked list with extra steps.
// The AVL, with the identical inputs and the identical inherited code, comes out 10
// tall. That is the whole argument for the AVL item, and it is one assertion.
//
// A leaf's height is 1, not 0. Both conventions exist; this one is chosen because it
// makes the height of a null child 0 and so removes a special case from every
// calculation. Be consistent and it does not matter which you pick; be inconsistent
// and every rotation is off by one.
//
// Porting this to C++
// -------------------
//   * Nodes are raw pointers there and somebody has to delete them. The destructor
//     walks the tree in **post-order** -- children before parent -- and that is not a
//     stylistic choice: deleting a node before its children leaves you holding
//     pointers into freed memory. It is the clearest reason in the repo to learn the
//     traversals before the structures that need them.
//   * TreeNode? becomes TreeNode *, and `is null` becomes `== nullptr`. The C#
//     nullable annotations are advisory; a null dereference there is an exception with
//     a stack trace, and in C++ it is whatever happens next.

namespace Dsa.Trees;

/// <summary>
/// One node of a binary tree: a value and up to two children.
///
/// <para>
/// Deliberately a plain data holder with no methods. A node does not know which tree
/// it is in, does not enforce any ordering, and does not maintain its own height --
/// all of that is the tree's job, and a node that tried to do it would have to know
/// about its parent, which it also does not.
/// </para>
/// </summary>
public sealed class TreeNode(int value)
{
    /// <summary>The value stored here.</summary>
    public int Value = value;

    /// <summary>The subtree of smaller values, in a search tree. Null if there is none.</summary>
    public TreeNode? Left;

    /// <summary>The subtree of larger values, in a search tree. Null if there is none.</summary>
    public TreeNode? Right;

    /// <summary>
    /// Number of levels in the subtree rooted here, counting this node. A leaf is 1.
    ///
    /// <para>
    /// Maintained by the tree, not by the node. See the discussion at the top of the
    /// file: this is a cache, and the only thing that keeps it honest is that every
    /// method which changes a node's children recomputes it immediately afterwards.
    /// </para>
    /// </summary>
    public int Height = 1;

    /// <summary>
    /// Convenience for the tests and the traversals: a node with no children at all.
    /// </summary>
    public bool IsLeaf => Left is null && Right is null;
}
