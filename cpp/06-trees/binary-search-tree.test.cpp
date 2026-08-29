#include "binary-search-tree.hpp"
#include "bst-contract.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first with the plain contract::tree_match -- this tree has
// no balance invariant to add, and the fact that only one of the two drivers strengthens
// its match is genuinely the difference between the implementations -- and then the cases
// that are about the thing this class deliberately does *not* do.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up to
// that point. An out_of_range from a finished method is a real result and is not caught.
//
// Run this one under a sanitizer once it compiles. Every node is a raw `new`, remove()
// frees them by hand, and the destructor frees the rest -- none of which any assertion in
// this file can see:
//
//   clang++ -std=c++20 -Wall -Wextra -fsanitize=address 06-trees\binary-search-tree.test.cpp -o t.exe
int main() {
    try {
        contract::run<dsa::BinarySearchTree>(
            "bst",
            [](const std::string &label, dsa::BinarySearchTree &tree,
               const std::vector<int> &expected) { contract::tree_match(label, tree, expected); });

        {
            // The chapter's whole argument, measured. A thousand values inserted in
            // order, and every one is larger than everything before it, so every one goes
            // right -- and the tree is a thousand levels tall.
            //
            // Nothing is broken. Every assertion in the shared suite passes: the contents
            // are right, the ordering rule holds at every node, min and max are correct.
            // It is a perfectly valid binary search tree in which every lookup is O(n).
            //
            // avl-tree.test.cpp has the same case with the same input and asserts a
            // height of at most 15. That pair of numbers -- 1000 against 15 -- is the
            // reason the AVL item is in the catalogue.
            dsa::BinarySearchTree tree;
            for (int i = 1; i <= 1000; ++i) tree.insert(i);

            check::equal("bst: sorted input size", tree.size(), std::size_t{1000});
            check::equal("bst: sorted input is a thousand levels tall", tree.height(), 1000);
            check::is_true("bst: and is not balanced",
                           !dsa::traversals::is_balanced(tree.root()));

            // A right spine and nothing else: no node anywhere has a left child.
            bool spine = true;
            for (const dsa::TreeNode *node = tree.root(); node != nullptr; node = node->right) {
                if (node->left != nullptr) spine = false;
            }
            check::is_true("bst: sorted input produced a right spine", spine);
        }

        {
            dsa::BinarySearchTree tree;
            for (int i = 1000; i >= 1; --i) tree.insert(i);

            check::equal("bst: reverse sorted input is also a thousand tall", tree.height(), 1000);

            bool spine = true;
            for (const dsa::TreeNode *node = tree.root(); node != nullptr; node = node->left) {
                if (node->right != nullptr) spine = false;
            }
            check::is_true("bst: reverse sorted input produced a left spine", spine);
        }

        {
            // The other half of the picture, and the reason a plain BST is not simply a
            // bad structure. Random insertion order gives an expected height of about
            // 3 * log2(n) -- around 30 for a thousand nodes -- so a BST fed genuinely
            // unordered data is fine.
            //
            // The bound is loose because the height is a random variable. What it rules
            // out is the degenerate case, and the case above proves the degenerate case is
            // reachable.
            std::mt19937 rng(20260828);
            std::vector<int> values;
            for (int i = 0; i < 1000; ++i) values.push_back(i);
            std::shuffle(values.begin(), values.end(), rng);

            dsa::BinarySearchTree tree;
            for (int value : values) tree.insert(value);

            check::equal("bst: shuffled size", tree.size(), std::size_t{1000});
            check::is_true("bst: shuffled input gives a reasonable height",
                           tree.height() < 40 && tree.height() > 10);
        }

        {
            // Pins down the structure rather than just the contents, so that "insert
            // descends and hangs the new node off the bottom" is actually asserted rather
            // than assumed -- and so the difference from AvlTree, which rearranges, is
            // visible in a small case you can read.
            //
            //         50
            //        /  \
            //      30    70
            //        \
            //         40
            dsa::BinarySearchTree tree;
            for (int value : {50, 30, 70, 40}) tree.insert(value);

            check::equal("bst: shape pre-order", dsa::traversals::pre_order(tree.root()),
                         std::vector<int>({50, 30, 40, 70}));
            check::is_true("bst: 30 has no left child", tree.root()->left->left == nullptr);
            check::equal("bst: 40 hangs off 30", tree.root()->left->right->value, 40);
        }

        {
            // The negative of the AVL case. Removing the root promotes the in-order
            // successor's value -- the shape changes because it has to, not because
            // anything is trying to balance it.
            dsa::BinarySearchTree tree;
            for (int value : {50, 30, 70, 60, 80, 55}) tree.insert(value);

            tree.remove(50);

            check::equal("bst: the successor took the root's value", tree.root()->value, 55);
            check::equal("bst: shape after removing the root",
                         dsa::traversals::pre_order(tree.root()),
                         std::vector<int>({55, 30, 70, 60, 80}));
            contract::tree_match("bst: contents after removing the root", tree,
                                 std::vector<int>({30, 55, 60, 70, 80}));
        }

        {
            // clear() has to free every node and leave the tree usable, and neither half
            // is visible from an assertion -- a clear that only nulls the root leaks the
            // whole tree, and one that frees without nulling leaves a dangling pointer the
            // destructor will free a second time. This case is here so that a sanitizer
            // build has something to report on.
            dsa::BinarySearchTree tree;
            for (int i = 0; i < 500; ++i) tree.insert(i);
            tree.clear();
            check::is_true("bst: cleared five hundred nodes", tree.empty());

            for (int i = 0; i < 500; ++i) tree.insert(i);
            check::equal("bst: refilled after the clear", tree.size(), std::size_t{500});
            tree.clear();
            check::equal("bst: cleared again", tree.height(), 0);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and
        // look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
