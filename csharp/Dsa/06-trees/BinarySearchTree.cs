// Binary Search Tree  [structure]
//
// A TreeNode on its own promises nothing. A binary search tree adds one rule, and
// every useful thing in this file falls out of it:
//
//     **Everything in a node's left subtree is smaller than it. Everything in its
//     right subtree is larger.** At every node, not just the root.
//
//                    50            Looking for 40:
//                  /    \            40 < 50, go left.   one comparison
//                30      70          40 > 30, go right.  two
//               /  \    /  \         found.              three
//             20    40 60    80
//
// Three comparisons to find one of seven values. The array would have taken up to
// seven, the linked list the same, the hash table one. What a search tree buys over a
// hash table is the thing the hash table threw away: **order**. Min, Max, "the values
// between 30 and 60", and in-order traversal giving sorted output are all free here
// and all impossible there. That is the trade, and it is why both structures exist.
//
// Every operation is the same descent
// -----------------------------------
// Contains, Insert, Min, Max and the first half of Remove are one loop: compare, go
// left or right, repeat until you find it or fall off the bottom. The cost is the
// number of levels, not the number of nodes.
//
// Which is where the whole thing goes wrong, and why AvlTree exists
// -----------------------------------------------------------------
// Nothing above says the tree is short. Insert 1, 2, 3, 4, 5 in that order and every
// value is larger than everything before it, so every one goes right:
//
//     1
//      \                A linked list. Contains is O(n). The tree has not broken any
//       2               rule -- it is a perfectly valid search tree -- it has just
//        \              stopped being any use, and it did so on the most ordinary
//         3             input imaginable: data that arrived in order.
//          \
//           4
//
// This is not an edge case. Sorted input is the *normal* case -- timestamps, ids,
// anything read out of a database with an ORDER BY -- so a plain BST fails in exactly
// the situation you are most likely to be in. AvlTree fixes it by overriding one
// method of this class, and the measurement is in the suite: a thousand sorted inserts
// give this class a height of 1000 and AvlTree a height of 10.
//
// Why this chapter has a base class and chapters 3, 4 and 5 had interfaces
// -----------------------------------------------------------------------
// Because there is a real algorithm to share, and much more of it than chapter 2 had.
// ListBase shared insert-at-index and left four steps abstract; here AvlTree shares
// *everything* -- Insert, Remove, Contains, Min, Max, the descent, the counting, the
// height bookkeeping -- and differs in one method that this class defines as doing
// nothing:
//
//     protected virtual TreeNode Balance(TreeNode node) => node;
//
// Read that line again. It is the entire difference between an O(n) structure and an
// O(log n) one. AvlTree.cs is about forty lines and inherits everything else.
//
// The recursion returns the subtree
// ---------------------------------
// InsertInto and RemoveFrom below take a subtree and return the subtree *as it should
// now be*, and the caller reassigns:
//
//     node.Left = InsertInto(node.Left, value);
//
// That looks redundant when nothing changed -- most of the time it assigns node.Left
// back to itself -- and it is what makes the whole design work. The parent never has
// to know whether its child was replaced, whether a rotation moved a different node
// into that position, or whether the subtree became null. It just takes whatever comes
// back. Without it, every method needs a parent pointer and an "am I a left child or a
// right child?" question at every step, and AvlTree's rotations become unwritable.
//
// It is the single most important idea in this file. If the rest feels fiddly, it is
// probably because this has not clicked yet.
//
// Remove, and the three cases
// ---------------------------
// Removing is the only genuinely hard operation, because the removed node's children
// have to go somewhere and the ordering rule has to survive it.
//
//   No children      Return null. The parent's reassignment does the rest.
//   One child        Return that child. It slots straight into the gap, and everything
//                    in it is already on the correct side of the grandparent.
//   Two children     Neither child can take the place: promoting the left child makes
//                    the right child's subtree unreachable, and vice versa. So do not
//                    move any node. **Copy the value** of the in-order successor -- the
//                    smallest value in the right subtree -- into this node, then delete
//                    that successor from the right subtree instead.
//
// The successor is the right answer specifically because it is larger than everything
// on the left and smaller than everything else on the right, which is exactly the
// property the slot requires. And it always has at most one child (it is the leftmost
// node of its subtree, so it has no left child), so the recursive delete of it lands
// in one of the two easy cases and cannot go around again.
//
// Time:  Contains / Insert / Remove / Min / Max   O(h)
//        ToArray / Clear                          O(n)
//        Count / IsEmpty / Height                 O(1)
// Space: O(n) nodes, plus O(h) call frames during any recursive operation.
//
// h is the height, and the whole chapter is an argument about h. For this class h can
// be anything from log2(n) to n, and which one you get depends entirely on the order
// the values arrived in. For AvlTree it is always about 1.44 * log2(n).
//
// Porting this to C++
// -------------------
//   * Remove has to `delete` the node it drops, and it must read whatever it needs
//     from that node first. Reading a field after the delete is undefined behaviour
//     that usually appears to work.
//   * The destructor frees the tree in post-order, for the reason spelled out in
//     BinaryTreeTraversals: children before parent, or you are following pointers into
//     freed memory.
//   * `protected virtual TreeNode Balance(...)` needs `virtual` written explicitly --
//     C++ methods are non-virtual by default, the opposite of C# -- and the class needs
//     a virtual destructor, or deleting an AvlTree through a BinarySearchTree pointer
//     runs the wrong one.

