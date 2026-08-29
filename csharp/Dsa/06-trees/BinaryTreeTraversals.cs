// Binary Tree Traversals (pre/in/post/level)  [algorithm]
//
// An array has one obvious order and a linked list has one obvious order. A tree has
// none: from a node there are two ways down, and nothing says which to take first. So
// "visit every node" is not one algorithm, it is four -- and they are genuinely
// different, not four spellings of the same walk.
//
// Three of them differ only in *when the node itself is visited* relative to its two
// subtrees. That is the whole distinction, and it is worth staring at until it is
// boring:
//
//                    50               Pre-order    50 30 20 40 70 60 80
//                  /    \             In-order     20 30 40 50 60 70 80
//                30      70           Post-order   20 40 30 60 80 70 50
//               /  \    /  \          Level-order  50 30 70 20 40 60 80
//             20    40 60    80
//
//   Pre-order    node, then left, then right.   "me first"
//   In-order     left, then node, then right.   "everything smaller, then me"
//   Post-order   left, then right, then node.   "children first"
//
// And what each one is actually for
// ---------------------------------
//   Pre-order    Copying or serialising a tree. The root arrives before anything that
//                depends on it, so a reader can rebuild the structure as it goes --
//                which is exactly why a pre-order dump is enough to reconstruct a BST
//                and an in-order dump is not.
//   In-order     **On a binary search tree, this is sorted order.** That is not a
//                coincidence or a nice property; it is the definition of a search tree
//                restated. If in-order does not come out sorted, either the traversal
//                is wrong or the tree is not a search tree, and BinarySearchTreeTests
//                leans on that constantly.
//   Post-order   Deleting or evaluating. Children are finished before the parent needs
//                them. In C++ this is not a preference -- freeing a node before its
//                children leaves you holding pointers into freed memory, so the
//                destructor in the C++ file *is* a post-order traversal.
//   Level-order  Row by row, top to bottom. The odd one out: it is not a recursion at
//                all, and it needs a queue.
//
// Recursion, and the stack you did not notice you were using
// ----------------------------------------------------------
// The first three are three lines each because the shape of the problem matches the
// shape of a recursive call: "visit a tree" is "visit a smaller tree, do something,
// visit another smaller tree". Nothing else in this repo has fitted recursion so well.
//
// But the recursion is not free. Each call keeps a frame on the call stack, and the
// stack is as deep as the tree is tall. A balanced tree of a million nodes is twenty
// frames deep and completely fine; a *degenerate* tree of a million nodes -- which is
// exactly what a plain BST built from sorted input produces -- is a million frames
// deep and overflows the stack. That is not a hypothetical; it is the single most
// common way a tree program dies in production, and it is why AvlTree exists.
//
// InOrderIterative is here to make that concrete. It does the same walk with an
// explicit Stack<TreeNode> instead of the call stack, and comparing the two is the
// clearest demonstration in the repo that recursion *is* a stack -- one you did not
// have to declare. Same output, same order, same complexity; one of them can be given
// a bigger stack and the other cannot.
//
// Level-order is the one that is not a recursion
// ----------------------------------------------
// Try to write it recursively and you will find there is nothing to recurse on: the
// next node to visit after 30 is 70, which is not inside 30's subtree at all. What you
// need is a to-do list that hands things back in the order they were added -- and that
// is chapter 4's queue, arriving with a job.
//
//     enqueue the root
//     while the queue is not empty:
//         take the front node, visit it
//         enqueue its left child, then its right child
//
// Swap that queue for a stack and you get a depth-first traversal instead, which is
// worth trying once: the difference between breadth-first and depth-first search --
// the whole of chapter 14 -- is which of chapter 3 and chapter 4 you reach for. Two
// algorithms with a reputation for being different are one algorithm with a different
// container in it.
//
// Time:  every traversal   O(n) -- each node is visited exactly once
// Space: Pre/In/Post       O(h) call frames, where h is the height. O(log n) for a
//                          balanced tree, O(n) for a degenerate one.
//        Level-order       O(w), where w is the widest level -- which for a full tree
//                          is n/2. Level-order uses *more* memory than the recursive
//                          ones on a balanced tree, which surprises people.
//
// A note on the BCL containers used below
// ---------------------------------------
// LevelOrder uses Queue&lt;TreeNode&gt; and InOrderIterative uses Stack&lt;TreeNode&gt;
// from the BCL, rather than this repo's LinkedQueue and ArrayStack. Not because those
// are wrong -- they are the same structures -- but because they hold ints and these
// need to hold nodes. Making them generic is a worthwhile exercise and is not this
// chapter's exercise. The point stands either way: a level-order traversal is a queue
// and an iterative in-order is a stack.

