// Binary Search Tree  [structure]
//
// A TreeNode on its own promises nothing. A binary search tree adds one rule, and every
// useful thing in this file falls out of it:
//
//     **Everything in a node's left subtree is smaller than it. Everything in its right
//     subtree is larger.** At every node, not just the root.
//
//                    50            Looking for 40:
//                  /    \            40 < 50, go left.   one comparison
//                30      70          40 > 30, go right.  two
//               /  \    /  \         found.              three
//             20    40 60    80
//
// What a search tree buys over the hash table of chapter 5 is the thing the hash table
// threw away: **order**. min, max, "the values between 30 and 60", and in-order
// traversal giving sorted output are all free here and all impossible there. That is
// the trade, and it is why both structures exist.
//
// Which is where it goes wrong, and why avl-tree.hpp exists
// ---------------------------------------------------------
// Nothing above says the tree is short. Insert 1, 2, 3, 4, 5 in that order and every
// value is larger than everything before it, so every one goes right:
//
//     1
//      \                A linked list. contains is O(n). The tree has broken no rule --
//       2               it is a perfectly valid search tree -- it has just stopped
//        \              being any use, and it did so on the most ordinary input
//         3             imaginable: data that arrived in order.
//          \
//           4
//
// Sorted input is the *normal* case -- timestamps, ids, anything with an ORDER BY -- so
// a plain BST fails in exactly the situation you are most likely to be in. AvlTree fixes
// it by overriding one method of this class, and the measurement is in the suite: a
// thousand sorted inserts give this class a height of 1000 and AvlTree a height of 10.
//
// In C++ that degeneracy has a second cost C# does not have. insert_into and remove_from
// are recursive, so a thousand-deep tree is a thousand call frames -- and a stack
// overflow here kills the process outright with no exception to catch.
//
// Why this chapter has a base class where chapters 3, 4 and 5 had templates
// -------------------------------------------------------------------------
// Because there is a real algorithm to share and the two classes are genuinely related
// by *is-a*: an AVL tree is a binary search tree, with a constraint. Everything --
// insert, remove, contains, min, max, the descent, the counting, the height bookkeeping
// -- lives here, and AvlTree differs in one method that this class defines as doing
// nothing:
//
//     virtual TreeNode *balance(TreeNode *node) { return node; }
//
// That line is the entire difference between an O(n) structure and an O(log n) one.
//
// Note that the *test* suite still uses a template, as it has since chapter 3, and gets
// the same benefit as always: bst-contract.hpp needs no declared relationship between
// the two classes, even though one happens to exist.
//
// The recursion returns the subtree
// ---------------------------------
// insert_into and remove_from take a subtree and return the subtree *as it should now
// be*, and the caller reassigns:
//
//     node->left = insert_into(node->left, value);
//
// That looks redundant when nothing changed -- most of the time it assigns node->left
// back to itself -- and it is what makes the whole design work. The parent never has to
// know whether its child was replaced, whether a rotation moved a different node into
// that position, or whether the subtree became null. It just takes whatever comes back.
// Without it, every method needs a parent pointer and an "am I a left child?" question
// at every step, and AvlTree's rotations become unwritable.
//
// It is the single most important idea in this file.
//
// remove, and the three cases
// ---------------------------
//   No children      delete the node, return nullptr.
//   One child        remember the child, delete the node, return the child.
//   Two children     Neither child can take the place. So do not move any node: **copy
//                    the value** of the in-order successor -- the smallest value in the
//                    right subtree -- into this node, then delete that successor from
//                    the right subtree instead.
//
// The successor is the right answer because it is larger than everything on the left and
// smaller than everything else on the right, which is exactly what the slot requires.
// And it has at most one child, so the recursive delete of it lands in an easy case.
//
// **Read what you need from a node before you delete it.** `delete node; return
// node->right;` is undefined behaviour, and the C# version of this method has no
// equivalent mistake available to it because it never frees anything.
//
// Time:  contains / insert / remove / min / max   O(h)
//        to_vector / clear                        O(n)
//        size / empty / height                    O(1)
// Space: O(n) nodes, plus O(h) call frames during any recursive operation.
//
// h is the height, and the whole chapter is an argument about h. For this class h is
// anything from log2(n) to n depending on the order the values arrived in. For AvlTree
// it is always about 1.44 * log2(n).
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   virtual ~BinarySearchTree()   a **virtual** destructor, and it is not optional. This
//                                 class is meant to be inherited from, so an AvlTree may
//                                 be held and deleted through a BinarySearchTree *. If
//                                 the destructor is not virtual, that delete runs this
//                                 class's destructor only, and any subclass cleanup
//                                 never happens. AvlTree adds no members, so nothing
//                                 would actually leak here -- which is exactly why it is
//                                 worth writing anyway: the rule is about the shape of
//                                 the class, not about what you happen to store today.
//
//   virtual ... balance(...)      `virtual` written explicitly. C++ methods are
//                                 non-virtual by default -- the opposite of C# -- so
//                                 omitting it turns AvlTree's override into a separate
//                                 method that nothing ever calls, and the AVL tree
//                                 silently behaves exactly like this class. There is no
//                                 warning for that, which is why AvlTree writes
//                                 `override` on its side: with it, a signature mismatch
//                                 is a compile error instead of a silent no-op.
//
//   protected                     RootNode and the two helpers are protected rather than
//                                 private, so the subclass can reach them. Note that
//                                 `protected` in C++ means the same as in C#, but there
//                                 is no `protected internal` and no `private protected`.
#pragma once

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "binary-tree-traversals.hpp"
#include "tree-node.hpp"

