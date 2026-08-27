// Stack -- the contract all three implementations share  [structure]
//
// A stack is not a new way of storing things. It is a *restriction* on ways you
// already have: you may add and you may remove, but only ever at the same end. Last
// in, first out. That is the whole idea, and everything interesting about the
// structure follows from what the restriction buys you.
//
// What it buys: every operation is O(1). Not "O(1) if you happen to be holding the
// right node", not "O(1) amortised except when it isn't" -- just O(1), because there
// is no position to find. A linked list spent most of its code getting *to* the
// element; a stack always already knows where it is.
//
// What it costs: you give up the middle. There is no indexer here, no InsertAt, no
// IndexOf that returns a position you could act on. Contains exists only because a
// test wants it. If you find yourself wanting to reach into a stack, the thing you
// wanted was a list.
//
// Where the restriction shows up in real code: undo history, the call stack itself,
// matched-bracket checking, depth-first search, expression evaluation, and the
// "back" button. Every one of them is naturally last-in-first-out, and using a
// structure that only offers LIFO is how you say so.
//
// Why this chapter has no StackBase
// ---------------------------------
// The linked list chapter had one, because the two lists shared an *algorithm*:
// insert-at-index is the same sequence of steps whether or not nodes point
// backwards, so the base owned the sequence and the subclasses owned four hooks.
//
// Stacks share no algorithm at all. ArrayStack does arithmetic on a buffer;
// LinkedStack does pointer surgery; they have not one line in common. What they
// share is the *contract* -- and a contract with no shared implementation behind it
// is an interface, not a base class. Inventing a base here would produce a class
// whose every method is abstract, which is an interface with extra steps.
//
// So the reuse in this chapter happens in two other places instead:
//   * the tests -- StackContractTests<TStack> runs the same cases against all three;
//   * MinStack -- which is built *out of* two ArrayStacks rather than inheriting
//     from one, the composition-over-inheritance move in its natural habitat.
//
// The three implementations:
//   ArrayStack    contiguous buffer, top at the end. Amortised O(1) push.
//   LinkedStack   node per element, top at the head. Worst-case O(1) push.
//   MinStack      ArrayStack plus a second stack tracking the running minimum.

namespace Dsa.Stacks;

/// <summary>
/// Everything a stack must do. Deliberately small: three operations plus the
/// bookkeeping needed to test them.
///
/// <para>
/// Note what is missing. No index, no insert-in-the-middle, no Remove(value). A
/// structure's interface is a promise about what it is *for*, and a stack that lets
/// you rummage through its middle has stopped being a stack.
/// </para>
/// </summary>
public interface IStack
{
    /// <summary>How many elements are on the stack.</summary>
    int Count { get; }

    bool IsEmpty { get; }

    /// <summary>Puts <paramref name="value"/> on top.</summary>
    void Push(int value);

    /// <summary>Removes and returns the top element. Throws when empty.</summary>
    int Pop();

    /// <summary>
    /// Returns the top element without removing it. Throws when empty.
    /// A method rather than a property because it can throw, and because that is
    /// what Stack&lt;T&gt; calls it.
    /// </summary>
    int Peek();

    /// <summary>Drops every element.</summary>
    void Clear();

    /// <summary>
    /// The contents, <b>bottom first</b> -- index 0 is the oldest element and the
    /// last entry is the top. That is push order, which makes the assertions in the
    /// tests read the way you wrote the pushes.
    ///
    /// <para>
    /// Worth knowing: .NET's own Stack&lt;T&gt;.ToArray() goes the other way, top
    /// first, because it matches the order you would pop them in. Neither is more
    /// correct; both are surprising to somebody, which is why it is documented here
    /// rather than left for a test to discover.
    /// </para>
    /// </summary>
    int[] ToArray();

    /// <summary>
    /// Whether <paramref name="value"/> is anywhere on the stack. O(n), and not
    /// something real stack code should want -- it is here so the tests can check
    /// that Clear and Pop actually let go of what they claim to.
    /// </summary>
    bool Contains(int value);
}
