// Binary Tree Traversals (pre/in/post/level)  [algorithm]
//
// An array has one obvious order and a linked list has one obvious order. A tree has
// none: from a node there are two ways down, and nothing says which to take first. So
// "visit every node" is not one algorithm, it is four -- and they are genuinely
// different, not four spellings of the same walk.
//
// Three of them differ only in *when the node itself is visited* relative to its two
// subtrees. That is the whole distinction:
//
//                    50               pre_order    50 30 20 40 70 60 80
//                  /    \             in_order     20 30 40 50 60 70 80
//                30      70           post_order   20 40 30 60 80 70 50
//               /  \    /  \          level_order  50 30 70 20 40 60 80
//             20    40 60    80
//
//   pre_order    node, then left, then right.   "me first"
//   in_order     left, then node, then right.   "everything smaller, then me"
//   post_order   left, then right, then node.   "children first"
//
// And what each one is for
// ------------------------
//   pre_order    Copying or serialising a tree. The root arrives before anything that
//                depends on it, so a reader can rebuild the structure as it goes.
//   in_order     **On a binary search tree, this is sorted order.** Not a coincidence
//                -- it is the definition of a search tree restated -- and most of the
//                rest of the chapter leans on it.
//   post_order   Deleting and evaluating. Children are finished before the parent needs
//                them. In C++ this is not a preference; see destroy() below.
//   level_order  Row by row, top to bottom. The odd one out: not a recursion, and it
//                needs a queue.
//
// ---------------------------------------------------------------------------
// post_order is why this item comes first in C++ and merely first in C#
// ---------------------------------------------------------------------------
// C# frees a tree by dropping the reference to its root. C++ frees a tree by walking it
// and deleting every node -- and the walk has to be post-order, because
//
//     delete node;
//     destroy(node->left);      // node is freed; this reads a field of freed memory
//
// is undefined behaviour that usually appears to work, right up until an allocation
// reuses the memory. destroy() is at the bottom of this file, it is nine lines, and it
// is the reason BinarySearchTree's destructor cannot be written until this item is.
//
// Recursion, and the stack you did not notice you were using
// ----------------------------------------------------------
// The first three are three lines each because the shape of the problem matches the
// shape of a recursive call. But each call keeps a frame on the call stack, and the
// stack is as deep as the tree is tall. A balanced tree of a million nodes is twenty
// frames and fine; a *degenerate* tree of a million nodes -- exactly what a plain BST
// built from sorted input produces -- is a million frames and overflows.
//
// A C++ stack overflow is not an exception. There is nothing to catch, no stack trace,
// and on Windows the process simply dies with 0xC00000FD. That is worse than C#'s
// version of the same failure, and it is why in_order_iterative is here: it does the
// same walk with an explicit std::stack instead of the call stack, and comparing the
// two is the clearest demonstration in the repo that recursion *is* a stack -- one you
// did not have to declare.
//
// level_order is the one that is not a recursion
// ----------------------------------------------
// Try to write it recursively and there is nothing to recurse on: the node after 30 is
// 70, which is not inside 30's subtree at all. What you need is a to-do list that hands
// things back in the order they were added -- chapter 4's queue, arriving with a job.
// Swap that queue for a stack and you get depth-first instead, which is the whole of
// chapter 14 in one substitution.
//
// Time:  every traversal   O(n) -- each node visited exactly once
// Space: pre/in/post       O(h) call frames
//        level_order       O(w), the widest level, which for a full tree is n/2 --
//                          so level order uses *more* memory than the recursive ones
//                          on a balanced tree, which surprises people
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   namespace dsa::traversals   free functions in a nested namespace. A traversal
//                               belongs to no tree -- it takes a root and returns a
//                               vector -- so there is no state and nothing to be a
//                               member of. C# had to wrap them in a static class
//                               because C# has no free functions.
//
//   std::queue / std::stack     from <queue> and <stack>. These are chapters 4 and 3 as
//                               library components, and both are *adaptors*: by default
//                               std::queue wraps a std::deque and std::stack wraps one
//                               too. That is exactly the "a queue is a deque with half
//                               its methods hidden" argument chapter 4 made, sitting in
//                               the standard library.
//
//   std::vector<int> &out       the recursive helpers take the output vector by
//                               non-const reference and append into it. Returning a
//                               vector from each recursive call and concatenating would
//                               be O(n^2) in copies -- one of the few places where the
//                               obvious functional style is genuinely too slow to use.
#pragma once

#include <cstddef>
#include <cstdlib>
#include <functional>
#include <queue>
#include <stack>
#include <stdexcept>
#include <vector>

