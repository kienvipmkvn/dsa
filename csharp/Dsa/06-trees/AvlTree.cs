// AVL Tree (self-balancing)  [structure]
//
// A BinarySearchTree that refuses to get tall.
//
// The problem it solves is set out at the top of BinarySearchTree.cs and is worth
// restating in one line: a plain search tree built from sorted input is a linked list,
// and sorted input is the normal case. An AVL tree fixes that by checking, after every
// change, whether any node's two subtrees have got more than one level apart -- and if
// so, rotating to put them back.
//
// The invariant, and it is checked at every node:
//
//     **|height(left) - height(right)| <= 1**
//
// That number is called the **balance factor**. Enforcing it keeps the height at about
// 1.44 * log2(n) -- roughly 30 for a million nodes, against a worst case of a million
// for the plain BST. Every operation the base class offers becomes O(log n) and stays
// there regardless of what order the data arrives in.
//
// How much of this file is new
// ----------------------------
// Almost none of it, and that is the item. Insert, Remove, Contains, Min, Max, Clear,
// ToArray, the descent, the counting and the height bookkeeping are all inherited
// unchanged. BinarySearchTree already calls
//
//     UpdateHeight(node);
//     return Balance(node);
//
// on the way back up out of every insert and remove -- on exactly the set of nodes
// whose subtree just changed shape -- and defines Balance as "return the node". This
// class overrides that one method. Everything below is Balance and the two rotations
// it needs.
//
// If you find yourself wanting to override Insert or Remove here, stop: something
// belongs in the base class instead, or the base class's recursion is not calling the
// hook where it should.
//
// Rotation
// --------
// A rotation is a local rearrangement of three nodes and up to three subtrees that
// makes one side shorter and the other taller, while preserving the search-tree
// ordering exactly. Right rotation, with x too heavy on the left:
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
// So RotateRight is three assignments:
//
//     x = y.Left;  y.Left = x.Right;  x.Right = y;
//
// then update y's height and then x's -- **in that order**, because x is now above y
// and a parent's height depends on its children's. Getting those two lines the wrong
// way round is the single most common AVL bug, and it is silent: the tree stays a
// correct search tree with wrong heights, so it keeps working while slowly stopping
// being balanced. IsBalanced at every node is what catches it.
//
// The four cases
// --------------
// After an insert or a remove, a node can be out of balance in four ways. Two are
// simple and two are the same two with a preparatory step.
//
//   Left-Left     left is too tall, and its own left is the taller side
//                 -> RotateRight(node)
//
//   Right-Right   right is too tall, and its own right is the taller side
//                 -> RotateLeft(node)
//
//   Left-Right    left is too tall, but its *right* is the taller side
//                 -> node.Left = RotateLeft(node.Left), then RotateRight(node)
//
//   Right-Left    right is too tall, but its *left* is the taller side
//                 -> node.Right = RotateRight(node.Right), then RotateLeft(node)
//
// The two double cases are not a separate idea. A single rotation only helps when the
// heavy grandchild is on the *outside* -- left-left or right-right. When it is on the
// inside, a single rotation moves the problem across rather than fixing it, so the
// first rotation converts the inside case into the outside case and the second one
// then does the real work. Draw a left-right case and rotate it right once; you get a
// right-left case of the same height. That is the whole reason there are four.
//
// Telling the four apart is what the balance factor of the *child* is for, and it is
// the only thing the child's factor is used for.
//
// Insert versus remove
// --------------------
// An insert can unbalance at most one node, and one rotation there fixes the entire
// tree. A remove can unbalance every node on the path back to the root, so it may
// rotate at several levels.
//
// This costs nothing in code, because the base class calls Balance at every level on
// the way up either way -- so the same override handles both without knowing which it
// is in. That is the payoff for putting the hook where it is rather than at the top of
// Insert.
//
// It does mean one extra case exists during removal that cannot happen during
// insertion: a child whose balance factor is exactly 0. Which single rotation you pick
// there does not matter for correctness -- both restore the invariant -- so the `>= 0`
// versus `> 0` choice below is genuinely free, and it is worth knowing that it is free
// rather than wondering.
//
// Time:  Insert / Remove / Contains / Min / Max   O(log n), guaranteed
//        rotations per insert                     at most 1
//        rotations per remove                     at most O(log n)
// Space: O(n) nodes, one extra int each for the cached height. That int is the whole
//        storage cost of the guarantee.
//
// Why the height is cached rather than computed
// ---------------------------------------------
// Balance runs at every node on every insert and remove, and it needs three heights.
// Computing a height means walking the whole subtree, so a computed version would make
// every insert O(n) and defeat the entire purpose. Caching it makes Balance O(1) -- at
// the price of a field that has to be right, maintained by hand, in the base class,
// on every path. That is the trade, and it is why the test suite recomputes every
// height from scratch after every operation and compares.
//
// Alternatives worth knowing exist: red-black trees store one bit per node instead of
// an int and rebalance less aggressively, which makes them faster to modify and taller
// to search. That is what std::map and SortedDictionary actually are. AVL trees are
// the stricter, shorter, more-rotating end of the same idea, and they are the one to
// learn first because the invariant is a sentence rather than five rules.
//
// Porting this to C++
// -------------------
//   * `override` is a keyword there too and is optional -- write it anyway, or a typo
//     in the signature silently defines a new method instead of overriding, and the
//     base class keeps calling its own.
//   * The rotations move raw pointers around and allocate and free nothing, so they
//     are the one part of the C++ tree code with no memory management in it at all.