namespace Dsa.Trees;

/// <summary>
/// A binary search tree of ints, with no duplicates.
///
/// <para>
/// Not sealed, unlike almost everything else in this repo: AvlTree extends it and
/// overrides exactly one method. That method is Balance, and its implementation here
/// -- returning the node untouched -- is what makes this class the unbalanced one.
/// </para>
/// </summary>
public class BinarySearchTree
{
    /// <summary>
    /// The root, or null for an empty tree. Protected so AvlTree can reach it, and
    /// exposed read-only through <see cref="Root"/> so the traversals can.
    /// </summary>
    protected TreeNode? RootNode;

    private int _count;

    /// <summary>How many values are in the tree.</summary>
    public int Count => _count;

    public bool IsEmpty => _count == 0;

    /// <summary>
    /// The root node, for BinaryTreeTraversals to walk. Handing out the internal nodes
    /// is not something a production API should do -- a caller could reassign Left and
    /// silently corrupt the tree -- and it is done here because the traversals are a
    /// catalogue item in their own right and have to be given something to traverse.
    /// </summary>
    public TreeNode? Root => RootNode;

    /// <summary>
    /// The number of levels in the tree. O(1), read from the cached height on the
    /// root, rather than O(n) like BinaryTreeTraversals.Height -- and the suite checks
    /// the two agree after every operation.
    /// </summary>
    public int Height => HeightOf(RootNode);

    /// <summary>
    /// Adds <paramref name="value"/>. Returns false if it was already present, in which
    /// case the tree is unchanged.
    ///
    /// <para>
    /// Written out, not stubbed: it is the counting wrapper around the recursion below.
    /// Note the trick it uses to answer "was it new?" -- the recursion increments
    /// _count when it creates a node, so comparing the count before and after says
    /// whether anything was created. That avoids either an extra Contains walk or a
    /// mutable flag threaded through the recursion.
    /// </para>
    /// </summary>
    public bool Insert(int value)
    {
        int before = _count;
        RootNode = InsertInto(RootNode, value);
        return _count != before;
    }

    /// <summary>
    /// Removes <paramref name="value"/>. Returns whether it was there.
    /// </summary>
    public bool Remove(int value)
    {
        int before = _count;
        RootNode = RemoveFrom(RootNode, value);
        return _count != before;
    }

    /// <summary>Whether <paramref name="value"/> is in the tree. O(h).</summary>
    public bool Contains(int value)
    {
        // TODO: implement. A loop, not a recursion -- there is nothing to do on the way
        // back up, so recursing here only costs stack frames.
        //
        //   start at RootNode
        //   while the node is not null:
        //       if value == node.Value, return true
        //       go left if value < node.Value, right otherwise
        //   return false
        //
        // Three comparisons written as two: `<`, then `>`, then equal by elimination.
        // Fewer branches and it reads better.
        //
        // Notice the shape against chapter 12's binary search. Same halving, same
        // O(log n), and the difference is that binary search halves an array by
        // computing an index and this halves a tree by following a pointer -- which is
        // what lets the tree stay sorted through an insert in O(log n) where the array
        // needs O(n) to shift everything along.
        throw new NotImplementedException();
    }

    /// <summary>The smallest value. Throws when the tree is empty. O(h).</summary>
    public int Min()
    {
        // TODO: implement. Throw InvalidOperationException when empty -- asking an
        // empty tree for its minimum is a state problem, not a bad argument, and it is
        // the same call that stacks and queues make.
        //
        // Otherwise walk Left from the root until Left is null, and return that node's
        // value. There is nothing to compare: the ordering rule already guarantees that
        // the leftmost node is the smallest, which is one of the payoffs for
        // maintaining the rule on every insert.
        throw new NotImplementedException();
    }

    /// <summary>The largest value. Throws when the tree is empty. O(h).</summary>
    public int Max()
    {
        // TODO: implement. Min, mirrored.
        throw new NotImplementedException();
    }

