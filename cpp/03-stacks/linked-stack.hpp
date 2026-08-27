// Stack (linked-node-backed)  [structure]
//
// One node per element, and the top is simply the head of the chain:
//
//     top_ -> [30|*] -> [20|*] -> [10|/]
//              top                 bottom
//
// push prepends, pop removes the head. Both are pure pointer moves, so unlike
// ArrayStack there is no grow, no copy, and no worst case hiding behind an
// "amortised": every push costs the same as every other push.
//
// Compare this with SinglyLinkedList from the previous chapter and notice what is
// gone. No tail_ pointer -- a stack never touches the far end, so maintaining one
// would be bookkeeping in service of nothing. No index validation, no node_at, no
// predecessor_of, no reverse, no base class. The list needed all of it because it
// let you name a position; the stack does not let you, so it does not need any of it.
// This file is what a linked list looks like once you delete everything the
// restriction makes unreachable.
//
// Array or linked, then? Almost always array. Both are O(1), but:
//   * ArrayStack allocates once per doubling; this allocates once per element, and
//     `new` is far more expensive than an array write.
//   * ArrayStack's elements are contiguous and the cache rewards that; these are
//     wherever the allocator happened to put them.
//   * A node here is 16 bytes on a 64-bit machine (int + padding + pointer) to store
//     a 4-byte int. array-stack.test.cpp prints the comparison.
// The linked version earns its place when a single grow-sized copy would be
// unacceptable (a hard real-time deadline), or when nodes are shared with another
// structure and cannot be copied at all.
//
// Time:  push / pop / top / size   O(1) worst case, no amortising
//        to_vector / contains      O(n)
// Space: O(n), one allocation -- and one delete -- per element
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

/// One element's box.
///
/// Its own type rather than a reuse of SinglyNode from the linked list chapter: the
/// two happen to have identical fields today, and coupling two chapters together
/// over a coincidence is how you end up unable to change either.
///
/// `struct` rather than `class` only means members default to public -- there is no
/// other difference in C++, and no relation at all to C#'s value-type structs.
struct StackNode {
    int value;
    StackNode *next = nullptr;

    explicit StackNode(int v) : value(v) {}
};

class LinkedStack {
public:
    LinkedStack() = default;

    ~LinkedStack() {
        // A destructor must never let an exception escape -- the runtime calls
        // std::terminate if one does, during stack unwinding. The finished clear()
        // cannot throw, so it is safe to call directly.
        clear();
    }

    // Copying is disabled: the default copy would duplicate top_ and hand two stacks
    // the same nodes, so both would delete them.
    LinkedStack(const LinkedStack &) = delete;
    LinkedStack &operator=(const LinkedStack &) = delete;

    std::size_t size() const { return size_; }

    bool empty() const { return size_ == 0; }

    /// Puts `value` on top. O(1), always -- no grow, no copy, no amortising.
    void push(int value) {
        // Allocate a node with `new StackNode(value)`, point its
        // next at the current top_, make it the new top_, bump size_. Order matters
        // in the same way it did in the linked lists: read the pointer you are about
        // to overwrite first.
        //
        // The empty case needs no special handling -- top_ is nullptr, the new node's
        // next becomes nullptr, and nullptr is exactly what "bottom of the stack"
        // means. That is the payoff for having no tail_ to fix up.
        StackNode *node = new StackNode(value);
        node->next = top_;
        top_ = node;
        size_++;
    }

    /// Removes and returns the top element. O(1). Throws std::out_of_range when empty.
    int pop() {
        // Throw std::out_of_range when empty. Otherwise save the
        // head node, copy out node->value BEFORE anything else, move top_ to
        // node->next, drop size_, and `delete node` -- the line with no C#
        // equivalent. Return the saved value, never node->value after the delete.
        //
        // Reading through a deleted pointer is undefined behaviour that usually
        // appears to work, which is what makes it worth being deliberate about the
        // order here rather than finding out later.
        if(size_ == 0) throw std::out_of_range("stack is empty");
        StackNode *top = top_;
        top_ = top->next;
        size_--;
        int rs = top->value;
        delete top;
        return rs;
    }

    /// The top element, without removing it. O(1). Throws std::out_of_range when empty.
    ///
    /// By value rather than by reference, for the reason spelled out in
    /// array-stack.hpp: a reference into a stack lets a caller rewrite an element
    /// behind the structure's back.
    int top() const {
        // Throw when top_ is nullptr, otherwise return top_->value.
        if(size_ == 0) throw std::out_of_range("stack is empty");
        return top_->value;
    }

    /// Drops and frees every node.
    void clear() {
        // Walk the chain deleting as you go -- and save `next`
        // BEFORE deleting the node that holds it. Reset top_ and size_ afterwards.
        //
        // C#'s Clear() was two assignments and the GC took the chain. This is the
        // whole difference between a collector and a destructor, and it is worth
        // writing the loop rather than reaching for recursion: a recursive free on a
        // 100k-node chain is 100k stack frames, and linked-stack.test.cpp builds one
        // exactly that long.
        while (top_ != nullptr) {
            StackNode *next = top_->next;
            delete top_;
            top_ = next;
        }
        size_ = 0;
    }

    /// The contents, bottom first: index 0 is the oldest element, the last entry is
    /// the top.
    std::vector<int> to_vector() const {
        // The walk goes top-to-bottom but the result is defined
        // bottom-first, so fill it backwards: size_ is known, so make a
        // std::vector<int> of that size and assign to index size_ - 1, size_ - 2, ...
        // as you follow next. Pushing forwards and std::reverse-ing afterwards also
        // works and costs a second pass for no reason.
        //
        // Careful with the unsigned index: on an empty stack `size_ - 1` is not -1,
        // it is the largest std::size_t there is.
        std::vector<int> rs(size_);
        rs.reserve(size_);
        StackNode *temp = top_;
        size_t i = 0;
        while(i < size_) {
            rs[size_ - 1 - i] = temp->value;
            temp = temp->next;
            i++;
        }
        return rs;
    }

    /// Whether `value` is anywhere on the stack. O(n).
    bool contains(int value) const {
        // Walk from top_ comparing values; false once you run off
        // the end. Order does not matter for an answer this shape.
        StackNode *temp = top_;
        size_t i = 0;
        while(i < size_) {
            if(temp->value == value) return true;
            temp = temp->next;
            i++;
        }
        return false;
    }

private:
    /// The top of the stack, or nullptr when empty. The only pointer needed.
    StackNode *top_ = nullptr;

    /// Kept as a field rather than counted on demand: walking the chain to answer
    /// size() would make an O(1) question O(n), and push and pop already know which
    /// way the number moved.
    std::size_t size_ = 0;
};

} // namespace dsa
