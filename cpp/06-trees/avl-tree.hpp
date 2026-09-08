// AVL Tree (self-balancing)  [structure]
//
// A BinarySearchTree that refuses to get tall.
//
// The problem it solves is at the top of binary-search-tree.hpp: a plain search tree
// built from sorted input is a linked list, and sorted input is the normal case. An AVL
// tree fixes that by checking, after every change, whether any node's two subtrees have
// got more than one level apart -- and rotating if so.
//
//     **|height(left) - height(right)| <= 1**, at every node
//
// That number is the **balance factor**. Enforcing it keeps the height at about
// 1.44 * log2(n) -- roughly 30 for a million nodes, against a worst case of a million.
// Every operation the base class offers becomes O(log n) and stays there whatever order
// the data arrives in. In C++ it also keeps the recursion depth logarithmic, which
// matters more here than in C#: a deep enough tree overflows the call stack, and a C++
// stack overflow kills the process with nothing to catch.
//
// How much of this file is new
// ----------------------------
// Almost none of it, and that is the item. insert, remove, contains, min, max, clear,
// to_vector, the descent, the counting and the height bookkeeping are all inherited
// unchanged. BinarySearchTree already calls
//
//     update_height(node);
//     return balance(node);
//
// on the way back up out of every insert and remove -- on exactly the set of nodes whose
// subtree just changed shape -- and defines balance as "return the node". This class
// overrides that one method.
//
// If you find yourself wanting to override insert or remove here, stop: something belongs
// in the base class instead.
//
// Rotation
// --------
// A rotation is a local rearrangement of three nodes and up to three subtrees that makes
// one side shorter and the other taller, while preserving the ordering exactly. Right
// rotation, with x too heavy on the left:
//
//        y                             x
//       / \        rotate right       / \
//      x   C       ----------->      A   y
//     / \          <-----------         / \
//    A   B         rotate left         B   C
//
// Check the ordering survives, because it is the only thing that matters and it is not
// obvious at a glance. Before: A < x < B < y < C. After: A < x < B < y < C. Identical.
// B moves from being x's right child to being y's left child, and that is legal
// precisely because B sits between x and y in both pictures.
//
// So rotate_right is three assignments:
//
//     x = y->left;  y->left = x->right;  x->right = y;
//
// then update y's height and then x's -- **in that order**, because x is now above y and
// a parent's height depends on its children's. Getting those two lines the wrong way
// round is the single most common AVL bug, and it is silent: the tree stays a correct
// search tree with wrong heights, so it keeps working while slowly stopping being
// balanced.
//
// Nothing is allocated and nothing is freed. A rotation only moves pointers, which makes
// it the one part of the C++ tree code with no memory management in it at all.
//
// The four cases
// --------------
//   Left-Left     left is too tall, and its own left is the taller side
//                 -> rotate_right(node)
//   Right-Right   right is too tall, and its own right is the taller side
//                 -> rotate_left(node)
//   Left-Right    left is too tall, but its *right* is the taller side
//                 -> node->left = rotate_left(node->left), then rotate_right(node)
//   Right-Left    right is too tall, but its *left* is the taller side
//                 -> node->right = rotate_right(node->right), then rotate_left(node)
//
// The two double cases are not a separate idea. A single rotation only helps when the
// heavy grandchild is on the *outside*. When it is on the inside, a single rotation moves
// the problem across rather than fixing it, so the first rotation converts the inside
// case into the outside case and the second does the real work. Draw a left-right case
// and rotate it right once; you get a right-left case of the same height.
//
// Insert versus remove
// --------------------
// An insert can unbalance at most one node, and one rotation there fixes the whole tree.
// A remove can unbalance every node on the path back to the root, so it may rotate at
// several levels.
//
// That costs nothing in code, because the base class calls balance at every level on the
// way up either way -- so the same override handles both without knowing which it is in.
// It does mean one case exists during removal that cannot happen during insertion: a
// child whose balance factor is exactly 0. Which single rotation you pick there does not
// matter for correctness, so the `>= 0` versus `> 0` choice is genuinely free, and it is
// worth knowing it is free rather than wondering.
//
// Time:  insert / remove / contains / min / max   O(log n), guaranteed
//        rotations per insert                     at most 1
//        rotations per remove                     at most O(log n)
// Space: O(n) nodes, one extra int each for the cached height. That int is the whole
//        storage cost of the guarantee.
//
// Why the height is cached rather than computed
// ---------------------------------------------
// balance runs at every node on every insert and remove and needs three heights.
// Computing a height means walking the whole subtree, so a computed version would make
// every insert O(n) and defeat the purpose. Caching makes balance O(1) -- at the price of
// a field that must be right, maintained by hand, in the base class, on every path. That
// is the trade, and it is why the suite recomputes every height from scratch after every
// operation and compares.
//
// Alternatives worth knowing: red-black trees store one bit per node instead of an int
// and rebalance less aggressively, which makes them faster to modify and taller to
// search. That is what std::map and std::set actually are. AVL is the stricter, shorter,
// more-rotating end of the same idea, and it is the one to learn first because the
// invariant is a sentence rather than five rules.
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   TreeNode *balance(...) override   `override` is optional and you should always write
//                                     it. Without it, a signature that does not quite
//                                     match the base class -- a missing const, a
//                                     different pointer type -- silently defines a brand
//                                     new method, the base class keeps calling its own,
//                                     and the AVL tree behaves exactly like an unbalanced
//                                     one with no warning anywhere. With `override`, the
//                                     same typo is a compile error.
//
//   static ... rotate_right(...)      static private member functions: they take
//                                     everything they need as arguments and touch no
//                                     member of the class, so they do not need a `this`.
//                                     Same reasoning as C#'s `private static`.
#pragma once

