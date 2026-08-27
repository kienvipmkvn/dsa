// Stack (array-backed)  [structure]
//
// A stack is not a new way of storing things. It is a *restriction* on ways you
// already have: you may add and you may remove, but only ever at the same end. Last
// in, first out. Everything interesting about the structure follows from what that
// restriction buys -- every operation is O(1), because there is no position to find.
// A linked list spent most of its code getting *to* an element; a stack always
// already knows where it is.
//
// This implementation is a buffer plus a count, with "the top" defined as the last
// used slot:
//
//     data_:  [10][20][30][ ][ ]      size_ = 3
//                      ^
//                      top = data_[size_ - 1]
//
// push writes at size_ and increments; pop decrements and reads. Neither moves any
// other element, which is the entire reason this is the default stack: it is a
// DynamicArray that only ever touches the cheap end. The expensive things
// DynamicArray could do -- inserting or removing near the front, O(n) each -- are
// exactly the things a stack never does. What is left is the occasional grow, which
// doubling amortises away, in exchange for elements sitting next to their neighbours
// in memory. In practice this beats the linked version by a wide margin even though
// both are "O(1)".
//
// Growth policy is the same as DynamicArray: 0 -> 1 -> 2 -> 4 -> 8 -> ... and the
// tests assert that exact sequence.
//
// The buffer never shrinks. pop leaves capacity alone and so does clear -- a stack
// that shrank on pop would thrash if you sat at the boundary pushing and popping the
// same element: grow, copy, shrink, free, grow.
//
// Time:  push amortised O(1) (worst case O(n) on a grow), pop / top / size O(1)
//        to_vector / contains O(n)
// Space: O(capacity) -- one int per slot, nothing per element beyond that
//
// ---------------------------------------------------------------------------
// Chapter note: why there is no StackBase here
// ---------------------------------------------------------------------------
// The linked list chapter had one, because the two lists shared an *algorithm*:
// insert-at-index is the same sequence of steps whether or not nodes point
// backwards, so the base owned the sequence and the subclasses owned four hooks.
//
// Stacks share no algorithm at all -- this file does arithmetic on a buffer,
// linked-stack.hpp does pointer surgery, and they have not one line in common. In
// C# they still shared an interface, because its test base needed a named type to
// speak about. C++ does not even need that: stack-contract.hpp is a template, and a
// template needs no declared relationship between the types it is stamped out for.
// Nothing in this chapter inherits from anything.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

class ArrayStack {
public:
    ArrayStack() = default;

    ~ArrayStack() {
        // One `delete[]`, and note it is NOT clear() -- clear keeps the buffer, the
        // destructor is the one place that actually gives it back. `delete[] nullptr`
        // is explicitly safe, so the never-pushed case needs no special handling.
        delete[] data_;
    }

    // Copying is disabled: the default copy would duplicate the data_ pointer and
    // hand two stacks the same buffer, so both would free it. Same reasoning as
    // DynamicArray -- see cpp\notes\special-members.cpp.
    ArrayStack(const ArrayStack &) = delete;
    ArrayStack &operator=(const ArrayStack &) = delete;

    std::size_t size() const { return size_; }

    /// Slots available before the next grow. LinkedStack has no such concept, which
    /// is why this is not in the shared test contract -- but the growth sequence is a
    /// real property of this implementation and array-stack.test.cpp pins it down.
    std::size_t capacity() const { return capacity_; }

    bool empty() const { return size_ == 0; }

    /// Puts `value` on top. Amortised O(1).
    void push(int value) {
        // If size_ == capacity_, grow() first. Then write the value
        // into slot size_ and bump size_. Two lines once the grow is out of the way
        // -- compare with LinkedStack::push, which has to allocate every time.
        if (size_ == capacity_){
            grow();
        }
        data_[size_] = value;
        size_++;
    }

    /// Removes and returns the top element. O(1). Throws std::out_of_range when empty.
    int pop() {
        // Throw std::out_of_range when empty, otherwise read
        // data_[size_ - 1], drop size_ by one, and return it.
        //
        // Do not free anything here: the slot keeps its old value and the next push
        // overwrites it. Harmless for ints -- and worth noticing that it would not be
        // harmless for a type with a destructor, which is why std::vector::pop_back
        // has real work to do and this does not.
        if(size_ == 0) throw std::out_of_range("stack is empty");
        int rs = data_[size_ - 1];
        size_--;
        return rs;
    }

    /// The top element, without removing it. O(1). Throws std::out_of_range when empty.
    ///
    /// Returns by value, not by reference -- deliberately, and unlike the linked
    /// list's front() and back(). A reference into a stack lets a caller rewrite an
    /// element behind the structure's back, which MinStack (which caches something
    /// about every element it holds) could not survive. All three stacks agree on
    /// this so the shared contract can treat them identically.
    int top() const {
        // Same emptiness check as pop, then return data_[size_ - 1]
        // without changing anything.
        if(size_ == 0) throw std::out_of_range("stack is empty");
        return data_[size_ - 1];
    }

    /// Drops every element. Keeps the buffer.
    void clear() {
        // Setting size_ to 0 is genuinely all of it -- the stale
        // values above the new top are unreachable through every public path there
        // is. Deliberately not freeing: see the note at the top of the file.
        size_ = 0;
    }

    /// The contents, bottom first: index 0 is the oldest element, the last entry is
    /// the top. That is push order, which makes the test assertions read the way the
    /// pushes were written. (std::stack offers no such thing at all -- it has no
    /// iterators, on purpose.)
    std::vector<int> to_vector() const {
        // The live elements are already in bottom-to-top order in
        // data_, so reserve(size_) and copy the first size_ slots straight across.
        // The one place ArrayStack has an easier job than LinkedStack, which has to
        // fill its result backwards.
        std::vector<int> rs;
        rs.reserve(size_);
        size_t i = 0;
        while (i < size_) {
            rs.push_back(data_[i]);
            i++;
        }
        return rs;
    }

    /// Whether `value` is anywhere on the stack. O(n), and not something real stack
    /// code should want -- it is here so the tests can check that clear and pop
    /// actually let go of what they claim to.
    bool contains(int value) const {
        // Scan the live range only -- 0 .. size_ - 1. Scanning to
        // capacity_ instead would find values popped ages ago, which is the bug the
        // "popped value is gone" case is looking for.
        size_t i = 0;
        while (i < size_) {
            if(data_[i] == value) return true;
            i++;
        }
        return false;
    }

private:
    /// Allocates a bigger buffer, copies the live elements over, frees the old one.
    void grow() {
        // New capacity is 1 when capacity_ is 0, otherwise
        // capacity_ * 2. Allocate -> copy size_ elements -> delete[] the old data_ ->
        // point data_ at the new buffer -> update capacity_. Copy before you free;
        // the order is the whole difference between this and a use-after-free.
        if (capacity_ == 0) {
            capacity_ = 1;
            data_ = new int[1];
        }
        else{
            capacity_ = capacity_ * 2;
            int *newArr = new int[capacity_];
            size_t i = 0;
            while (i < size_) {
                newArr[i] = data_[i];
                i++;
            }
            delete[] data_;
            data_ = newArr;
        }

    }

    int *data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace dsa