    /// <summary>Drops every value.</summary>
    public void Clear()
    {
        // TODO: implement. RootNode = null and _count = 0.
        //
        // Two lines, and the C++ version is a post-order walk with a delete at every
        // node, because nothing there is going to free them for you. Worth opening the
        // two files side by side here, as at HashTableChaining.Clear -- these are the
        // two places in the repo where the difference is starkest.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The values in ascending order. O(n).
    ///
    /// <para>
    /// Written out: it is an in-order traversal, and BinaryTreeTraversals already owns
    /// that. The fact that this is a one-line delegation returning *sorted* output is
    /// the headline property of the structure -- see the InOrder guidance.
    /// </para>
    /// </summary>
    public int[] ToArray() => BinaryTreeTraversals.InOrder(RootNode);

    /// <summary>
    /// The hook. Given a node whose children are already correct and whose height has
    /// already been updated, return the node that should sit in its place.
    ///
    /// <para>
    /// Here it returns the node untouched, which is what makes this class the
    /// unbalanced binary search tree. AvlTree overrides it to rotate, and inherits
    /// literally everything else. Written out rather than stubbed because a hook whose
    /// entire content is "do nothing" is not an exercise -- but it is the most
    /// important line in the chapter, so read it before writing anything below.
    /// </para>
    /// </summary>
    protected virtual TreeNode Balance(TreeNode node) => node;

    /// <summary>
    /// The height of a possibly-null subtree. Null is 0, which is what makes a leaf's
    /// height 1 and removes a special case from every calculation in AvlTree.
    /// </summary>
    protected static int HeightOf(TreeNode? node) => node?.Height ?? 0;

    /// <summary>
    /// Recomputes <paramref name="node"/>'s cached height from its children's. Must be
    /// called on every node whose children may have changed, on the way back up.
    /// </summary>
    protected static void UpdateHeight(TreeNode node) =>
        node.Height = 1 + Math.Max(HeightOf(node.Left), HeightOf(node.Right));

    /// <summary>
    /// Inserts into a subtree and returns what that subtree should now be.
    /// </summary>
    private TreeNode InsertInto(TreeNode? node, int value)
    {
        // TODO: implement. The recursion the whole file is built on.
        //
        //   if node is null:                the value belongs right here
        //       increment _count
        //       return new TreeNode(value)
        //   if value < node.Value:          node.Left = InsertInto(node.Left, value)
        //   else if value > node.Value:     node.Right = InsertInto(node.Right, value)
        //   else:                           it is already here. return node immediately
        //                                   -- no count change, no height change, and
        //                                   crucially no Balance call, because nothing
        //                                   about the tree has changed.
        //
        //   UpdateHeight(node)
        //   return Balance(node)
        //
        // Those last two lines are the ones AvlTree depends on. They run on every node
        // on the path back up to the root -- which is exactly the set of nodes whose
        // subtree just changed shape -- so by the time the recursion returns to Insert,
        // every affected height is right and every affected node has been offered to
        // Balance. Leave either line out and the plain BST still passes every test in
        // its own suite while AvlTree fails all of its.
        //
        // The duplicate case returning early, before UpdateHeight and Balance, is not
        // an optimisation. Falling through would call Balance on a node whose subtree
        // did not change, which is harmless here and is a real bug once rotations exist.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Removes from a subtree and returns what that subtree should now be -- which may
    /// be null, and may be a different node than the one passed in.
    /// </summary>
    private TreeNode? RemoveFrom(TreeNode? node, int value)
    {
        // TODO: implement. The hard one. Read the three cases at the top of the file
        // first; this is those cases written down.
        //
        //   if node is null:              the value is not here. return null.
        //   if value < node.Value:        node.Left = RemoveFrom(node.Left, value)
        //   else if value > node.Value:   node.Right = RemoveFrom(node.Right, value)
        //   else:                         this is the node to remove:
        //
        //       decrement _count exactly once, here -- not in the two-children branch,
        //       which recurses into RemoveFrom again and would count that removal too.
        //       This is the easiest way to get Count wrong in the whole chapter.
        //
        //       no left child:    return node.Right   (null if it has none either)
        //       no right child:   return node.Left
        //       both children:    find the in-order successor -- walk node.Right, then
        //                         Left as far as it goes. Copy its Value into
        //                         node.Value. Then
        //                             node.Right = RemoveFrom(node.Right, thatValue)
        //                         and let it fall through to the height/balance lines
        //                         below. Since the successor is being deleted rather
        //                         than inserted, put the count back up by one before
        //                         that recursive call, or decrement only in the two
        //                         leaf-ish branches -- either works, but pick one and
        //                         be able to say why.
        //
        //   UpdateHeight(node)
        //   return Balance(node)
        //
        // Two things people get wrong here, both silent:
        //
        //   * Returning early from the one-child branches without falling through to
        //     the height update. The node being returned is fine, but its *ancestors*
        //     still need their heights recomputed -- and they do get it, because the
        //     UpdateHeight on the way back up happens in the ancestor's frame, not this
        //     one. So this is actually safe. What is not safe is returning early from
        //     the *recursive* branches.
        //   * Copying the successor's value but forgetting to delete the successor, or
        //     deleting from node.Left instead of node.Right. The first leaves a
        //     duplicate; the second removes an unrelated value. Both leave a tree that
        //     is still a valid search tree, so only a contents comparison catches them
        //     -- which is why the suite compares ToArray against a sorted model after
        //     every single removal.
        throw new NotImplementedException();
    }
}
