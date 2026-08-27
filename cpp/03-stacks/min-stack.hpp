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
//     values_:  [ 5 ][ 3 ][ 9 ][ 1 ]
//     mins_:    [ 5 ][ 3 ][ 3 ][ 1 ]      mins_[i] = min(values_[0..i])
//                                  ^
//                                  min() is just the top of mins_
//
// Every push records the minimum *of the stack as it now stands*; every pop discards
// that record along with the element. The two stacks rise and fall together, so the
// top of mins_ is always the answer for the current contents. push, pop and min are
// all O(1), and the price is one extra int per element.
//
// ---------------------------------------------------------------------------
// The composition point -- and what C++ gives you for it that C# does not
// ---------------------------------------------------------------------------
// This class stores nothing itself. No buffer, no nodes, no size_ -- it owns two
// ArrayStacks and its whole job is deciding what to put in them. MinStack *has*
// stacks; it is not a *kind of* stack that inherits one. Inheriting from ArrayStack
// would have exposed push in a form that bypasses the minimum tracking, and a
// subclass that must intercept every inherited method to stay correct is a subclass
// that should have been a member.
//
// Now count the special members this file has to write: none.
//
//   * No destructor. Members are destroyed automatically when the enclosing object
//     is, so each ArrayStack frees its own buffer. ArrayStack and LinkedStack each
//     needed a hand-written one; this needs nothing.
//   * No deleted copy constructor. ArrayStack's copy is deleted, so the compiler
//     cannot generate one for a class containing two of them -- MinStack is
//     non-copyable for free, and for the right reason rather than by decree.
//
// That is the C++ argument for composition, and it is sharper than the C# one:
// owning a resource is contagious, and the way to stop writing resource-management
// code is to hold things that already manage themselves. Swapping both members to
// LinkedStack is a two-word change and every line below still compiles.
//
// ---------------------------------------------------------------------------
// Space, and the version that saves some
// ---------------------------------------------------------------------------
// mins_ here is exactly as tall as values_, so a stack of a million ascending numbers
// stores the same minimum a million times. The tighter variant pushes onto mins_ only
// when the new value is <= the current minimum, and pops from it only when the popped
// value == the current minimum. Strictly better on memory, identical in time.
//
// It is not written that way here because the trap in it is worth stating out loud:
// with `<` instead of `<=`, pushing 2 twice records the minimum once, and the first
// pop of a 2 then removes a record the second 2 still needs -- min() starts reporting
// a number that is no longer the smallest. Duplicates of the minimum are the entire
// difficulty, they are easy to leave untested, and the resulting bug is silent.
// Implement the simple version, then try the tight one against the same tests;
// min-stack.test.cpp hammers duplicates for precisely this reason.
//
// Time:  push / pop / top / min / size   O(1) (amortised, via ArrayStack)
//        to_vector / contains            O(n)
// Space: O(n), two ints per element
#pragma once

#include <cstddef>
#include <vector>

#include "array-stack.hpp"

namespace dsa {

class MinStack {
public:
    std::size_t size() const { return values_.size(); }

    bool empty() const { return values_.empty(); }

    /// Puts `value` on top, and records the new running minimum.
    void push(int value) {
        // Push onto values_, then push the new running minimum onto
        // mins_: `value` itself when mins_ is empty, otherwise std::min(value,
        // mins_.top()). Push both, always -- the two stacks staying the same height
        // is the invariant everything else here relies on.
        values_.push(value);
        if(mins_.size() == 0){
            mins_.push(value);
        }
        else{
            mins_.push(mins_.top() < value ? mins_.top() : value);
        }
    }

    /// Removes and returns the top element. Throws std::out_of_range when empty.
    int pop() {
        // Pop both stacks, return the value from values_. Pop
        // values_ first: its emptiness check then fires before anything has changed,
        // so a pop on an empty MinStack throws without leaving the two stacks at
        // different heights -- which would be a corrupted object thrown out of, and
        // far worse than the exception itself.
        mins_.pop();
        return values_.pop();
    }

    /// The top element, without removing it. Throws std::out_of_range when empty.
    int top() const { return values_.top(); }

    /// The smallest element currently on the stack, in O(1).
    ///
    /// Throws std::out_of_range when empty -- the minimum of nothing is not a number,
    /// and returning something like INT_MAX as a stand-in is how a sentinel escapes
    /// into arithmetic somewhere far away.
    int min() const {
        // One line: the top of mins_. If it needs more than that,
        // push is doing too little.
        return mins_.top();
    }

    void clear() {
        // Clear both. Forgetting the second one leaves a MinStack
        // that reports size 0 and still answers min() -- and then the next push
        // compares against a minimum from the previous life and records a value that
        // is not in the stack at all.
        values_.clear();
        mins_.clear();
    }

    /// The contents, bottom first. The minimums are private bookkeeping.
    std::vector<int> to_vector() const { return values_.to_vector(); }

    bool contains(int value) const { return values_.contains(value); }

private:
    /// The elements themselves, in the order they were pushed.
    ArrayStack values_;

    /// The running minimum: mins_ at depth i is the smallest of values_[0..i]. Same
    /// height as values_ at all times, which is what makes "the current minimum" a
    /// single top().
    ArrayStack mins_;
};

} // namespace dsa