namespace dsa {

/// A binary search tree of ints, with no duplicates.
class BinarySearchTree {
public:
    BinarySearchTree() = default;

    virtual ~BinarySearchTree() {
        // Virtual, so that deleting an AvlTree through a BinarySearchTree * runs the
        // right one. See the note at the top of the file.
        //
        // A destructor must never let an exception escape -- doing so calls
        // std::terminate -- and destroy() throws while it is still a stub, hence the
        // guard. Delete the try/catch once traversals::destroy is written; the finished
        // version cannot throw.

        traversals::destroy(root_);
    }

    // Copying is disabled: the default copy would duplicate the root pointer and hand two
    // trees the same nodes, so both destructors would free them. A real deep copy would
    // be a pre-order traversal allocating as it goes, and is worth writing once for
    // practice. See cpp\notes\special-members.cpp.
    BinarySearchTree(const BinarySearchTree &) = delete;
    BinarySearchTree &operator=(const BinarySearchTree &) = delete;

    std::size_t size() const { return count_; }

    bool empty() const { return count_ == 0; }

    /// The root, for the traversals to walk. Handing out the internal nodes is not
    /// something a production API should do -- a caller could reassign left and silently
    /// corrupt the tree, and the const here only stops the most obvious version of that
    /// -- and it is done because the traversals are a catalogue item in their own right
    /// and have to be given something to traverse.
    const TreeNode *root() const { return root_; }

    /// The number of levels. O(1), read from the cached height on the root, rather than
    /// O(n) like traversals::height -- and the suite checks the two agree after every
    /// operation.
    int height() const { return height_of(root_); }

    /// Adds `value`. Returns false if it was already present, in which case the tree is
    /// unchanged.
    ///
    /// Written out, not stubbed: it is the counting wrapper around the recursion. Note
    /// the trick it uses to answer "was it new?" -- the recursion increments count_ when
    /// it creates a node, so comparing before and after says whether anything was
    /// created, without an extra contains walk or a flag threaded through.
    bool insert(int value) {
        const std::size_t before = count_;
        root_ = insert_into(root_, value);
        return count_ != before;
    }

    /// Removes `value`. Returns whether it was there.
    bool remove(int value) {
        const std::size_t before = count_;
        root_ = remove_from(root_, value);
        return count_ != before;
    }

