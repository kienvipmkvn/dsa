// Binary Heap (min + max)  [structure]
//
// A queue serves in arrival order. A heap serves in *value* order -- smallest first,
// or largest first -- and the surprise is that it does so without ever sorting
// anything. Nothing in this file produces a sorted array, and after every operation
// the contents are still mostly jumbled. That is the whole trick: sorting n things
// costs O(n log n) and a heap refuses to pay it, because it only ever needs to know
// one element -- the next one out.
//
// The shape is a *complete* binary tree: every level full except possibly the last,
// which fills left to right. A tree that shape has no gaps, so it does not need
// pointers. Number the nodes in level order and the tree is just an array:
//
//              1                    _data:  [ 1][ 3][ 2][ 8][ 5][ 9][ 4]
//            /   \                  index:    0   1   2   3   4   5   6
//           3     2
//          / \   / \                parent of i  =  (i - 1) / 2
//         8   5 9   4               left  child  =  2 * i + 1
//                                   right child  =  2 * i + 2
//
// Read those three formulas against the picture until they are obvious. Node 1 holds
// 3; its children are at 3 and 4, holding 8 and 5. Node 4 holds 5; its parent is at
// (4 - 1) / 2 = 1, holding 3. The integer division is doing real work -- indices 3
// and 4 both come back to 1 -- and it is also the reason index 0 needs care, because
// (0 - 1) / 2 is 0 in C#, so the root claims to be its own parent. Any loop walking
// upwards must stop at 0 on purpose rather than trusting the formula to stop it.
//
// The invariant is local, not global
// ----------------------------------
// The only rule is: **every parent precedes its two children**. Nothing at all is
// promised about siblings, or about cousins, or about the array being in order. In
// the tree above, 2 sits to the right of 3 despite being smaller, and that is legal.
//
// That weakness is exactly why the structure is cheap. A sorted array maintains n-1
// relationships and each insert has to repair up to n of them. A heap maintains one
// relationship per node, arranged in a tree of height log2(n), so a repair walks one
// root-to-leaf path and touches log2(n) nodes. A million elements is twenty steps.
//
// Everything is one of two repairs
// --------------------------------
//   SiftUp    An element is somewhere it may be too good for. Compare it with its
//             parent; while the parent does not precede it, swap them and carry on
//             from the parent's index. Stop at the root.
//   SiftDown  An element is somewhere it may be too poor for. Compare it with its
//             *better child* -- the one of the two that would win, not simply the
//             left one -- and while that child precedes it, swap and carry on from
//             the child's index. Stop when there are no children.
//
// Push appends at the end of the array (the only place a complete tree can grow
// without leaving a gap) and sifts it up. Pop takes _data[0], moves the *last*
// element into the root -- again, the only removal that keeps the tree complete --
// shrinks _size, and sifts that element down.
//
// Why this chapter has a base class, and chapters 3 and 4 did not
// ---------------------------------------------------------------
// IStack and IQueue were interfaces because their implementations shared no code at
// all -- a ring buffer and a linked list have not one line in common. Here it is the
// opposite extreme, and further even than the linked lists went. Chapter 2's
// ListBase shared an algorithm and left four differing steps to its subclasses; a
// min-heap and a max-heap share the algorithm *entirely* and differ in a single
// comparison. Two copies of this file with one operator flipped would be the worst
// possible answer, so BinaryHeap owns everything and Precedes is the only abstract
// member there is.
//
// The classic bugs, and which test catches each
// ---------------------------------------------
//   * SiftDown compares with the left child only. Passes every small ascending case
//     and silently loses the heap property the first time the right child is the
//     better one. Caught by the heap-property walk that AssertMatches runs after
//     every single operation in the suite.
//   * SiftDown runs before _size is decremented, so the element just popped is still
//     visible at the end of the array and gets sifted back in. Caught by
//     PoppingToEmptyThenRefillingRebuildsTheHeap.
//   * SiftUp uses (index - 1) / 2 without stopping at the root, so index 0 compares
//     with itself forever or swaps with itself. Caught by any push of a new extreme.
//   * Precedes written with < instead of <=. Equal elements then never "precede" each
//     other, so a parent and child holding the same value look like a violation and
//     the sift loops swap them pointlessly. Caught by the duplicate cases -- this is
//     the same <= trap MinStack had, for the same reason.
//   * Assuming ToArray comes back sorted. It does not, ever, and the tests are
//     written as multiset comparisons precisely so that nobody can quietly rely on
//     an order the structure does not promise.
//
// Time:  Push / Pop        O(log n)
//        Peek / Count      O(1)
//        BuildFrom         O(n) -- genuinely, not O(n log n); see its guidance
//        ToArray           O(n)
//        Contains          O(n), and it cannot be better: a heap orders parents
//                          against children and says nothing about siblings, so
//                          there is no branch a search is allowed to skip. This is
//                          the price of the weak invariant, and it is why a heap is
//                          not a substitute for a search tree.
// Space: O(Capacity) -- one int per slot, no pointers, no per-node overhead
//
// Where you will meet it: every priority queue (the next file), Dijkstra and Prim in
// chapter 14, heap sort in chapter 11, scheduler run queues, the "top k of a stream"
// problem, and merging k sorted inputs.
//
// Porting this to C++
// -------------------
//   * The C++ file does not use inheritance for min versus max. It makes BinaryHeap
//     a class template taking the comparison as a type parameter, so MinHeap and
//     MaxHeap are two separate compiled classes with the comparison inlined, rather
//     than one class making a virtual call per comparison. That is the generics-
//     versus-templates difference with a measurable consequence for once.
//   * (index - 1) / 2 is a trap there and not here. C++ sizes are std::size_t, which
//     is unsigned, so at index 0 that expression is not 0 -- it underflows to about
//     18 quintillion. The C++ file has to guard before subtracting, not after.
//   * std::vector already does the doubling that Grow does by hand here, so the C++
//     heap has no Grow and no Capacity, and the growth test below has no counterpart
//     on that side.

