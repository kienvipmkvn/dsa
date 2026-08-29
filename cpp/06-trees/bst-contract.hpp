// Every behaviour both search trees must share, written once.
//
// binary-search-tree.test.cpp and avl-tree.test.cpp each call contract::run<TheTree>(...)
// and get the whole suite. The two classes here happen to be related by inheritance --
// unlike every previous chapter's pair -- and the template still does not care, which is
// the point worth noticing: it uses the members it uses and would work just as well on
// two unrelated classes.
//
// The `match` callback is the other half. The AVL driver passes one that also asserts
// is_balanced at every node, so every case below -- including the sorted-input case and
// the 2000-step random run -- silently verifies the balance invariant at the operation
// that broke it rather than three cases later. The plain BST driver passes the ordinary
// one, because that tree has no balance invariant to check.
//
// tree_match also re-derives everything the tree caches: the stored size against a
// recount, the stored height at every node against a recomputed one, and the ordering
// rule with proper bounds. All three are caches maintained by hand on the way back up out
// of a recursion, which is the classic place for one branch to be forgotten, and none of
// them are visible from contains() or to_vector().
//
// This suite depends on binary-tree-traversals.hpp, so write that first. Nothing here can
// go green until it does.
//
// Not a catalogue item and never compiled on its own.
#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "../check.hpp"
#include "binary-tree-traversals.hpp"
#include "tree-node.hpp"