    /// Whether `value` is in the tree. O(h).
    bool contains(int value) const {
        // A loop, not a recursion -- there is nothing to do on the way
        // back up, so recursing here only costs stack frames, and in C++ those are the
        // frames that run out.
        //
        //   const TreeNode *node = root_;
        //   while (node != nullptr):
        //       if (value < node->value)      node = node->left;
        //       else if (value > node->value) node = node->right;
        //       else                          return true;
        //   return false;
        //
        // Notice the shape against chapter 12's binary search. Same halving, same
        // O(log n), and the difference is that binary search halves an array by
        // computing an index and this halves a tree by following a pointer -- which is
        // what lets the tree stay sorted through an insert in O(log n) where the array
        // needs O(n) to shift everything along.
        const TreeNode *node = root_;
        while (node != nullptr) {
            if(value < node->value) node = node->left;
            else if (value > node->value) node = node->right;
            else return true;
        }
        return false;
    }

    /// The smallest value. Throws std::out_of_range when empty. O(h).
    int min() const {
        // Throw std::out_of_range when the tree is empty, then walk
        // left from the root until left is nullptr and return that node's value.
        //
        // There is nothing to compare: the ordering rule already guarantees the leftmost
        // node is the smallest, which is one of the payoffs for maintaining the rule on
        // every insert.
        if(empty()) throw std::out_of_range("BinarySearchTree::min");

        const TreeNode *node = root_;
        while (node->left != nullptr) {
            node = node->left;
        }
        return node->value;
    }

    /// The largest value. Throws std::out_of_range when empty. O(h).
    int max() const {
        // min, mirrored.
        if(empty()) throw std::out_of_range("BinarySearchTree::max");
        const TreeNode *node = root_;
        while (node->right != nullptr) {
            node = node->right;
        }
        return node->value;
    }

    /// Drops every value.
    void clear() {
        // traversals::destroy(root_), then root_ = nullptr and
        // count_ = 0.
        //
        // Two of those three lines have no counterpart in C#, where this method is
        // `RootNode = null; _count = 0;` and the garbage collector does the rest. Open
        // the two files side by side here: with HashTableChaining::clear, this is the
        // place in the repo where the difference is starkest.
        //
        // Setting root_ to nullptr after the destroy is not tidying up. destroy frees the
        // nodes but cannot change your pointer, so leaving root_ where it is leaves the
        // tree holding a dangling pointer to freed memory -- and the destructor will then
        // free it a second time.
        traversals::destroy(root_);
        root_ = nullptr;
        count_ = 0;
    }

    /// The values in ascending order. O(n).
    ///
    /// Written out: it is an in-order traversal, and traversals owns that. The fact that
    /// this one-line delegation returns *sorted* output is the headline property of the
    /// structure.
    std::vector<int> to_vector() const { return traversals::in_order(root_); }

protected:
    /// The hook. Given a node whose children are already correct and whose height has
    /// already been updated, return the node that should sit in its place.
    ///
    /// Here it returns the node untouched, which is what makes this class the unbalanced
    /// search tree. AvlTree overrides it to rotate and inherits everything else. Written
    /// out rather than stubbed because a hook whose entire content is "do nothing" is not
    /// an exercise -- but it is the most important line in the chapter.
    virtual TreeNode *balance(TreeNode *node) { return node; }

    /// The height of a possibly-null subtree. Null is 0, which is what makes a leaf's
    /// height 1 and removes a special case from every calculation in AvlTree.
    static int height_of(const TreeNode *node) { return node == nullptr ? 0 : node->height; }

    /// Recomputes `node`'s cached height from its children's. Must be called on every
    /// node whose children may have changed, on the way back up.
    static void update_height(TreeNode *node) {
        node->height = 1 + std::max(height_of(node->left), height_of(node->right));
    }

