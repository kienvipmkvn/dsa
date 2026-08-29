#include "binary-tree-traversals.hpp"

#include "../check.hpp"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// The traversals are tested against trees built by hand rather than by a
// BinarySearchTree, on purpose: this item comes first, nothing else in the chapter can be
// checked until it works, and a suite that built its input with the structure it is about
// to verify would be circular.
//
// Hand-built trees also let the cases include shapes a search tree would never produce --
// unordered values, a tree leaning entirely one way, a single spine with one branch --
// which is what separates a traversal that walks the structure from one that has
// accidentally learned to sort.
namespace {

/// A pool the test trees are built out of.
///
/// std::deque rather than std::vector, and the reason matters: a vector reallocates as it
/// grows and every pointer into it becomes dangling, which would quietly corrupt every
/// tree built before the reallocation. std::deque guarantees that references and pointers
/// to existing elements stay valid across a push_back -- one of the few concrete reasons
/// to reach for it over a vector.
///
/// Using a pool at all rather than `new` means these cases allocate nothing individually
/// and leak nothing, so a sanitizer build reports only what destroy() is responsible for.
std::deque<dsa::TreeNode> pool;

dsa::TreeNode *node(int value, dsa::TreeNode *left = nullptr, dsa::TreeNode *right = nullptr) {
    pool.emplace_back(value);
    dsa::TreeNode *created = &pool.back();
    created->left = left;
    created->right = right;
    return created;
}

/// The example from the file header.
///
///              50
///            /    \
///          30      70
///         /  \    /  \
///       20    40 60    80
dsa::TreeNode *balanced7() {
    return node(50, node(30, node(20), node(40)), node(70, node(60), node(80)));
}

/// A tree leaning entirely right: 1 -> 2 -> 3 -> ... What a plain BST built from sorted
/// input becomes, and the shape that breaks recursion at depth.
dsa::TreeNode *right_spine(int count) {
    dsa::TreeNode *root = node(1);
    dsa::TreeNode *tail = root;
    for (int i = 2; i <= count; ++i) {
        tail->right = node(i);
        tail = tail->right;
    }
    return root;
}

/// A pseudo-random tree of `size` nodes with arbitrary shape and arbitrary values --
/// deliberately not a search tree.
dsa::TreeNode *random_tree(std::mt19937 &rng, int size) {
    if (size == 0) return nullptr;
    std::uniform_int_distribution<int> split(0, size - 1);
    std::uniform_int_distribution<int> value(0, 99);

    const int left = split(rng);
    dsa::TreeNode *l = random_tree(rng, left);
    dsa::TreeNode *r = random_tree(rng, size - 1 - left);
    return node(value(rng), l, r);
}

std::vector<int> sorted(std::vector<int> values) {
    std::sort(values.begin(), values.end());
    return values;
}

} // namespace

