// Min Stack (O(1) minimum)  [structure]
//
// A stack that can also tell you its smallest element, in constant time, at any
// moment. The obvious implementation is to scan on demand -- O(n) per question --
// and the obvious improvement is to cache "the minimum" in a field, which works
// beautifully until you pop it and have no idea what the minimum was before.
//
// That failure is the whole lesson. One field cannot answer the question because the
// answer is not a single value: it is a value *per depth*. Push 5, then 3, and the
// minimum is 3; pop, and it has to be 5 again. Something has to remember 5.
//
// So remember all of them:
//
//     values:  [ 5 ][ 3 ][ 9 ][ 1 ]
//     mins:    [ 5 ][ 3 ][ 3 ][ 1 ]      mins[i] = min(values[0..i])
//                                ^
//                                Min() is just the top of `mins`
//
// Every push records the minimum *of the stack as it now stands*; every pop discards
// that record along with the element. The two stacks rise and fall together, so the
// top of `mins` is always the answer for the current contents. Push, Pop and Min are
// all O(1), and the price is one extra int per element.
//
// The composition point
// ---------------------
// This class stores nothing itself. No buffer, no nodes, no _size -- it owns two
// ArrayStacks and its whole job is deciding what to put in them. That is the shape
// worth noticing: MinStack *has* stacks, it is not a *kind of* stack that inherits
// one. Inheriting from ArrayStack would have exposed Push in a form that bypasses
// the minimum tracking, and a subclass that must intercept every inherited method to
// stay correct is a subclass that should have been a field.
//
// (It could equally hold two LinkedStacks -- nothing here touches an array. Swapping
// the field types is a one-line change, which is the other thing composition buys.)
//
// Space, and the version that saves some
// --------------------------------------
// `mins` here is exactly as tall as `values`, so a stack of a million ascending
// numbers stores the same minimum a million times. The tighter variant pushes onto
// `mins` only when the new value is <= the current minimum, and pops from it only
// when the popped value == the current minimum. It is strictly better on memory and
// identical in time.
//
// It is not written that way here because the trap in it is worth stating out loud:
// with `<` instead of `<=`, pushing 2 twice records the minimum once, and the first
// pop of a 2 then removes a record that the second 2 still needs -- Min() starts
// reporting a number that is no longer the smallest. Duplicates of the minimum are
// the entire difficulty, they are easy to leave untested, and the resulting bug is
// silent. Implement the simple version, then try the tight one against the same
// tests; MinStackTests hammers duplicates for precisely this reason.
//
// Time:  Push / Pop / Peek / Min / Count   O(1) (amortised, via ArrayStack)
//        ToArray / Contains                O(n)
// Space: O(n), two ints per element

namespace Dsa.Stacks;

public sealed class MinStack : IStack
{
    /// <summary>The elements themselves, in the order they were pushed.</summary>
    private readonly ArrayStack _values = new();

    /// <summary>
    /// The running minimum: _mins at depth i is the smallest of _values[0..i]. Same
    /// height as _values at all times, which is what makes "the current minimum" a
    /// single Peek.
    /// </summary>
    private readonly ArrayStack _mins = new();

    public int Count => _values.Count;

    public bool IsEmpty => _values.IsEmpty;

    /// <summary>Puts <paramref name="value"/> on top, and records the new minimum.</summary>
    public void Push(int value)
    {
        // Push onto _values, then push the new running minimum onto
        // _mins: `value` itself when _mins is empty, otherwise the smaller of `value`
        // and _mins.Peek(). Push both, always -- the two stacks staying the same
        // height is the invariant everything else here relies on.
        _values.Push(value);
        int min;
        if (_mins.IsEmpty)
        {
            min = value;
        }
        else
        {
            min = value <= _mins.Peek() ? value : _mins.Peek();
        }
        _mins.Push(min);
    }

    /// <summary>Removes and returns the top element.</summary>
    public int Pop()
    {
        // Pop both stacks, return the value from _values. Popping
        // _values first means its emptiness check fires before anything has changed,
        // so a Pop on an empty MinStack throws without leaving the two stacks at
        // different heights.
        _mins.Pop();
        return _values.Pop();
    }

    public int Peek() => _values.Peek();

    /// <summary>
    /// The smallest element currently on the stack, in O(1). Throws when empty --
    /// the minimum of nothing is not a number, and returning int.MaxValue as a
    /// stand-in is how a sentinel escapes into arithmetic somewhere far away.
    /// </summary>
    public int Min()
    {
        // One line: the top of _mins. If it needs more than that,
        // Push is doing too little.
        return _mins.Peek();
    }

    public void Clear()
    {
        // Clear both. Forgetting the second one leaves a MinStack
        // that reports Count 0 and still answers Min() -- and then the next Push
        // compares against a minimum from the previous life and records a value that
        // is not in the stack at all.
        _mins.Clear();
        _values.Clear();
    }

    /// <summary>The contents, bottom first. The minimums are private bookkeeping.</summary>
    public int[] ToArray() => _values.ToArray();

    public bool Contains(int value) => _values.Contains(value);
}
