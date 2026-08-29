#include "avl-tree.hpp"
#include "bst-contract.hpp"

#include <cmath>
#include <cstddef>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

/// The strengthened match. This is the driver that adds to the shared suite, and the two
/// extra checks are why this file is short: every case in bst-contract.hpp now also
/// asserts that the tree is balanced at every node and that its height respects the AVL
/// bound. A rotation that fires at the wrong moment, or a height left stale by one branch
/// of remove, fails at the operation that caused it rather than surfacing as a
/// mysteriously tall tree later.
void strict_match(const std::string &label, dsa::AvlTree &tree, const std::vector<int> &expected) {
    contract::tree_match(label, tree, expected);

    check::is_true(label + " is balanced at every node", dsa::traversals::is_balanced(tree.root()));

    // The height bound follows from the invariant and is worth checking separately,
    // because it catches a balance that keeps the tree *locally* legal while letting it
    // grow. An AVL tree of n nodes is at most about 1.44 * log2(n + 2) tall; the bound
    // below is that with room to spare.
    if (!tree.empty()) {
        const int bound =
            static_cast<int>(2.0 * std::log2(static_cast<double>(tree.size()) + 1.0)) + 2;
        check::is_true(label + " respects the AVL height bound", tree.height() <= bound);
    }
}

/// Builds a tree from `values` and checks its exact shape in pre-order, which is the only
/// traversal that pins a small tree down uniquely.
void shape_is(const std::string &label, const std::vector<int> &values,
              const std::vector<int> &expected_pre_order, int expected_height) {
    dsa::AvlTree tree;
    for (int value : values) tree.insert(value);

    check::equal(label + " pre-order", dsa::traversals::pre_order(tree.root()),
                 expected_pre_order);
    check::equal(label + " height", tree.height(), expected_height);
}

} // namespace