// While the implementation is still stubbed, every unwritten function throws
// std::logic_error. main catches it, names the function, and reports whatever passed up to
// that point.
//
// Worth a sanitizer build once destroy() compiles -- it is the only function here that
// frees anything, and its bug (deleting before recursing) is invisible to every assertion:
//
//   clang++ -std=c++20 -Wall -Wextra -fsanitize=address 06-trees\binary-tree-traversals.test.cpp -o t.exe
int main() {
    using namespace dsa::traversals;

    try {
        // ---------------- the empty tree and the single node ----------------
        {
            // The base case of all four, and the one people forget until a null root
            // arrives. An empty vector, and no crash.
            const std::vector<int> none;
            check::equal("pre_order of nothing", pre_order(nullptr), none);
            check::equal("in_order of nothing", in_order(nullptr), none);
            check::equal("post_order of nothing", post_order(nullptr), none);
            check::equal("level_order of nothing", level_order(nullptr), none);
            check::equal("in_order_iterative of nothing", in_order_iterative(nullptr), none);

            check::equal("height of nothing", height(nullptr), 0);
            check::equal("count of nothing", count_nodes(nullptr), std::size_t{0});
            check::is_true("nothing is balanced", is_balanced(nullptr));
        }

        {
            dsa::TreeNode *root = node(42);
            const std::vector<int> one = {42};
            check::equal("pre_order of one node", pre_order(root), one);
            check::equal("in_order of one node", in_order(root), one);
            check::equal("post_order of one node", post_order(root), one);
            check::equal("level_order of one node", level_order(root), one);
            check::equal("in_order_iterative of one node", in_order_iterative(root), one);

            check::equal("height of one node", height(root), 1);
            check::equal("count of one node", count_nodes(root), std::size_t{1});
            check::is_true("one node is balanced", is_balanced(root));
        }

        // ---------------- the four orders ----------------
        {
            // All four in one place, side by side, because the point is that they differ.
            // Any two of them agreeing on this tree means one of them is the other.
            dsa::TreeNode *root = balanced7();
            check::equal("pre_order", pre_order(root), std::vector<int>({50, 30, 20, 40, 70, 60, 80}));
            check::equal("in_order", in_order(root), std::vector<int>({20, 30, 40, 50, 60, 70, 80}));
            check::equal("post_order", post_order(root), std::vector<int>({20, 40, 30, 60, 80, 70, 50}));
            check::equal("level_order", level_order(root), std::vector<int>({50, 30, 70, 20, 40, 60, 80}));
        }

        {
            // The most important case in the file. This tree is *not* a search tree -- the
            // values are deliberately scrambled -- so in_order comes out unsorted, and it
            // must.
            //
            // An implementation that sorts, or that visits children in value order rather
            // than in structural order, passes every other case here and fails this one.
            // "In-order gives sorted output" is a property of the search tree, not of the
            // traversal, and confusing the two is the standard misunderstanding.
            //
            //          9
            //        /   \
            //       4     1
            //      / \
            //     7   3
            dsa::TreeNode *root = node(9, node(4, node(7), node(3)), node(1));

            check::equal("in_order is a walk, not a sort", in_order(root),
                         std::vector<int>({7, 4, 3, 9, 1}));
            check::equal("pre_order of the scrambled tree", pre_order(root),
                         std::vector<int>({9, 4, 7, 3, 1}));
            check::equal("post_order of the scrambled tree", post_order(root),
                         std::vector<int>({7, 3, 4, 1, 9}));
            check::equal("level_order of the scrambled tree", level_order(root),
                         std::vector<int>({9, 4, 1, 7, 3}));
        }

        {
            // A right spine. Three of the four traversals collapse onto each other and
            // post_order does not, which is a good check that each one visits the node at
            // its own moment rather than borrowing a neighbour's.
            dsa::TreeNode *root = right_spine(4);
            check::equal("right spine pre_order", pre_order(root), std::vector<int>({1, 2, 3, 4}));
            check::equal("right spine in_order", in_order(root), std::vector<int>({1, 2, 3, 4}));
            check::equal("right spine post_order", post_order(root), std::vector<int>({4, 3, 2, 1}));
            check::equal("right spine level_order", level_order(root), std::vector<int>({1, 2, 3, 4}));
            check::equal("right spine height", height(root), 4);
            check::is_true("right spine is not balanced", !is_balanced(root));
        }

        {
            // The mirror. Now pre_order is the odd one out. Together with the case above
            // this catches a traversal with left and right swapped, which every other case
            // in the file would pass.
            dsa::TreeNode *root = node(4, node(3, node(2, node(1))));
            check::equal("left spine pre_order", pre_order(root), std::vector<int>({4, 3, 2, 1}));
            check::equal("left spine in_order", in_order(root), std::vector<int>({1, 2, 3, 4}));
            check::equal("left spine post_order", post_order(root), std::vector<int>({1, 2, 3, 4}));
            check::equal("left spine level_order", level_order(root), std::vector<int>({4, 3, 2, 1}));
        }

        {
            // Level order on a tree whose rows are ragged. A recursive attempt at
            // level-order -- or one that pushes right before left -- produces a plausible
            // wrong answer here rather than an obviously wrong one.
            //
            //           1
            //         /   \
            //        2     3
            //         \   /
            //          4 5
            //           \
            //            6
            dsa::TreeNode *root = node(1, node(2, nullptr, node(4, nullptr, node(6))), node(3, node(5)));

            check::equal("ragged level_order", level_order(root),
                         std::vector<int>({1, 2, 3, 4, 5, 6}));
            check::equal("ragged pre_order", pre_order(root), std::vector<int>({1, 2, 4, 6, 3, 5}));
            check::equal("ragged in_order", in_order(root), std::vector<int>({2, 4, 6, 1, 5, 3}));
        }

        {
            // A traversal reports positions, not a set. Four nodes holding 7 give four 7s.
            dsa::TreeNode *root = node(7, node(7, node(7)), node(7));
            check::equal("duplicates are separate nodes", level_order(root),
                         std::vector<int>({7, 7, 7, 7}));
            check::equal("and counted separately", count_nodes(root), std::size_t{4});
        }

        // ---------------- recursive versus iterative ----------------
        {
            // Two implementations of one order, checked against each other on three
            // hundred pseudo-random trees rather than on any single example. Far better
            // than a hand-written case: it covers shapes nobody would think to draw, and
            // the seed is fixed so a failure is reproducible.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> size(1, 39);

            bool ok = true;
            for (int trial = 0; trial < 300; ++trial) {
                dsa::TreeNode *root = random_tree(rng, size(rng));
                if (in_order(root) != in_order_iterative(root)) ok = false;
            }
            check::is_true("in_order_iterative matches the recursive version", ok);
        }

        {
            // Ten thousand nodes in a straight line -- exactly what a plain BST built from
            // sorted input becomes. The recursive version is ten thousand call frames deep
            // here, which the default stack does survive; make it a million and it does
            // not, and a C++ stack overflow is not an exception you can catch, it is the
            // process dying.
            //
            // The iterative version keeps its stack on the heap, so its only limit is
            // memory. That is the practical reason to know the transformation.
            dsa::TreeNode *root = right_spine(10000);
            const std::vector<int> walked = in_order_iterative(root);

            check::equal("the iterative version survives a deep tree", walked.size(),
                         std::size_t{10000});
            check::equal("and starts in the right place", walked.front(), 1);
            check::equal("and ends in the right place", walked.back(), 10000);
        }

        // ---------------- height, count_nodes, is_balanced ----------------
        {
            // The convention the whole chapter depends on: a leaf is 1 and a null child is
            // 0, which is what removes the special case from every AVL calculation. Get it
            // wrong here and every rotation is off by one later.
            check::equal("height of a leaf", height(node(1)), 1);
            check::equal("height of the balanced seven", height(balanced7()), 3);
            check::equal("height of a spine of a hundred", height(right_spine(100)), 100);
        }

        {
            // One deep branch and one shallow one. Taking the smaller side -- or the left
            // side unconditionally -- passes on any symmetric tree and fails here.
            dsa::TreeNode *root = node(1, node(2), node(3, nullptr, node(4, nullptr, node(5))));
            check::equal("height is the longer side", height(root), 4);
        }

        {
            check::equal("count of the balanced seven", count_nodes(balanced7()), std::size_t{7});
            check::equal("count of a spine of five hundred", count_nodes(right_spine(500)),
                         std::size_t{500});
        }

        {
            // The case that matters, and the reason avl-tree.test.cpp can trust
            // is_balanced.
            //
            // The root's two subtrees are both 3 tall, so a check that only looks at the
            // root says "balanced". Two levels down, node 2 has a left subtree 2 tall and
            // no right subtree at all, so the tree is not balanced and an AVL would never
            // have produced it.
            //
            //            1
            //          /   \
            //         2     3
            //        /       \
            //       4         5
            //      /           \
            //     6             7
            dsa::TreeNode *root =
                node(1, node(2, node(4, node(6))), node(3, nullptr, node(5, nullptr, node(7))));

            check::equal("both subtrees are the same height", height(root->left), height(root->right));
            check::is_true("is_balanced checks every node, not just the root", !is_balanced(root));
        }

        {
            // The invariant is "differ by at most 1", not "differ by 0". A stricter check
            // rejects trees an AVL legitimately produces -- and since the AVL suite asserts
            // this after every operation, a too-strict version would make that suite
            // impossible to pass with a correct implementation.
            dsa::TreeNode *root = node(1, node(2, node(3)), node(4));
            check::is_true("a one-level difference is balanced", is_balanced(root));
            check::is_true("the balanced seven is balanced", is_balanced(balanced7()));
        }

        // ---------------- all four agree on the contents ----------------
        {
            // Different orders, same multiset -- every traversal visits every node exactly
            // once. A traversal that skips a subtree or visits one twice fails here even
            // when its order happens to look right.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> size(1, 59);

            bool ok = true;
            for (int trial = 0; trial < 200; ++trial) {
                dsa::TreeNode *root = random_tree(rng, size(rng));

                const std::vector<int> pre = sorted(pre_order(root));
                if (sorted(in_order(root)) != pre) ok = false;
                if (sorted(post_order(root)) != pre) ok = false;
                if (sorted(level_order(root)) != pre) ok = false;
                if (count_nodes(root) != pre.size()) ok = false;
            }
            check::is_true("all four traversals agree on the contents", ok);
        }

        // ---------------- destroy ----------------
        {
            // The function with no counterpart in the C# file. There is very little to
            // assert -- a correct destroy leaves nothing to look at, and an incorrect one
            // that deletes before recursing usually appears to work -- so what this case
            // really does is give a sanitizer build something to report on.
            //
            // Build with -fsanitize=address and this block is the difference between a
            // clean run and a page of "heap-use-after-free" or "detected memory leaks".
            // Without it, nothing here can tell you whether destroy is right.
            dsa::TreeNode *tree = new dsa::TreeNode(50);
            tree->left = new dsa::TreeNode(30);
            tree->right = new dsa::TreeNode(70);
            tree->left->left = new dsa::TreeNode(20);
            tree->left->right = new dsa::TreeNode(40);
            tree->right->right = new dsa::TreeNode(80);

            check::equal("destroy: the tree exists first", count_nodes(tree), std::size_t{6});
            destroy(tree);
            check::is_true("destroy: freed a six-node tree", true);

            // A spine of ten thousand, which is also the depth destroy recurses to.
            dsa::TreeNode *deep = new dsa::TreeNode(0);
            dsa::TreeNode *tail = deep;
            for (int i = 1; i < 10000; ++i) {
                tail->right = new dsa::TreeNode(i);
                tail = tail->right;
            }
            destroy(deep);
            check::is_true("destroy: freed a ten thousand node spine", true);

            // Freeing nothing is legal and must not crash: `delete nullptr` is defined,
            // and the guard at the top of destroy is about the recursion terminating.
            destroy(nullptr);
            check::is_true("destroy: freeing nothing is harmless", true);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and
        // look like a pass.
        check::is_true(std::string("every function written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