namespace Dsa.Heaps;

/// <summary>
/// A binary heap over ints, stored as a complete tree flattened into an array. The
/// entire algorithm lives here; the two subclasses below supply the one comparison
/// that decides which way up the heap goes, and nothing else.
/// </summary>
public abstract class BinaryHeap
{
    // Zero-length rather than null, so every method can index without a null check.
    private int[] _data = [];

    private int _size;

    /// <summary>How many elements are in the heap.</summary>
    public int Count => _size;

    /// <summary>
    /// Slots available before the next grow. Not part of the heap's contract -- the
    /// C++ version has no such concept, because std::vector owns that job -- but the
    /// doubling sequence is a real property of this implementation and
    /// HeapContractTests pins it down.
    /// </summary>
    public int Capacity => _data.Length;

    public bool IsEmpty => _size == 0;

    /// <summary>
    /// Whether <paramref name="above"/> is allowed to sit directly above
    /// <paramref name="below"/> in the tree. This is the only thing a min-heap and a
    /// max-heap disagree about.
    ///
    /// <para>
    /// "Allowed to", not "must be strictly better than" -- read that carefully, and
    /// see the MinHeap guidance. A parent and a child holding the same value are a
    /// perfectly legal heap, so this has to answer true for them.
    /// </para>
    /// </summary>
    protected abstract bool Precedes(int above, int below);