#include "tree-node.hpp"

namespace dsa::traversals {
namespace detail {
inline void pre_order_into(const TreeNode *node, std::vector<int> &out) {
    if(node == nullptr) return;
    out.push_back(node->value);
    pre_order_into(node->left, out);
    pre_order_into(node->right, out);
}

inline void in_order_into(const TreeNode *node, std::vector<int> &out) {
    if(node == nullptr) return;
    in_order_into(node->left, out);
    out.push_back(node->value);
    in_order_into(node->right, out);
}

inline void post_order_into(const TreeNode *node, std::vector<int> &out) {
    if(node == nullptr) return;
    post_order_into(node->left, out);
    post_order_into(node->right, out);
    out.push_back(node->value);
}

}

/// Node, then left subtree, then right subtree.
inline std::vector<int> pre_order(const TreeNode *root) {
    // Allocate a std::vector<int> and call a recursive helper that
    // appends into it; the helper is where the traversal lives.
    //
    // That split is the shape all three recursive traversals share. Write the helper as
    // a static (or anonymous-namespace) free function taking
    // `(const TreeNode *node, std::vector<int> &out)`:
    //
    //   if (node == nullptr) return;
    //   out.push_back(node->value);
    //   recurse left; recurse right;
    //
    // The null guard at the top is the base case, and putting it there -- rather than
    // checking each child before recursing -- is what makes the other two traversals a
    // reordering of three lines instead of a rewrite.
    std::vector<int> result;
    detail::pre_order_into(root, result);
    return result;
}

/// Left subtree, then node, then right subtree. **On a search tree this is sorted
/// order**, which most of the rest of the chapter depends on.
inline std::vector<int> in_order(const TreeNode *root) {
    // pre_order with the push_back moved between the two recursive
    // calls. Genuinely that and nothing else.
    //
    // If yours does not come out sorted when given a BinarySearchTree's root, the bug is
    // one of two things and they are easy to tell apart: a traversal fault gives an
    // order that is wrong everywhere, and a tree fault gives an order that is sorted
    // except in one place.
    std::vector<int> result;
    detail::in_order_into(root, result);
    return result;
}

/// Left subtree, then right subtree, then node.
inline std::vector<int> post_order(const TreeNode *root) {
    // pre_order with the push_back moved to the end.
    //
    // Note what this order guarantees: every descendant of a node appears before that
    // node. That is why it is the order you free a tree in -- see destroy below -- the
    // order you evaluate an expression tree in, and the order you compute any
    // "summarise my children" property in.
    std::vector<int> result;
    detail::post_order_into(root, result);
    return result;
}

/// Row by row, top to bottom, left to right within each row. Breadth-first.
inline std::vector<int> level_order(const TreeNode *root) {
    // Not a recursion -- a queue.
    //
    //   if root is nullptr, return an empty vector
    //   std::queue<const TreeNode *> pending; pending.push(root);
    //   while (!pending.empty()):
    //       node = pending.front(); pending.pop();      <-- two calls, see below
    //       out.push_back(node->value)
    //       if (node->left)  pending.push(node->left);
    //       if (node->right) pending.push(node->right);
    //
    // std::queue::pop returns void. front() gives you the element and pop() removes it,
    // and they are two separate calls -- unlike this repo's own LinkedQueue::dequeue,
    // which does both. That split is deliberate in the standard library: a pop that
    // returned by value could not be exception-safe, because the copy on the way out
    // might throw after the element had already been removed. Worth knowing why an API
    // you will find annoying is shaped the way it is.
    //
    // Push left before right, or the rows come out mirrored.
    //
    // Only non-null children go in the queue. Enqueueing nulls and skipping them on the
    // way out also works and is what you want if you ever need the *shape* of the tree
    // rather than its contents, because the nulls mark the gaps.
    //
    // Convince yourself the queue is doing the work: nothing here knows anything about
    // levels, yet the output comes out level by level. That falls out of FIFO alone.
    std::vector<int> result;
    if(root == nullptr) return result;
    std::queue<const TreeNode *> pending;
    pending.push(root);
    while(!pending.empty()){
        const TreeNode *node = pending.front();
        pending.pop();
        result.push_back(node->value);
        if(node->left != nullptr) pending.push(node->left);
        if(node->right != nullptr) pending.push(node->right);
    }
    return result;
}

/// In-order, written with an explicit stack instead of recursion. Same output as
/// in_order, always.
inline std::vector<int> in_order_iterative(const TreeNode *root) {
    // The one that repays being written slowly.
    //
    //   std::stack<const TreeNode *> pending;
    //   const TreeNode *current = root;
    //   while (current != nullptr || !pending.empty()):
    //       while (current != nullptr):        push everything down the left edge
    //           pending.push(current); current = current->left;
    //       current = pending.top(); pending.pop();
    //       out.push_back(current->value);     the leftmost unvisited node
    //       current = current->right;          now do its right subtree
    //
    // The outer condition has to be an OR. `current == nullptr` means "no more to
    // descend into"; a non-empty stack means "there is still work waiting above me".
    // Either alone terminates too early, and testing only the stack drops the very
    // first descent.
    //
    // What to notice when it works: this is not a different algorithm from in_order. It
    // is in_order with the call stack written out by hand -- the pushes are the
    // recursive calls, the pop is the return, and the line after the pop is the line
    // after the recursive call. Every recursion can be transformed this way, and the
    // reason to bother in C++ is blunt: a std::stack lives on the heap and grows until
    // memory runs out, while the call stack is a fixed megabyte and overflowing it kills
    // the process outright with no exception to catch.
    std::vector<int> result;
    if(root == nullptr) return result;
    std::stack<const TreeNode *> pending;
    const TreeNode* current = root;
    while(current != nullptr || !pending.empty()){
        while (current != nullptr) {
            pending.push(current);
            current = current->left;
        }
        current = pending.top();
        pending.pop();
        result.push_back(current->value);
        current = current->right;
    }

    return result;
}

/// The number of levels in the tree. An empty tree is 0, a single node is 1.
inline int height(const TreeNode *root) {
    // Computed by walking, not by reading node->height -- these two
    // must agree, and this is the one that is definitionally correct.
    //
    //   nullptr    -> 0
    //   otherwise  -> 1 + std::max(height(left), height(right))
    //
    // Two lines. It is here rather than only on the tree because the tree's stored
    // height is a cache maintained by hand on every insert and remove, and a cache needs
    // something to check it against. The contract suite compares them at every node
    // after every operation, which is what catches an update left out of one branch.
    if(root == nullptr) return 0;
    return 1 + std::max(height(root->left), height(root->right));
}

/// How many nodes the tree holds.
inline std::size_t count_nodes(const TreeNode *root) {
    // nullptr -> 0, otherwise 1 + count_nodes(left) + count_nodes(right).
    //
    // Same job as height for the tree's stored size: the tree keeps a counter and
    // increments it, and this recounts from scratch so the suite can tell whether the
    // counter has drifted.
    if(root == nullptr) return 0;
    return 1 + count_nodes(root->left) + count_nodes(root->right);
}

/// Whether every node's two subtrees differ in height by at most 1 -- the AVL
/// condition, checked at **every** node rather than only at the root.
inline bool is_balanced(const TreeNode *root) {
    // nullptr -> true, otherwise: both subtrees balanced, AND
    // |height(left) - height(right)| <= 1.
    //
    // "At every node" is the part that matters. A tree can be within 1 at the root and
    // hopelessly lopsided two levels down, so a check that only looks at the root passes
    // trees an AVL would never produce. avl-tree.test.cpp calls this after every
    // operation in the shared suite, which is the whole reason it exists.
    //
    // Written the obvious way this is O(n^2), because height re-walks each subtree for
    // every node. Fine for a test helper and genuinely not fine in production, which is
    // precisely why AvlTree caches the height on the node instead of recomputing it.
    if (root == nullptr) return true;
    return is_balanced(root->left) && is_balanced(root->right)
    && (abs(height(root->left) - height(root->right)) <= 1);
}

/// Frees every node of the tree, children first.
///
/// The method with no counterpart in the C# file, and the reason this item comes first
/// in C++. Called by BinarySearchTree's destructor and by its clear().
inline void destroy(TreeNode *root) {
    // A post-order traversal whose "visit" is a delete:
    //
    //   if (root == nullptr) return;
    //   destroy(root->left);
    //   destroy(root->right);
    //   delete root;
    //
    // The delete goes **last**. Deleting first and then recursing reads root->left out
    // of memory that has just been freed -- undefined behaviour, and the kind that
    // usually appears to work, so no assertion in this repo will catch it. Build the
    // test with -fsanitize=address and it is reported immediately, which is what that
    // flag is for.
    //
    // `delete nullptr` is explicitly safe, so the guard at the top is about the
    // recursion terminating rather than about the delete.
    //
    // Note that this takes a non-const TreeNode *, unlike every other function in this
    // file. Everything else here promises not to modify the tree; this one destroys it,
    // and the type says so.
    if (root == nullptr) return;
    destroy(root->left);
    destroy(root->right);
    delete root;
}

} // namespace dsa::traversals
