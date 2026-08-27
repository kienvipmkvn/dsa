// Queue -- the contract all three implementations share  [structure]
//
// A queue is the other restriction. A stack said "add and remove at the same end";
// a queue says "add at one end, remove at the other". First in, first out. That one
// word of difference -- same end, opposite ends -- is what the whole chapter is
// about, and it is much more expensive than it looks.
//
// Why it is expensive: a stack only ever touches the end an array is already good
// at. A queue touches both, and one of them is the front. DynamicArray.RemoveAt(0)
// was O(n) because it shifted every surviving element down a slot, and a queue does
// exactly that on every single Dequeue. Implemented naively, "FIFO" costs O(n) per
// element and a queue of a million things spends its life memmoving.
//
// So each implementation is an answer to the same question -- how do you make the
// front cheap?
//
//   CircularQueue   Don't move the elements; move the front. The buffer is treated
//                   as a ring, so the head index walks forward and wraps around.
//   LinkedQueue     Keep a pointer to each end. Removing at the head is a pointer
//                   move; adding at the tail is why Tail exists at all.
//   Deque           A ring where both ends move, in both directions. Strictly more
//                   than a queue, and this is where the index arithmetic gets
//                   genuinely tricky.
//
// Where the restriction shows up in real code: work queues and thread pools, BFS
// (the algorithm that is "DFS but with a queue"), request buffers, print spoolers,
// keyboard input, rate limiters, and every producer/consumer pipe there has ever
// been. Whenever fairness matters -- first come, first served -- the structure that
// only offers FIFO is how you say so.
//
// Why this chapter has no QueueBase
// ---------------------------------
// Same answer as the stacks chapter, for the same reason. CircularQueue does
// modular arithmetic on a buffer; LinkedQueue does pointer surgery. Not one shared
// line, so what they share is a contract, and a contract with no implementation
// behind it is an interface. The linked list chapter earned its base class because
// insert-at-index really was the same sequence of steps in both lists.
//
// Why this chapter has no composition item either
// -----------------------------------------------
// The stacks chapter had one: MinStack owns two ArrayStacks and stores nothing
// itself. The obvious candidate here is Deque, and it does not work -- which is
// worth understanding, because it is the rule for when composition applies.
//
// MinStack could hold a stack because MinStack needs *less* of the buffer than
// ArrayStack already exposes: push, pop, peek, and it is done. Deque needs *more*
// than CircularQueue exposes. Adding an element at the front means moving the head
// index backwards, and the head index is precisely what the queue's restriction
// hides. You cannot build a wider structure out of a narrower one; you can only
// build a narrower one out of a wider one.
//
// Which suggests the reverse, and it is true: CircularQueue is Deque with half its
// methods deleted. A production library would write the deque and define the queue
// as an adaptor over it -- that is exactly what std::queue is. It is written out
// longhand here for the same reason ArrayStack did not wrap DynamicArray: the index
// arithmetic is the thing being practised, and you should meet it in the version
// with one moving end before the version with two.
//
// Note that Deque implements IQueue -- a deque genuinely is a queue plus extras, so
// it runs the entire shared test suite unmodified, and its own tests strengthen it.

namespace Dsa.Queues;

/// <summary>
/// Everything a queue must do. Deliberately small: two operations that move
/// elements, plus the bookkeeping needed to test them.
///
/// <para>
/// Note what is missing, and compare it with IStack. Same size, same shape, one
/// difference: Dequeue takes from the end Enqueue does not add to. Nothing else
/// about the contract changes, which is the point -- the restriction is the
/// structure.
/// </para>
/// </summary>
public interface IQueue
{
    /// <summary>How many elements are waiting.</summary>
    int Count { get; }

    bool IsEmpty { get; }

    /// <summary>Adds <paramref name="value"/> at the back of the queue.</summary>
    void Enqueue(int value);

    /// <summary>
    /// Removes and returns the element at the front -- the one that has been waiting
    /// longest. Throws when empty.
    /// </summary>
    int Dequeue();

    /// <summary>
    /// Returns the front element without removing it. Throws when empty. A method
    /// rather than a property because it can throw, and because that is what
    /// Queue&lt;T&gt; calls it.
    /// </summary>
    int Peek();

    /// <summary>Drops every element.</summary>
    void Clear();

    /// <summary>
    /// The contents, <b>front first</b> -- index 0 is the element Dequeue would
    /// return next, and the last entry is the one most recently enqueued. That is
    /// both the order things will come out in and the order they went in, which is a
    /// coincidence only a queue enjoys: for a stack those two orders were opposites,
    /// and the stack chapter had to pick one.
    /// </summary>
    int[] ToArray();

    /// <summary>
    /// Whether <paramref name="value"/> is anywhere in the queue. O(n), and not
    /// something real queue code should want -- it is here so the tests can check
    /// that Clear and Dequeue actually let go of what they claim to.
    /// </summary>
    bool Contains(int value);
}