namespace Dsa.Trees;

/// <summary>
/// The four ways to visit every node of a binary tree, plus the handful of recursions
/// that everything else in the chapter measures itself with.
///
/// <para>
/// A static class because none of this is state. A traversal belongs to no tree -- it
/// takes a root and returns an array, and it works just as well on a subtree, which is
/// what makes the recursion possible in the first place.
/// </para>
/// </summary>
public static class BinaryTreeTraversals
{
    /// <summary>
    /// Node, then left subtree, then right subtree.
    /// </summary>
    public static int[] PreOrder(TreeNode? root)
    {
        // TODO: implement. The public method allocates a List<int> and calls a private
        // recursive helper that appends into it; the helper is where the actual
        // traversal lives.
        //
        // That split is the shape all three recursive traversals share and is worth
        // getting right once: the recursion needs somewhere to accumulate, the caller
        // wants an array, and a method that allocated a new array per node would be
        // O(n^2). One list, passed down, appended to, converted at the end.
        //
        // The helper is three lines and a guard:
        //   if (node is null) return;
        //   add node.Value
        //   recurse left, recurse right
        //
        // The null guard at the top is the base case, and putting it there -- rather
        // than checking each child before recursing -- is what makes the other two
        // traversals a reordering of three lines instead of a rewrite.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Left subtree, then node, then right subtree. <b>On a search tree this is sorted
    /// order</b>, which most of the rest of the chapter depends on.
    /// </summary>
    public static int[] InOrder(TreeNode? root)
    {
        // TODO: implement. PreOrder with the "add node.Value" line moved between the
        // two recursive calls. Genuinely that and nothing else.
        //
        // If yours does not come out sorted when given a BinarySearchTree's Root, the
        // bug is one of two things and they are easy to tell apart: a traversal fault
        // gives an order that is wrong everywhere, and a tree fault gives an order that
        // is sorted except in one place.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Left subtree, then right subtree, then node.
    /// </summary>
    public static int[] PostOrder(TreeNode? root)
    {
        // TODO: implement. PreOrder with "add node.Value" moved to the end.
        //
        // Note what this order guarantees: every descendant of a node appears before
        // that node. That is why it is the order you free a tree in, the order you
        // evaluate an expression tree in, and the order you compute any "summarise my
        // children" property in.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Row by row, top to bottom, left to right within each row. Breadth-first.
    /// </summary>
    public static int[] LevelOrder(TreeNode? root)
    {
        // TODO: implement. Not a recursion -- a queue.
        //
        //   if root is null, return an empty array
        //   queue = new Queue<TreeNode>(); enqueue root
        //   while the queue is not empty:
        //       node = dequeue
        //       add node.Value to the result
        //       if node.Left is not null, enqueue it
        //       if node.Right is not null, enqueue it
        //
        // Enqueue left before right, or the rows come out mirrored.
        //
        // Only non-null children go in the queue. The alternative -- enqueueing nulls
        // and skipping them on the way out -- also works and is what you want if you
        // ever need to know the *shape* of the tree rather than just its contents,
        // because the nulls mark the gaps. Not needed here.
        //
        // Convince yourself the queue is doing the work: nothing in this method knows
        // anything about levels, yet the output comes out level by level. That falls
        // out of FIFO alone -- everything at depth d is enqueued before anything at
        // depth d+1, so everything at depth d comes out first.
        throw new NotImplementedException();
    }

    /// <summary>
    /// In-order, written with an explicit stack instead of recursion. Same output as
    /// <see cref="InOrder"/>, always.
    /// </summary>
    public static int[] InOrderIterative(TreeNode? root)
    {
        // TODO: implement. The one that repays being written slowly.
        //
        //   stack = new Stack<TreeNode>(); current = root
        //   while current is not null OR the stack is not empty:
        //       while current is not null:          push everything down the left edge
        //           push current; current = current.Left
        //       current = pop
        //       add current.Value                   the leftmost unvisited node
        //       current = current.Right             now do its right subtree
        //
        // The outer condition has to be an OR. `current` being null means "no more to
        // descend into"; the stack being non-empty means "there is still work waiting
        // above me". Either alone terminates the loop too early, and testing only the
        // stack drops the very first descent.
        //
        // What to notice when it works: this is not a different algorithm from InOrder.
        // It is InOrder with the call stack written out by hand. The pushes are the
        // recursive calls, the pop is the return, and the line after the pop is the
        // line after the recursive call. Every recursion can be turned into this
        // mechanically, and the reason to bother is that a Stack<T> lives on the heap
        // and can be as deep as memory allows -- so this version survives the
        // thousand-node degenerate tree that makes the recursive one overflow.
        //
        // InOrderIterativeMatchesTheRecursiveVersion checks the two agree on a few
        // hundred random trees, which is a much better test than any single example.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The number of levels in the tree. An empty tree is 0, a single node is 1.
    /// </summary>
    public static int Height(TreeNode? root)
    {
        // TODO: implement. Computed by walking, not by reading TreeNode.Height -- these
        // two must agree and this is the one that is definitionally correct.
        //
        //   null            -> 0
        //   otherwise       -> 1 + the larger of Height(Left) and Height(Right)
        //
        // Two lines. The reason it is here rather than only on the tree is that the
        // tree's stored Height is a cache maintained by hand on every insert and
        // remove, and a cache needs something to check it against.
        // StoredHeightsAgreeWithComputedOnes in the BST suite compares them at every
        // node after every operation, which is what catches an UpdateHeight left out
        // of one branch of Remove.
        throw new NotImplementedException();
    }

    /// <summary>How many nodes the tree holds.</summary>
    public static int CountNodes(TreeNode? root)
    {
        // TODO: implement. null -> 0, otherwise 1 + CountNodes(Left) + CountNodes(Right).
        //
        // Same job as Height for the tree's stored Count: the tree keeps a counter and
        // increments it, and this recounts from scratch so the suite can tell whether
        // the counter has drifted.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Whether every node's two subtrees differ in height by at most 1 -- the AVL
    /// condition, checked at <b>every</b> node rather than only at the root.
    /// </summary>
    public static bool IsBalanced(TreeNode? root)
    {
        // TODO: implement. null -> true, otherwise: both subtrees balanced, AND
        // |Height(Left) - Height(Right)| <= 1.
        //
        // "At every node" is the part that matters. A tree can be within 1 at the root
        // and hopelessly lopsided two levels down, so a check that only looks at the
        // root passes trees an AVL would never produce. AvlTreeTests overrides
        // AssertMatches to call this after every single operation in the shared suite,
        // which is the whole reason this method exists.
        //
        // Written the obvious way this is O(n^2), because Height re-walks each subtree
        // for every node. That is fine for a test helper and is genuinely not fine in
        // production, which is precisely why AvlTree caches the height on the node
        // instead of recomputing it. The O(n) version returns the height and a flag
        // together from one walk; write it afterwards if you want, and check it against
        // this one.
        throw new NotImplementedException();
    }
}