#include <cstdlib>
#include <stdexcept>

#include "binary-search-tree.hpp"
#include "tree-node.hpp"

namespace dsa {

/// A self-balancing binary search tree. Everything is inherited from BinarySearchTree
/// except the one hook below.
class AvlTree : public BinarySearchTree {
protected:
    /// Restores the AVL invariant at `node`, whose children are already balanced and
    /// whose height has already been updated, and returns the node that should sit in its
    /// place.
    TreeNode *balance(TreeNode *node) override {
        // The whole class.
        //
        //   const int factor = balance_factor(node);
        //
        //   if (factor > 1):                            left-heavy
        //       if (balance_factor(node->left) < 0)     ... inside grandchild is taller
        //           node->left = rotate_left(node->left);
        //       return rotate_right(node);
        //
        //   if (factor < -1):                           right-heavy
        //       if (balance_factor(node->right) > 0)
        //           node->right = rotate_right(node->right);
        //       return rotate_left(node);
        //
        //   return node;                                already balanced
        //
        // Two things to be careful about.
        //
        // The thresholds are 1 and -1, not 0. A factor of exactly 1 or -1 is *allowed* --
        // the invariant is "differ by at most one" -- so rotating there is not a stricter
        // tree, it is an infinite oscillation: the rotation produces a factor of -1 or 1
        // on the other side and the next operation rotates it back.
        //
        // node->left and node->right cannot be null in the branches that dereference
        // them, and it is worth knowing why rather than adding a guard. A factor above 1
        // means the left subtree is at least two levels taller than the right, so it is
        // at least two levels tall, so it exists. C++ will not warn you either way, which
        // is exactly why the reasoning has to be yours.
        const int bf = balance_factor(node);
        if(bf > 1){
            if(balance_factor(node->left) < 0){
                node->left = rotate_left(node->left);
            }
            return rotate_right(node);
        }
        else if (bf < -1){
            if(balance_factor(node->right) > 0){
                node->right = rotate_right(node->right);
            }
            return rotate_left(node);
        }
        return node;
    }

private:
    /// How lopsided `node` is: positive when the left side is taller, negative when the
    /// right is, zero when they match. Legal values for a balanced node are -1, 0 and 1.
    static int balance_factor(const TreeNode *node) {
        // height_of(node->left) - height_of(node->right), using the
        // inherited height_of so that a null child counts as 0.
        //
        // The sign convention is a free choice and the only requirement is that the whole
        // file agrees with it. Left-minus-right is used here because it makes "positive
        // means left-heavy" and the four cases above read in the order they are written.
        // Flip it and every comparison in balance flips too.
        return height_of(node->left) - height_of(node->right);
    }

    /// Rotates `y` right and returns the node that takes its place. Requires y->left to
    /// be non-null.
    static TreeNode *rotate_right(TreeNode *y) {
        // Five lines, and the last two are ordered.
        //
        //   TreeNode *x = y->left;      (non-null by the caller's precondition)
        //   y->left = x->right;         B changes parent: x's right becomes y's left
        //   x->right = y;               x rises, y descends
        //   update_height(y);           y FIRST -- it is now the lower of the two
        //   update_height(x);           then x, whose height depends on the y you fixed
        //   return x;
        //
        // Update y before x. update_height reads its children's cached heights, so
        // computing x's height while y's is still stale gives x a wrong answer -- and
        // nothing ever recomputes it, because the walk back up only touches ancestors.
        // The tree stays a correct search tree with wrong heights, which means it keeps
        // returning right answers while quietly losing its balance guarantee. That is the
        // classic AVL bug, and it is why the suite checks is_balanced and recomputed
        // heights after every operation rather than only at the end.
        //
        // Nothing is allocated and nothing is freed. If a `new` or a `delete` appears in
        // this function, something has gone wrong.
        TreeNode *x = y->left;
        y->left = x->right;
        x->right = y;
        update_height(y);
        update_height(x);
        return x;
    }

    /// Rotates `x` left and returns the node that takes its place. Requires x->right to
    /// be non-null.
    static TreeNode *rotate_left(TreeNode *x) {
        // rotate_right with left and right swapped throughout. Write it
        // out rather than being clever: the mirror image is easy to read and hard to get
        // subtly wrong, and every attempt to share the two behind a direction flag has
        // been less readable than both.
        //
        // Same ordering rule on the two update_height calls: the descending node first.
        TreeNode *y = x;
        y = x->right;
        x->right = y->left;
        y->left = x;
        update_height(x);
        update_height(y);
        return y;
    }
};

} // namespace dsa