    TreeNode *root_ = nullptr;

private:
    /// Inserts into a subtree and returns what that subtree should now be.
    TreeNode *insert_into(TreeNode *node, int value) {
        // The recursion the whole file is built on.
        //
        //   if (node == nullptr):           the value belongs right here
        //       ++count_;
        //       return new TreeNode(value);
        //   if (value < node->value)        node->left  = insert_into(node->left, value);
        //   else if (value > node->value)   node->right = insert_into(node->right, value);
        //   else                            return node;   already here -- see below
        //
        //   update_height(node);
        //   return balance(node);
        //
        // Those last two lines are the ones AvlTree depends on. They run on every node on
        // the path back up to the root -- exactly the set of nodes whose subtree just
        // changed shape -- so by the time the recursion returns, every affected height is
        // right and every affected node has been offered to balance(). Leave either out
        // and this class still passes its own suite while AvlTree fails all of its.
        //
        // The duplicate case returns *before* update_height and balance, and that is not
        // an optimisation: falling through would call balance on a node whose subtree did
        // not change, which is harmless here and a real bug once rotations exist.

        if (node == nullptr){
            count_++;
            return new TreeNode(value);
        }

        if(value < node->value) {
            node->left = insert_into(node->left, value);
        }
        else if(value > node->value) {
            node->right = insert_into(node->right, value);
        }
        else{
            return node;
        }

        update_height(node);
        return balance(node);
    }

    /// Removes from a subtree and returns what that subtree should now be -- which may be
    /// nullptr, and may be a different node than the one passed in.
    TreeNode *remove_from(TreeNode *node, int value) {
        // The hard one, and the only method in the chapter that frees
        // memory. Read the three cases at the top of the file first.
        //
        //   if (node == nullptr) return nullptr;              not here
        //   if (value < node->value)      node->left  = remove_from(node->left, value);
        //   else if (value > node->value) node->right = remove_from(node->right, value);
        //   else:                                             this is the one
        //
        //       --count_;   exactly once, here -- not inside the two-children branch,
        //                   which recurses into remove_from again and would count that
        //                   removal too. The easiest way to get size() wrong in the
        //                   whole chapter.
        //
        //       no left child:   TreeNode *child = node->right; delete node; return child;
        //       no right child:  TreeNode *child = node->left;  delete node; return child;
        //
        //       Read `child` out **before** the delete. `delete node; return node->right;`
        //       reads a field of freed memory -- undefined behaviour that usually appears
        //       to work, which is the dangerous kind. C# has no version of this mistake
        //       available to it.
        //
        //       both children:   walk node->right then left as far as it goes to find the
        //                        in-order successor. Copy its value into node->value.
        //                        Then node->right = remove_from(node->right, thatValue),
        //                        and fall through to the height/balance lines below. That
        //                        recursive call will decrement count_ again for the same
        //                        logical removal, so put it back up by one first -- or
        //                        decrement only in the two easy branches. Pick one and be
        //                        able to say why.
        //
        //                        Do not delete anything in this branch. The node stays;
        //                        only its value changes, and the recursive call frees the
        //                        successor.
        //
        //   update_height(node);
        //   return balance(node);
        //
        // Two silent failures to watch for:
        //   * deleting from node->left instead of node->right in the two-children case.
        //     Removes an unrelated value and leaves a still-valid search tree, so only a
        //     contents comparison catches it -- which is why the suite compares
        //     to_vector against a sorted model after every single removal.
        //   * copying the successor's value but not removing the successor. Leaves a
        //     duplicate, which contains() cannot see and to_vector() can.
        if (node == nullptr) return nullptr;

        if(value < node->value){
            node->left = remove_from(node->left, value);
        }
        else if(value > node->value){
            node->right = remove_from(node->right, value);
        }
        else{
            if(node->left == nullptr && node->right == nullptr){
                --count_;
                delete node;
                return nullptr;
            }
            else if (node->left != nullptr && node->right == nullptr){
                --count_;
                auto child = node->left;
                delete node;
                return child;
            }
            else if (node->left == nullptr && node->right != nullptr){
                --count_;
                auto child = node->right;
                delete node;
                return child;
            }
            else {
                auto temp = node->right;
                while (temp->left != nullptr) {
                    temp = temp->left;
                }
                int newValue = temp->value;
                node->right = remove_from(node->right, newValue);
                node->value = newValue;
            }
        }

        update_height(node);
        return balance(node);
    }

    std::size_t count_ = 0;
};

} // namespace dsa
