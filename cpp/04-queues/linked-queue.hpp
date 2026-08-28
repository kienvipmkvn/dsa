// Queue (linked-node-backed)  [structure]
//
// One node per element, and two pointers -- one at each end, because a queue is used
// at each end:
//
//     head_ -> [10|*] -> [20|*] -> [30|/] <- tail_
//              front                back
//
// enqueue appends after tail_; dequeue removes head_. Both are pure pointer moves,
// so unlike CircularQueue there is no grow, no copy, no modulo, and no worst case
// hiding behind an "amortised": every operation costs the same as every other one.
//
// This is where tail_ finally earns its keep. LinkedStack deleted it, because a
// stack only ever touches one end and a pointer to the far end would have been
// bookkeeping in service of nothing. A queue touches both ends, and without tail_
// every enqueue would walk the whole chain to find the last node -- O(n) per
// element, which is the naive-array problem again, arrived at from the other side.
//
// Notice which end got which job. The chain runs front to back, so dequeue (remove
// at head_) only reads head_->next, while enqueue (append at tail_) only writes
// tail_->next. Reverse the assignment -- head at the back, tail at the front -- and
// dequeue would need the node *before* tail_, which a singly linked chain cannot
// give you without walking it. The direction of the arrows decides which end is
// cheap, and exactly one arrangement makes both cheap.
//
// The classic bug: the tail that outlives the queue
// -------------------------------------------------
// dequeue the last element and head_ becomes nullptr. If tail_ is not nulled at the
// same moment it still points at the node that was just removed -- and in C++ that
// node has also just been deleted. The next enqueue takes the tail_ branch and
// writes tail_->next through a dangling pointer.
//
// In C# the same bug loses elements silently. Here it is undefined behaviour: it
// usually appears to work, because the freed memory has not been reused yet, right
// up until it does not. Build the test with the address sanitizer to see it for what
// it is:
//
//     clang++ -std=c++20 -Wall -Wextra -fsanitize=address 04-queues\linked-queue.test.cpp -o t.exe
//
// It is a one-line fix and it is invisible until you drain a queue completely and
// then reuse it, which is exactly what the "drain then refill" cases do -- in the
// shared suite and again in linked-queue.test.cpp. A queue that is only ever partly
// drained will never show you this.
//
// Array or linked, then? Almost always array, for the reasons linked-stack.hpp
// listed: one allocation per element instead of one per doubling, and elements
// scattered wherever the allocator put them instead of adjacent in memory. The
// linked version earns its place when a single grow-sized copy would be unacceptable
// (a hard real-time deadline), or when nodes are shared with another structure and
// cannot be copied at all.
//
// Time:  enqueue / dequeue / front / size   O(1) worst case, no amortising
//        to_vector / contains               O(n)
// Space: O(n), value + one pointer per element, one allocation -- and one delete --
//        each. linked-queue.test.cpp prints the per-element byte comparison against
//        the ring buffer.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

/// One element's box.
///
/// Its own type rather than a reuse of StackNode from the previous chapter: the two
/// happen to have identical fields today, and coupling two chapters together over a
/// coincidence is how you end up unable to change either.
struct QueueNode {
    int value;
    QueueNode *next = nullptr;

    explicit QueueNode(int v) : value(v) {}
};

class LinkedQueue {
public:
    LinkedQueue() = default;

    ~LinkedQueue() {
        // A destructor must never let an exception escape -- the runtime calls
        // std::terminate if one does, during stack unwinding. The finished clear()
        // cannot throw, so it is safe to call directly.
        clear();
    }

    // Copying is disabled: the default copy would duplicate head_ and tail_ and hand
    // two queues the same nodes, so both would delete them.
    LinkedQueue(const LinkedQueue &) = delete;
    LinkedQueue &operator=(const LinkedQueue &) = delete;

    std::size_t size() const { return size_; }

    bool empty() const { return size_ == 0; }