namespace contract {

template <typename F>
inline void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

/// Checks the search-tree rule at every node, not just locally: every value in a node's
/// left subtree is below it and every value in its right subtree is above it.
///
/// The bounds are what make this a real check. Comparing each node only with its two
/// children accepts trees that are locally fine and globally wrong -- a 60 hanging off
/// the left spine below a 50 -- and those are exactly the trees a mishandled rotation or
/// a wrong remove produces.
///
/// long long bounds, so that INT_MIN and INT_MAX are legal values rather than artefacts
/// of the check.
inline bool is_ordered(const dsa::TreeNode *node, long long low, long long high) {
    if (node == nullptr) return true;
    if (node->value <= low || node->value >= high) return false;
    return is_ordered(node->left, low, node->value) &&
           is_ordered(node->right, node->value, high);
}

/// Whether every node's cached height matches a height recomputed from scratch.
inline bool stored_heights_agree(const dsa::TreeNode *node) {
    if (node == nullptr) return true;
    if (node->height != dsa::traversals::height(node)) return false;
    return stored_heights_agree(node->left) && stored_heights_agree(node->right);
}

/// Checks the tree holds exactly `expected` -- given sorted -- and that everything it
/// caches still agrees with the tree it actually has.
template <typename TreeT>
inline void tree_match(const std::string &label, TreeT &tree, const std::vector<int> &expected) {
    check::equal(label + " size", tree.size(), expected.size());
    check::equal(label + " empty", tree.empty(), expected.empty());

    // In-order traversal of a search tree is sorted order. That is the definition
    // restated, and it is the single most useful assertion in the file.
    check::equal(label + " to_vector", tree.to_vector(), expected);

    bool ok = true;
    for (int value : expected) {
        if (!tree.contains(value)) ok = false;
    }
    check::is_true(label + " contains everything", ok);

    if (expected.empty()) {
        throws_out_of_range(label + " min on empty", [&tree]() { tree.min(); });
        throws_out_of_range(label + " max on empty", [&tree]() { tree.max(); });
        check::is_true(label + " root is null", tree.root() == nullptr);
    } else {
        check::equal(label + " min", tree.min(), expected.front());
        check::equal(label + " max", tree.max(), expected.back());
    }

    check::is_true(label + " ordering rule holds at every node",
                   is_ordered(tree.root(), -4000000000LL, 4000000000LL));
    check::equal(label + " size agrees with a recount", tree.size(),
                 dsa::traversals::count_nodes(tree.root()));
    check::is_true(label + " stored heights agree with recomputed ones",
                   stored_heights_agree(tree.root()));
    check::equal(label + " height agrees with a recomputed one", tree.height(),
                 dsa::traversals::height(tree.root()));
}

template <typename TreeT>
inline void fill(TreeT &tree, const std::vector<int> &values) {
    for (int value : values) tree.insert(value);
}

inline std::vector<int> sorted(std::vector<int> values) {
    std::sort(values.begin(), values.end());
    return values;
}

/// The shared suite. `match(label, tree, expected)` is how each case checks the tree --
/// pass contract::tree_match for a plain search tree, or something stricter.
template <typename TreeT, typename MatchFn>
inline void run(const std::string &prefix, MatchFn match) {
    const std::string p = prefix + ": ";

    // ---------------- empty tree ----------------
    {
        TreeT tree;
        match(p + "fresh", tree, {});
        check::is_true(p + "fresh contains", !tree.contains(1));
        check::equal(p + "fresh height", tree.height(), 0);
    }

    {
        TreeT tree;
        throws_out_of_range(p + "min on empty", [&tree]() { tree.min(); });
        throws_out_of_range(p + "max on empty", [&tree]() { tree.max(); });
        check::is_true(p + "remove on empty is false", !tree.remove(1));
    }

    // ---------------- insert ----------------
    {
        TreeT tree;
        check::is_true(p + "insert 50", tree.insert(50));
        match(p + "one value", tree, {50});
        check::is_true(p + "insert 30", tree.insert(30));
        match(p + "two values", tree, {30, 50});
        check::is_true(p + "insert 70", tree.insert(70));
        match(p + "three values", tree, {30, 50, 70});

        fill(tree, {20, 40, 60, 80});
        match(p + "seven values", tree, {20, 30, 40, 50, 60, 70, 80});
    }

    {
        // A search tree here holds a set, not a bag. insert reports false, the size does
        // not move, and -- less obviously -- no node is created anywhere, which the
        // recount inside tree_match is what confirms.
        TreeT tree;
        fill(tree, {50, 30, 70});
        check::is_true(p + "duplicate 50", !tree.insert(50));
        check::is_true(p + "duplicate 30", !tree.insert(30));
        check::is_true(p + "duplicate 70", !tree.insert(70));
        match(p + "after duplicates", tree, {30, 50, 70});
    }

    {
        // Terrible for the plain BST, fine for the AVL, and both must hold the same
        // contents. The height difference is measured in the two per-implementation
        // files; here the point is only that neither loses anything.
        TreeT tree;
        std::vector<int> expected;
        for (int i = 1; i <= 50; ++i) {
            tree.insert(i);
            expected.push_back(i);
        }
        match(p + "fifty sorted values", tree, expected);
    }

    {
        TreeT tree;
        std::vector<int> expected;
        for (int i = 50; i >= 1; --i) tree.insert(i);
        for (int i = 1; i <= 50; ++i) expected.push_back(i);
        match(p + "fifty reverse-sorted values", tree, expected);
    }

    {
        // Nothing may use 0 or INT_MIN as a sentinel for "no value". The ordering check
        // uses long long bounds precisely so these are legal values here.
        TreeT tree;
        fill(tree, {0, -5, -2147483647 - 1, 2147483647, 5});
        match(p + "extreme values", tree, {-2147483647 - 1, -5, 0, 5, 2147483647});
        check::equal(p + "extreme min", tree.min(), -2147483647 - 1);
        check::equal(p + "extreme max", tree.max(), 2147483647);
    }

    // ---------------- contains ----------------
    {
        TreeT tree;
        fill(tree, {50, 30, 70, 20, 40, 60, 80});

        bool ok = true;
        for (int value : {20, 30, 40, 50, 60, 70, 80}) {
            if (!tree.contains(value)) ok = false;
        }
        for (int value : {10, 25, 45, 55, 75, 90}) {
            if (tree.contains(value)) ok = false;
        }
        check::is_true(p + "contains finds what is there and not what is not", ok);
    }

    {
        // A descent that creates the node it was looking for is a real mistake, and easy
        // to make when contains and insert share a walk.
        TreeT tree;
        fill(tree, {50, 30, 70});
        tree.contains(10);
        tree.contains(50);
        tree.contains(99);
        match(p + "contains changes nothing", tree, {30, 50, 70});
    }

    // ---------------- remove: the three cases ----------------
    {
        TreeT tree;
        fill(tree, {50, 30, 70, 20, 40});
        check::is_true(p + "remove a leaf", tree.remove(20));
        match(p + "after removing a leaf", tree, {30, 40, 50, 70});
        check::is_true(p + "remove another leaf", tree.remove(40));
        match(p + "after removing another", tree, {30, 50, 70});
    }

    {
        // 30 has only a left child. The child is promoted into the gap, and it is already
        // on the correct side of 50 -- which is why the one-child case is a single return
        // rather than a rearrangement.
        TreeT tree;
        fill(tree, {50, 30, 70, 20});
        check::is_true(p + "remove a node with one child", tree.remove(30));
        match(p + "after the one-child removal", tree, {20, 50, 70});
    }

    {
        // The hard case. Neither child can take 30's place, so the in-order successor's
        // value is copied in and the successor removed from the right subtree instead.
        TreeT tree;
        fill(tree, {50, 30, 70, 20, 40, 60, 80});
        check::is_true(p + "remove a node with two children", tree.remove(30));
        match(p + "after the two-child removal", tree, {20, 40, 50, 60, 70, 80});
        check::is_true(p + "the removed value is gone", !tree.contains(30));

        // 40, the promoted successor, must appear exactly once. A remove that copies the
        // value but forgets to delete the successor leaves two, which to_vector shows and
        // contains does not.
        const std::vector<int> contents = tree.to_vector();
        check::equal(p + "the successor appears once",
                     static_cast<std::size_t>(std::count(contents.begin(), contents.end(), 40)),
                     std::size_t{1});
    }

    {
        // Every case above removes something below the root, which hides a real bug: the
        // root's own reassignment happens in remove() rather than inside the recursion.
        // All three cases, from the root.
        TreeT single;
        single.insert(50);
        check::is_true(p + "remove the only node", single.remove(50));
        match(p + "after removing the only node", single, {});

        TreeT one_child;
        fill(one_child, {50, 30});
        check::is_true(p + "remove a root with one child", one_child.remove(50));
        match(p + "after removing that root", one_child, {30});

        TreeT two_children;
        fill(two_children, {50, 30, 70, 20, 40, 60, 80});
        check::is_true(p + "remove a root with two children", two_children.remove(50));
        match(p + "after removing that root", two_children, {20, 30, 40, 60, 70, 80});
    }

    {
        TreeT tree;
        fill(tree, {50, 30, 70});
        check::is_true(p + "remove an absent value", !tree.remove(10));
        check::is_true(p + "remove another absent value", !tree.remove(99));
        match(p + "unchanged by failed removals", tree, {30, 50, 70});

        check::is_true(p + "remove 30", tree.remove(30));
        check::is_true(p + "remove 30 again is false", !tree.remove(30));
        match(p + "after the double removal", tree, {50, 70});
    }

    {
        // Every node removed in a different structural situation, with the whole tree
        // re-verified after each. This is where a remove that returns the wrong subtree
        // shows up -- the tree stays a valid search tree but silently loses a branch, so
        // only the contents comparison catches it.
        const std::vector<int> values = {50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45};
        TreeT tree;
        fill(tree, values);

        std::vector<int> remaining = sorted(values);
        bool ok = true;
        for (int value : values) {
            if (!tree.remove(value)) ok = false;
            remaining.erase(std::find(remaining.begin(), remaining.end(), value));
            if (tree.to_vector() != remaining) ok = false;
            if (!is_ordered(tree.root(), -4000000000LL, 4000000000LL)) ok = false;
            if (!stored_heights_agree(tree.root())) ok = false;
        }
        check::is_true(p + "removing everything one at a time", ok);
        match(p + "empty after removing everything", tree, {});
    }

    {
        TreeT tree;
        fill(tree, {50, 30, 70});
        tree.remove(50);
        tree.remove(30);
        tree.remove(70);
        match(p + "emptied by removal", tree, {});

        check::is_true(p + "insert after emptying", tree.insert(10));
        match(p + "refilled", tree, {10});
        fill(tree, {20, 5});
        match(p + "refilled further", tree, {5, 10, 20});
    }

    // ---------------- min, max, clear ----------------
    {
        TreeT tree;
        std::vector<int> model;
        bool ok = true;

        for (int value : {50, 30, 70, 20, 90, 10, 60}) {
            tree.insert(value);
            model.push_back(value);
            if (tree.min() != *std::min_element(model.begin(), model.end())) ok = false;
            if (tree.max() != *std::max_element(model.begin(), model.end())) ok = false;
        }
        check::is_true(p + "min and max track the contents", ok);

        tree.remove(10);
        check::equal(p + "min after removing the smallest", tree.min(), 20);
        tree.remove(90);
        check::equal(p + "max after removing the largest", tree.max(), 70);
    }

    {
        TreeT tree;
        fill(tree, {50, 30, 70, 20, 40});
        tree.clear();
        match(p + "cleared", tree, {});
        check::is_true(p + "cleared contains", !tree.contains(30));
        check::is_true(p + "cleared remove", !tree.remove(30));

        fill(tree, {1, 2});
        match(p + "reused after clear", tree, {1, 2});
    }

    {
        TreeT tree;
        tree.clear();
        match(p + "clear on empty", tree, {});
    }

    // ---------------- volume ----------------
    {
        std::mt19937 rng(20260828);
        std::vector<int> values;
        for (int i = 0; i < 1000; ++i) values.push_back(i);
        std::shuffle(values.begin(), values.end(), rng);

        TreeT tree;
        bool ok = true;
        for (int value : values) {
            if (!tree.insert(value)) ok = false;
        }
        check::is_true(p + "a thousand shuffled values all inserted", ok);
        match(p + "a thousand shuffled values", tree, sorted(values));
    }

    // ---------------- mixed traffic ----------------
    {
        // The most useful case in the file: 2000 pseudo-random operations against a
        // std::set in lockstep, with the full structural audit run periodically -- and,
        // through the AVL driver's stricter match, the balance invariant too.
        //
        // The value range is deliberately narrow (0..99) so that inserts of values
        // already present, and removes of values absent, are constant rather than rare.
        // That is the traffic that exposes a size maintained on the wrong branch.
        std::mt19937 rng(20260828);
        std::uniform_int_distribution<int> op(0, 4);
        std::uniform_int_distribution<int> val(0, 99);

        TreeT tree;
        std::set<int> model;
        bool agreed = true;

        for (int step = 0; step < 2000 && agreed; ++step) {
            const int value = val(rng);

            if (op(rng) < 3) {
                if (tree.insert(value) != model.insert(value).second) agreed = false;
            } else {
                if (tree.remove(value) != (model.erase(value) > 0)) agreed = false;
            }

            if (tree.size() != model.size()) agreed = false;
            if (tree.contains(value) != (model.count(value) > 0)) agreed = false;

            if (step % 20 == 0) {
                if (!is_ordered(tree.root(), -4000000000LL, 4000000000LL)) agreed = false;
                if (!stored_heights_agree(tree.root())) agreed = false;
            }
        }

        check::is_true(p + "mixed traffic agrees with std::set", agreed);
        match(p + "final state after mixed traffic", tree,
              std::vector<int>(model.begin(), model.end()));
    }
}

} // namespace contract