namespace Dsa.Trees;

/// <summary>
/// A self-balancing binary search tree. Everything is inherited from
/// <see cref="BinarySearchTree"/> except the one hook below.
/// </summary>
public sealed class AvlTree : BinarySearchTree
{
    /// <summary>
    /// Restores the AVL invariant at <paramref name="node"/>, whose children are
    /// already balanced and whose height has already been updated, and returns the node
    /// that should sit in its place.
    /// </summary>
    protected override TreeNode Balance(TreeNode node)
    {
        // TODO: implement. The whole class.
        //
        //   factor = BalanceFactor(node)
        //
        //   if factor > 1:                          left-heavy
        //       if BalanceFactor(node.Left) < 0:    ... and the inside grandchild is
        //           node.Left = RotateLeft(node.Left)   the tall one: left-right
        //       return RotateRight(node)
        //
        //   if factor < -1:                         right-heavy
        //       if BalanceFactor(node.Right) > 0:   ... inside grandchild: right-left
        //           node.Right = RotateRight(node.Right)
        //       return RotateLeft(node)
        //
        //   return node                             already balanced, nothing to do
        //
        // Two things to be careful about.
        //
        // The thresholds are 1 and -1, not 0. A factor of exactly 1 or -1 is *allowed*
        // -- the invariant is "differ by at most one" -- so rotating there is not a
        // stricter tree, it is an infinite oscillation: the rotation produces a factor
        // of -1 or 1 on the other side and the next operation rotates it back.
        //
        // Node.Left and node.Right cannot be null in the branches that dereference
        // them, and it is worth knowing why rather than adding a guard. A factor above
        // 1 means the left subtree is at least two levels taller than the right, so it
        // is at least two levels tall, so it exists. The compiler cannot see that,
        // which is why the nullable annotations will need a `!` or a local -- but the
        // reasoning is what makes writing one honest.
        throw new NotImplementedException();
    }

    /// <summary>
    /// How lopsided <paramref name="node"/> is: positive when the left side is taller,
    /// negative when the right is, zero when they match. Legal values for a balanced
    /// node are -1, 0 and 1.
    /// </summary>
    private static int BalanceFactor(TreeNode node)
    {
        // TODO: implement. HeightOf(node.Left) - HeightOf(node.Right), using the
        // inherited HeightOf so that a null child counts as 0.
        //
        // The sign convention is a free choice and the only requirement is that the
        // whole file agrees with it. Left-minus-right is used here because it makes
        // "positive means left-heavy" and the four cases above read in the order they
        // are written. Flip it and every comparison in Balance flips too.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Rotates <paramref name="y"/> right and returns the node that takes its place.
    /// Requires y.Left to be non-null.
    /// </summary>
    private static TreeNode RotateRight(TreeNode y)
    {
        // TODO: implement. Five lines, and the last two are ordered.
        //
        //   x = y.Left           (non-null by the caller's precondition)
        //   y.Left = x.Right     B changes parent: it was x's right, it becomes y's left
        //   x.Right = y          x rises, y descends
        //   UpdateHeight(y)      y FIRST -- it is now the lower of the two
        //   UpdateHeight(x)      then x, whose height depends on the y you just fixed
        //   return x
        //
        // Update y before x. UpdateHeight reads its children's cached heights, so
        // computing x's height while y's is still stale gives x a wrong answer -- and
        // nothing ever recomputes it, because the walk back up only touches ancestors.
        // The tree stays a correct search tree with wrong heights, which means it keeps
        // returning right answers while quietly losing its balance guarantee. That is
        // the classic AVL bug and the reason AvlTreeTests checks IsBalanced and
        // recomputed heights after every operation rather than only at the end.
        //
        // Nothing is allocated and nothing is freed. A rotation only moves references.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Rotates <paramref name="x"/> left and returns the node that takes its place.
    /// Requires x.Right to be non-null.
    /// </summary>
    private static TreeNode RotateLeft(TreeNode x)
    {
        // TODO: implement. RotateRight with Left and Right swapped throughout. Write it
        // out rather than being clever: the mirror image is easy to read and hard to
        // get subtly wrong, and every attempt to share the two behind a direction flag
        // has been less readable than both.
        //
        // Same ordering rule on the two UpdateHeight calls: the descending node first.
        throw new NotImplementedException();
    }
}
