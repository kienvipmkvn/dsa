// Binary trees -- the node every item in this chapter is built on  [structure]
//
// Chapter 2 gave a node one link and got a line. Give it two and you get a tree:
//
//                    50                      left holds smaller values,
//                  /    \                    right holds larger ones --
//                30      70                  but only because BinarySearchTree
//               /  \    /  \                 chooses to put them there. A
//             20    40 60    80              TreeNode on its own promises
//                                            nothing about order at all.
//
// That is the structural idea, and everything else follows from one consequence of it:
// **the path from the root to any node is short**. A line of n nodes takes n steps to
// walk; a tree takes as many steps as it is tall, and a tree doing its job is about
// log2(n) tall -- twenty steps for a million nodes. Every structure in this chapter is
// a different answer to "and how do you keep it that tall?".
//
// The five items
// --------------
//   binary-tree-traversals  Not a structure -- an algorithm. Four ways to visit every
//                           node. Do this first: nothing else in the chapter can be
//                           tested without it, and in C++ nothing else can be *freed*
//                           without it either.
//   binary-search-tree      The ordering rule that makes the short path useful.
//   avl-tree                A search tree that refuses to get tall. Everything
//                           inherited, one method overridden.
//   segment-tree            A different use of the same shape: not "where is this
//                           value?" but "what is the sum of this range?".
//   fenwick-tree            The same question, a quarter of the code, and an index
//                           trick that looks like magic until it does not.
//
// The first three use this node. The last two have no nodes at all -- they are trees
// flattened into a flat array and navigated by arithmetic, exactly as the binary heap
// in chapter 7 will be. Half of this chapter is pointers and half is index arithmetic,
// and noticing which half you are in is most of understanding it.
//
// ---------------------------------------------------------------------------
// The part that has no counterpart in C#: somebody has to free this
// ---------------------------------------------------------------------------
// A tree of n nodes is n separate `new`s, and nothing will clean them up. Freeing a
// tree is a **post-order traversal** -- children before parent -- and that is not a
// stylistic preference:
//
//     delete node;                    // wrong
//     destroy(node->left);            // node is already freed; node->left is a read
//     destroy(node->right);           // of freed memory, which usually still works
//
// Reading a field of a deleted object is undefined behaviour, and the reason it is
// dangerous rather than merely wrong is that the memory is usually still intact, so the
// program keeps working right up until an allocation reuses it. This is the single best
// reason in the repo to learn the traversals before the structures that need them, and
// it is why `destroy` lives in binary-tree-traversals.hpp rather than here.
//
// About the height field
// ----------------------
// A node stores its own height and the *tree* keeps it up to date on the way back up
// out of every insert and remove. That is a cache, so it is worth being clear about who
// owns it: the tree maintains height, the node only stores it.
//
// The plain BST does not need it. It is maintained there anyway, because it makes the
// AVL subclass a pure addition rather than a redefinition, and because it lets the tests
// ask a plain BST how tall it has become -- which is how the chapter's punchline gets
// measured. Insert 1..1000 in order and the BST is 1000 tall; the AVL, with identical
// inputs and identical inherited code, comes out 10 tall.
//
// A leaf's height is 1, not 0. Both conventions exist; this one makes the height of a
// null child 0 and so removes a special case from every calculation. Be consistent and
// it does not matter which you pick; be inconsistent and every rotation is off by one.
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   struct TreeNode        a struct, so every member is public. This is a plain data
//                          holder that the tree owns and reaches into directly; giving
//                          it accessors would be ceremony around fields the only
//                          legitimate caller already has to know about.
//
//   explicit TreeNode(int) an explicit one-argument constructor, so that a bare int
//                          never silently converts into a node. Same reason chapter 2's
//                          node had one.
//
//   const TreeNode *       most of the traversals take one. It means "a pointer to a
//                          node I will not modify", which is what a traversal is, and
//                          it lets the compiler check the claim. Note where it is
//                          absent: destroy and every method of the tree take a plain
//                          TreeNode *, because they do modify.
#pragma once

namespace dsa {

/// One node of a binary tree: a value and up to two children.
///
/// Deliberately a plain data holder with no methods. A node does not know which tree it
/// is in, does not enforce any ordering, and does not maintain its own height -- all of
/// that is the tree's job, and a node that tried to do it would have to know about its
/// parent, which it also does not.
struct TreeNode {
    explicit TreeNode(int v) : value(v) {}

    /// The value stored here.
    int value;

    /// The subtree of smaller values, in a search tree. nullptr if there is none.
    TreeNode *left = nullptr;

    /// The subtree of larger values, in a search tree. nullptr if there is none.
    TreeNode *right = nullptr;

    /// Levels in the subtree rooted here, counting this node. A leaf is 1.
    ///
    /// Maintained by the tree, not by the node -- see the discussion above. The only
    /// thing that keeps it honest is that every method which changes a node's children
    /// recomputes it immediately afterwards.
    int height = 1;
};

} // namespace dsa