// The whole shared suite runs first with the stricter match above, then the cases about
// balancing specifically: that it happens at all, that each of the four rotation cases
// produces the right shape, and the measurement that is the whole reason for the item.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up to
// that point.
int main() {
    try {
        contract::run<dsa::AvlTree>("avl", strict_match);

        {
            // The chapter's punchline. The same input as
            // binary-search-tree.test.cpp's sorted-input case, which comes out 1000 tall:
            // identical loop, identical values, one method of difference in the
            // implementation, and the height goes from 1000 to about 10.
            //
            // log2(1000) is just under 10 and an AVL tree is at most about 1.44 times
            // that, so 15 is a real bound rather than a generous one.
            dsa::AvlTree tree;
            for (int i = 1; i <= 1000; ++i) tree.insert(i);

            check::equal("avl: sorted input size", tree.size(), std::size_t{1000});
            check::is_true("avl: sorted input stays short", tree.height() <= 15);
            check::is_true("avl: and balanced", dsa::traversals::is_balanced(tree.root()));

            std::vector<int> expected;
            for (int i = 1; i <= 1000; ++i) expected.push_back(i);
            check::equal("avl: sorted input contents", tree.to_vector(), expected);
        }

        {
            dsa::AvlTree tree;
            for (int i = 1000; i >= 1; --i) tree.insert(i);
            check::is_true("avl: reverse sorted input stays short", tree.height() <= 15);
            check::is_true("avl: and balanced", dsa::traversals::is_balanced(tree.root()));
        }

        {
            // The bound is logarithmic, so ten times the data costs three or four levels.
            // This is also the case that would take a plain BST ten thousand call frames
            // to traverse -- and in C++ that is not an exception, it is the process dying.
            dsa::AvlTree tree;
            for (int i = 0; i < 10000; ++i) tree.insert(i);

            check::equal("avl: ten thousand sorted values", tree.size(), std::size_t{10000});
            check::is_true("avl: ten thousand values stay short", tree.height() <= 20);
            check::is_true("avl: and balanced", dsa::traversals::is_balanced(tree.root()));
        }

        // ---------------- the four rotation cases ----------------
        //
        //     30            20                 10                20
        //     /            /  \                  \              /  \
        //    20     ->   10    30      and        20     ->   10    30
        //    /                                      \
        //  10                                        30
        shape_is("avl: left-left rotates right", {30, 20, 10}, {20, 10, 30}, 2);
        shape_is("avl: right-right rotates left", {10, 20, 30}, {20, 10, 30}, 2);

        //     30           30            20        10           10               20
        //     /            /            /  \         \            \             /  \
        //   10      ->   20      ->   10    30        30    ->     20     ->  10    30
        //     \          /                            /              \
        //     20       10                           20                30
        shape_is("avl: left-right needs two rotations", {30, 10, 20}, {20, 10, 30}, 2);
        shape_is("avl: right-left needs two rotations", {10, 30, 20}, {20, 10, 30}, 2);

        {
            // The thresholds are 1 and -1, not 0. A tree already within the invariant must
            // be left completely alone -- a balance that rotates at a factor of 1 produces
            // a factor of -1 on the other side and oscillates forever, growing no taller
            // and achieving nothing.
            //
            //         20
            //        /  \
            //      10    30      inserting 5 makes the root's factor 1, which is legal
            //      /
            //     5
            shape_is("avl: a balanced tree is not rotated", {20, 10, 30, 5}, {20, 10, 5, 30}, 3);
        }

        {
            // Every rotation case above happens at the root, which hides a real bug: a
            // balance whose return value the recursion ignores works perfectly as long as
            // the rotation is at the top, because insert reassigns the root anyway.
            //
            // Here the rotation is two levels down, so the fix only survives if the parent
            // reassigns its child from what balance returned. That is the "recursion
            // returns the subtree" idea from binary-search-tree.hpp, and this is the case
            // that proves it is actually being used.
            dsa::AvlTree tree;
            for (int value : {50, 25, 75, 10, 30, 60, 90, 5}) tree.insert(value);
            const int root_before = tree.root()->value;

            tree.insert(2);
            tree.insert(1);

            check::equal("avl: a deep rotation does not disturb the root", tree.root()->value,
                         root_before);
            strict_match("avl: after the deep rotation", tree,
                         std::vector<int>({1, 2, 5, 10, 25, 30, 50, 60, 75, 90}));
        }

        // ---------------- balancing during removal ----------------
        {
            // An insert can unbalance one node; a remove can unbalance every node on the
            // path back to the root, so it may rotate at several levels. Both are handled
            // by the same override, because the base class calls balance at every level on
            // the way up in either case.
            //
            //        20                    10
            //       /  \                   / \
            //     10    30       ->       5   20
            //     /
            //    5
            dsa::AvlTree tree;
            for (int value : {20, 10, 30, 5}) tree.insert(value);
            tree.remove(30);

            check::equal("avl: removal rebalanced", tree.height(), 2);
            check::is_true("avl: and the tree is balanced",
                           dsa::traversals::is_balanced(tree.root()));
            strict_match("avl: contents after the rebalancing removal", tree,
                         std::vector<int>({5, 10, 20}));
        }

        {
            // Where removal balancing really gets exercised: build a tall tree from sorted
            // input, then take out every other value, checking the invariant after each.
            // If balance is only reached from insert -- because remove returns early
            // somewhere, or skips the height update on one branch -- this drifts out of
            // balance gradually.
            dsa::AvlTree tree;
            for (int i = 0; i < 1000; ++i) tree.insert(i);

            bool ok = true;
            for (int i = 0; i < 1000; i += 2) {
                if (!tree.remove(i)) ok = false;
                if (!dsa::traversals::is_balanced(tree.root())) ok = false;
            }
            check::is_true("avl: removing half of a large tree stays balanced", ok);
            check::equal("avl: size after removing half", tree.size(), std::size_t{500});
            check::is_true("avl: and it is still short", tree.height() <= 14);

            std::vector<int> expected;
            for (int i = 1; i < 1000; i += 2) expected.push_back(i);
            check::equal("avl: contents after removing half", tree.to_vector(), expected);
        }

        {
            // The endurance case: a tree held at a steady size while ten thousand
            // operations pass through it, which is where a rotation that is *almost* right
            // accumulates. The invariant is checked periodically rather than every step,
            // because is_balanced is O(n^2) as written.
            std::mt19937 rng(20260828);
            std::uniform_int_distribution<int> which(0, 499);
            std::uniform_int_distribution<int> op(0, 1);

            dsa::AvlTree tree;
            std::set<int> model;
            bool agreed = true;

            for (int step = 0; step < 10000 && agreed; ++step) {
                const int value = which(rng);

                if (op(rng) == 0) {
                    if (tree.insert(value) != model.insert(value).second) agreed = false;
                } else {
                    if (tree.remove(value) != (model.erase(value) > 0)) agreed = false;
                }

                if (step % 500 == 0 && !dsa::traversals::is_balanced(tree.root())) agreed = false;
            }

            check::is_true("avl: ten thousand mixed operations stay balanced and correct", agreed);
            check::equal("avl: final size", tree.size(), model.size());
            check::equal("avl: final contents", tree.to_vector(),
                         std::vector<int>(model.begin(), model.end()));
        }
    } catch (const std::logic_error &e) {
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