    /// <summary>Adds <paramref name="value"/>. O(log n), amortised.</summary>
    public void Push(int value)
    {
        // TODO: implement. Grow first if _size == Capacity, then write the value at
        // _data[_size], bump _size, and SiftUp from the index the value now occupies
        // -- which is _size - 1, after the bump.
        //
        // Appending is not an arbitrary choice of slot. A complete tree may only grow
        // at one place: the next position in level order, which is exactly the next
        // free array slot. Putting a new element anywhere else leaves a hole, and a
        // hole breaks the index arithmetic for every node after it.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Removes and returns the element at the root -- the smallest for a min-heap,
    /// the largest for a max-heap. O(log n).
    /// </summary>
    public int Pop()
    {
        // TODO: implement. Throw InvalidOperationException when empty -- popping
        // nothing is a state problem, not a bad argument.
        //
        // Otherwise: remember _data[0], move _data[_size - 1] into slot 0, decrement
        // _size, and SiftDown from 0. Return the remembered value.
        //
        // The order of those steps is the bug this method is famous for. Decrement
        // _size *before* sifting. If you sift first, the element you just moved out
        // of the last slot is still inside the live range, so SiftDown can compare
        // against it, swap with it, and put the popped value straight back into the
        // heap. The suite catches it at PoppingToEmptyThenRefillingRebuildsTheHeap
        // rather than here, which is worth knowing: a heap can be wrong for a long
        // time before it says so out loud.
        //
        // Two edge cases worth walking through by hand rather than special-casing:
        // one element (slot 0 copies onto itself, _size becomes 0, SiftDown has
        // nothing to do) and two elements. Written in the order above, both already
        // work.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Returns the root without removing it. O(1). Throws when empty.
    /// </summary>
    public int Peek()
    {
        // TODO: implement. Same emptiness check as Pop, then return _data[0] and
        // change nothing.
        //
        // O(1) is the entire selling point of the structure and it is this method.
        // Finding the minimum of an unsorted array is O(n); the heap spends a little
        // work on every Push and Pop so that this question is free.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Discards the current contents and rebuilds the heap from
    /// <paramref name="values"/> in O(n). Heapify, also known as Floyd's algorithm.
    /// </summary>
    public void BuildFrom(int[] values)
    {
        // TODO: implement. Copy values into a buffer of the heap's own -- do not keep
        // the caller's array, or later Pushes will write through into it -- set _size
        // to values.Length, then SiftDown from index (_size / 2) - 1 downwards to 0.
        //
        // Two things to understand before writing it.
        //
        // Why start at (_size / 2) - 1: every index from _size / 2 upwards is a leaf,
        // and a leaf is already a valid heap of one element. So half the array needs
        // no work at all, and the loop starts at the last node that actually has a
        // child.
        //
        // Why it must count *downwards*: SiftDown assumes both subtrees below the
        // index are already valid heaps and only repairs the node at the top. Going
        // upwards from the last parent guarantees that assumption holds every time.
        // Run it in the other direction and you get an array that is not a heap, with
        // no error to show for it.
        //
        // And why it is O(n) rather than O(n log n), which is the genuinely
        // surprising part: only the root can be sifted the full log2(n) levels, and
        // half the nodes are leaves that move zero levels. Summing the real distances
        // gives n * (1/2 + 2/4 + 3/8 + ...) which converges to 2n. Pushing the
        // elements one at a time instead is O(n log n). The two routes may end up
        // with the elements arranged differently, and BuildFromAgreesWithPushing-
        // OneAtATime is the case that says which parts of that are allowed to differ
        // (the arrangement) and which are not (the root, and the drain order).
        throw new NotImplementedException();
    }

    /// <summary>Drops every element. Keeps the buffer.</summary>
    public void Clear()
    {
        // TODO: implement. _size = 0 and nothing else.
        //
        // No index to reset, unlike CircularQueue -- the root of a heap is always
        // slot 0. Deliberately not reallocating: the buffer already paid for is the
        // buffer the refill after a Clear is about to want. Stale values above _size
        // are harmless for ints, and the cases that Push after a Clear are there to
        // prove no read ever reaches them.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The contents in <b>level order</b> -- that is, the raw array: index 0 is the
    /// root, then its two children, then their four children.
    ///
    /// <para>
    /// Deliberately not sorted, and the tests never assume it is. Level order is what
    /// the structure actually holds, and handing it out unchanged is what lets the
    /// test suite verify the parent-child invariant directly after every operation.
    /// A ToArray that sorted on the way out would hide the exact bug worth catching.
    /// </para>
    /// </summary>
    public int[] ToArray()
    {
        // TODO: implement. Allocate int[_size] and copy the live prefix of _data into
        // it. Copying Capacity elements instead of _size is the mistake to avoid --
        // the slack above _size still holds values from earlier Pops.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Whether <paramref name="value"/> is anywhere in the heap. O(n) -- see the
    /// note in the header about why it cannot be better.
    /// </summary>
    public bool Contains(int value)
    {
        // TODO: implement. A straight scan of the live range, 0 to _size - 1.
        //
        // Resist the urge to be clever. In a binary search tree you would compare and
        // descend into one side; here the two children are unordered with respect to
        // each other, so a value not at the root could be in either subtree and there
        // is no branch you are allowed to skip. The only shortcut a heap permits is
        // the negative one: if the value strictly precedes the root it cannot be
        // present at all. Not worth writing, but worth understanding why it is the
        // only one available.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Moves the element at <paramref name="index"/> up until its parent precedes it.
    /// </summary>
    private void SiftUp(int index)
    {
        // TODO: implement. While index > 0: compute parent = (index - 1) / 2; if
        // Precedes(_data[parent], _data[index]) the element has arrived, so stop;
        // otherwise swap the two and set index = parent.
        //
        // The `index > 0` test is the loop's real terminating condition and it must
        // be checked *before* computing the parent. At index 0 the formula gives
        // (0 - 1) / 2 == 0, so the root becomes its own parent, and a comparison of
        // an element with itself gives whatever Precedes says about equal values --
        // true if you wrote <=, which stops the loop by luck, and false if you wrote
        // <, which swaps slot 0 with slot 0 forever.
        //
        // One value is moving and everything else on the path shifts down one slot.
        // Swapping in a loop like this is the clear version and is what to write.
        // (The tuned version holds the value in a local, shifts parents down without
        // swapping, and writes the value once at the end -- one array write per level
        // instead of three. Same algorithm, and only worth doing after this works.)
        throw new NotImplementedException();
    }

    /// <summary>
    /// Moves the element at <paramref name="index"/> down until it precedes both of
    /// its children.
    /// </summary>
    private void SiftDown(int index)
    {
        // TODO: implement. Loop: compute left = 2 * index + 1 and stop if left >=
        // _size, because then the node has no children and is a leaf. Otherwise pick
        // `best`, the child to compare against: start with left, and if right =
        // left + 1 is still inside _size and Precedes(_data[right], _data[left]),
        // use right instead. Then if Precedes(_data[index], _data[best]) the element
        // has arrived, so stop; otherwise swap index with best and set index = best.
        //
        // Choosing `best` correctly is the hard half, and skipping it is the most
        // common heap bug there is. Swapping with the left child whenever the left
        // child looks better does not work: you may promote a 4 above a 2 that was
        // sitting on the right, and the tree is silently no longer a heap. The
        // element being sifted must go under whichever child would win between
        // themselves, or the new parent will not precede its new sibling.
        //
        // The two bounds checks are not the same check. `left >= _size` decides
        // whether to stop; `right < _size` decides whether the right child exists at
        // all, and a complete tree's last parent very often has only a left child.
        // Reading _data[right] without that second test reads a stale value from
        // above _size -- which is not an out-of-bounds crash, because the slot is
        // allocated, just a wrong answer. That is worse.
        throw new NotImplementedException();
    }

    /// <summary>Allocates a bigger buffer and copies the elements across.</summary>
    private void Grow()
    {
        // TODO: implement. New capacity is 1 when Capacity is 0, otherwise
        // Capacity * 2. Allocate, copy the live prefix, point _data at the new array.
        //
        // A plain block copy is enough here, unlike CircularQueue.Grow: a heap's
        // elements always start at slot 0 and never wrap, so storage order and
        // reading order are the same thing. Array.Copy(_data, fresh, _size) is the
        // whole method body.
        throw new NotImplementedException();
    }
}

/// <summary>
/// The smallest element is at the root. Pop returns the elements in ascending order.
/// </summary>
public sealed class MinHeap : BinaryHeap
{
    protected override bool Precedes(int above, int below)
    {
        // TODO: implement. One comparison, and the whole class.
        //
        // Use <=, not <. The question this method answers is "is this arrangement
        // legal?", and a parent equal to its child is legal -- three copies of 7 have
        // to be able to stack. With < the sift loops treat an equal parent and child
        // as a violation and swap them, which does not corrupt the contents but does
        // spin at the root, where SiftUp compares an element with itself. This is the
        // same trap MinStack's `mins` stack had, arriving from a different direction.
        throw new NotImplementedException();
    }
}

/// <summary>
/// The largest element is at the root. Pop returns the elements in descending order.
///
/// <para>
/// The whole difference from MinHeap is the direction of one operator. If writing
/// this class seems to need more than that, something above belongs in the base
/// class instead.
/// </para>
/// </summary>
public sealed class MaxHeap : BinaryHeap
{
    protected override bool Precedes(int above, int below)
    {
        // TODO: implement. MinHeap's comparison, reversed. Same warning about <=.
        throw new NotImplementedException();
    }
}