    /// Adds `value` at the back. O(1), always -- no grow, no copy, no amortising.
    void enqueue(int value) {
        // Allocate a node with `new QueueNode(value)`. Then two
        // cases, and they really are two:
        //
        //   empty queue   -- head_ and tail_ both become the new node. There is no
        //                    predecessor to link it to; it is the whole chain.
        //   non-empty     -- tail_->next = node, then tail_ = node. In that order:
        //                    the assignment to tail_ destroys the pointer the first
        //                    line needs.
        //
        // Bump size_ either way. Test the emptiness with head_ (or size_), not with
        // tail_ -- if tail_ has been left dangling by a buggy dequeue, testing it
        // here hides the bug in the one place it would otherwise be obvious.

        QueueNode *node = new QueueNode(value);
        if(size_ == 0){
            head_ = tail_ = node;
        }
        else{
            tail_->next = node;
            tail_ = node;
        }
        size_++;
    }

    /// Removes and returns the front element. O(1). Throws std::out_of_range when empty.
    int dequeue() {
        // Throw std::out_of_range when empty. Otherwise:
        //
        //   1. remember the node head_ points at, and its value;
        //   2. move head_ to that node's next;
        //   3. if head_ is now nullptr, set tail_ to nullptr as well;
        //   4. delete the remembered node;
        //   5. drop size_ and return the remembered value.
        //
        // Step 3 is the line this whole file is about -- see the header for what the
        // next enqueue does if you skip it. Step 4 is the line C# does not have at
        // all: there the garbage collector takes the unreferenced node, here you say
        // so. Read the value out before the delete, obviously; reading through a
        // pointer you have just freed is the same bug in miniature.
        if (size_ == 0) throw std::out_of_range("");
        QueueNode *node = head_;
        head_ = head_->next;
        if (head_ == nullptr) tail_ = nullptr;
        size_--;
        int rs = node->value;
        delete node;
        return rs;
    }

    /// The front element, without removing it. O(1). Throws std::out_of_range when empty.
    ///
    /// Returns by value rather than by reference, matching CircularQueue so that the
    /// shared contract can treat the two identically.
    int front() const {
        // Same emptiness check as dequeue, then return head_->value
        // and change nothing. Note it reads head_, not tail_ -- the front is the end
        // things leave from.
        if (size_ == 0) throw std::out_of_range("");
        return head_->value;
    }

    /// Drops every element, deleting each node.
    void clear() {
        // Walk from head_ to the end, and for each node: remember
        // next FIRST, then delete the node, then move on to the remembered next.
        // Reading node->next after deleting node is a use-after-free that will
        // usually appear to work.
        //
        // Then null head_ and tail_ and zero size_. Both pointers: clearing head_
        // alone leaves exactly the dangling-tail state described in the header,
        // reached by a different route, and the "cleared queue is reusable" case
        // catches it the same way.
        //
        // This is also the loop C# does not have. There, Clear is two assignments and
        // the collector deals with the chain; here nothing else will.
        while (head_ != nullptr){
            QueueNode *node = head_->next;
            delete head_;
            head_ = node;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    /// The contents, front first.
    std::vector<int> to_vector() const {
        // size_ is known up front, so reserve(size_) once, then walk
        // from head_ following next, pushing each value. The chain is already in
        // front-to-back order, so this is a straight copy -- the one place
        // LinkedQueue has an easier job than LinkedStack, which had to fill its
        // result backwards.
        //
        // Walk until the pointer is null. Do not loop size_ times and trust the
        // count: if the two ever disagree you want the loop that dereferences a null
        // and crashes loudly, not the one that reads whatever it finds.
        QueueNode *temp = head_;
        std::vector<int> rs(size_);
        int i = 0;
        while (temp != nullptr){
            rs[i] = temp->value;
            temp = temp->next;
            i++;
        }
        return rs;
    }

    /// Whether `value` is anywhere in the queue. O(n).
    bool contains(int value) const {
        // The same walk, returning true on the first node whose
        // value matches, false when the walk reaches nullptr.
        QueueNode *temp = head_;
        while (temp != nullptr){
            if(temp->value == value) return true;
            temp = temp->next;
        }
        return false;
    }

private:
    /// The front of the queue -- the next element out. nullptr when empty.
    QueueNode *head_ = nullptr;

    /// The back of the queue -- the most recently enqueued node. nullptr when empty,
    /// and keeping that promise is the whole difficulty of this file.
    QueueNode *tail_ = nullptr;

    /// Kept as a field rather than counted on demand. Walking the chain to answer
    /// size() would make an O(1) question O(n), and every enqueue and dequeue already
    /// knows which way the number moved.
    std::size_t size_ = 0;
};

} // namespace dsa
