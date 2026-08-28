// Double-Ended Queue  [structure]
//
// A ring buffer where both ends move, in both directions. Add or remove at the
// front, add or remove at the back, all four in O(1):
//
//     data_:  [ ][ ][30][40][50][ ][ ][ ]      head_ = 2, size_ = 3
//                 ^  ^           ^  ^
//     push_front -+  front       back +- push_back
//                    pop_front   pop_back
//
// The storage is exactly CircularQueue's -- a buffer, a head index, a size -- and
// three of the four operations are ones you have already written. push_back is
// enqueue. pop_front is dequeue. front() is front(). What is new is the pair that
// works the other way, and one of them is the only genuinely new arithmetic in this
// chapter.
//
// Moving the head backwards
// -------------------------
// push_front has to put an element *before* the current front, so head_ moves down
// one -- and from slot 0 it moves down to the last slot in the buffer:
//
//     head_ = 0:    [30][40][ ][ ][ ][ ][ ][ ]
//     push_front:   [30][40][ ][ ][ ][ ][ ][20]     head_ = 7, size_ = 3
//
// In C# that line is written head = (head - 1 + capacity) % capacity, because C#'s %
// keeps the sign of its left operand and (0 - 1) % 8 is -1 rather than 7. Here it is
// worse, and it is worth being precise about why:
//
//     head_ is std::size_t, which is UNSIGNED. head_ - 1 at head_ == 0 does not give
//     -1 and does not give an error. It gives 18446744073709551615, because unsigned
//     arithmetic wraps around modulo 2^64. Adding capacity_ to that wraps it again.
//     The C# expression compiles here and is wrong here.
//
// So write it as a conditional that never leaves the valid range in the first place:
//
//     head_ = (head_ == 0 ? capacity_ : head_) - 1;
//
// That is the same unsigned wraparound that made `npos` a useful sentinel in the
// linked list chapter, met from the other side: there it was a feature, here it is
// the trap. Any time a size_t is about to be decremented, ask what it does at zero.
//
// pop_back is the easier of the two: the last element lives at
// (head_ + size_ - 1) % capacity_, so read it and drop size_ by one. head_ does not
// move at all -- the back is not a stored index, it is a fact about head_ and size_,
// which is the same reason CircularQueue needed no tail_. Note that size_ - 1 has
// the same unsigned hazard when size_ is 0, which is why the emptiness check comes
// first rather than being an afterthought.
//
// A deque is both other structures at once
// ----------------------------------------
// push_back + pop_front is a queue, which is why this class exposes enqueue and
// dequeue and runs the entire shared suite unmodified. push_back + pop_back is a
// stack. That is not a coincidence or a party trick: it is why std::stack and
// std::queue are both thin adaptors over std::deque rather than classes of their
// own. The three-line adaptor at the bottom of this file is, near enough, what the
// standard library actually does.
//
// It also means a deque is what you reach for when you do not yet know which end you
// will need -- sliding-window problems, work-stealing schedulers (own work off one
// end, thieves take from the other), undo/redo pairs, and any bounded history buffer
// that discards from the front as it grows at the back.
//
// The classic bug: the two ends disagreeing about a wrap. push_front from slot 0 and
// pop_back when the run has wrapped are the two places the arithmetic can be off by
// one in opposite directions, and neither shows up in a case that only uses one end.
// The suite catches it two ways: deque.test.cpp passes a stricter `match` so that
// *every* shared case round-trips an element through both ends, and its own mixed
// traffic case drives all four operations at random until the ring has wrapped many
// times over.
//
// Time:  push_front / push_back amortised O(1); pop_front / pop_back / front / back
//        / size O(1)
//        to_vector / contains O(n)
// Space: O(capacity_) -- one int per slot, plus the head index
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

class Deque {
public:
    Deque() = default;

    ~Deque() {
        // One `delete[]`, same as CircularQueue: clear() keeps the buffer, the
        // destructor is the one place that gives it back.
        delete[] data_;
    }

    // Copying is disabled: the default copy would duplicate the data_ pointer and
    // hand two deques the same buffer, so both would free it.
    Deque(const Deque &) = delete;
    Deque &operator=(const Deque &) = delete;

    std::size_t size() const { return size_; }

    /// Slots available before the next grow. Same policy as CircularQueue.
    std::size_t capacity() const { return capacity_; }

    bool empty() const { return size_ == 0; }

    // ------------------------------------------------------------------
    // The four ends
    // ------------------------------------------------------------------

    /// Adds `value` at the back. Amortised O(1).
    void push_back(int value) {
        // Identical to CircularQueue::enqueue: grow() if
        // size_ == capacity_, write into (head_ + size_) % capacity_, bump size_.
        // head_ does not move.
        if (size_ == capacity_) grow();
        data_[(head_ + size_) % capacity_] = value;
        size_++;
    }

    /// Adds `value` at the front. Amortised O(1).
    void push_front(int value) {
        // grow() first if size_ == capacity_ -- as with push_back,
        // that is also what guarantees capacity_ is non-zero before you touch it.
        //
        // Then move head_ back one slot, wrapping from 0 round to capacity_ - 1.
        // Write it as head_ = (head_ == 0 ? capacity_ : head_) - 1, NOT as the C#
        // expression with + capacity_ -- see the note at the top of the file for what
        // unsigned arithmetic does to that. Write the value into the slot head_ now
        // names, and bump size_.
        //
        // Order matters and only one order works: move the head first, then write.
        // Writing before moving puts the value in the slot the *old* front occupies.
        if (size_ == capacity_) grow();
        data_[(head_ == 0 ? capacity_ : head_) - 1] = value;
        head_ = (head_ == 0 ? capacity_ : head_) - 1;
        size_++;
    }

    /// Removes and returns the front element. O(1). Throws std::out_of_range when empty.
    int pop_front() {
        // Identical to CircularQueue::dequeue: throw
        // std::out_of_range when empty, read data_[head_], advance head_ to
        // (head_ + 1) % capacity_, drop size_.
        if(size_ == 0) throw std::out_of_range("");
        int rs = data_[head_];
        head_ = (head_ + 1) % capacity_;
        size_--;
        return rs;
    }

    /// Removes and returns the back element. O(1). Throws std::out_of_range when empty.
    int pop_back() {
        // Throw std::out_of_range when empty -- and do it first,
        // because (head_ + size_ - 1) with size_ == 0 is the unsigned trap again.
        // Otherwise read the last slot, (head_ + size_ - 1) % capacity_, drop size_
        // by one, and return what you read.
        //
        // head_ is not involved. Shortening the run from the back is entirely a
        // matter of size_, which is the payoff for storing a size instead of a tail
        // index: the back moves for free.
        if(size_ == 0) throw std::out_of_range("");
        int rs = data_[(head_ + size_ - 1) % capacity_];
        size_--;
        return rs;
    }

    /// The front element, without removing it. O(1). Throws std::out_of_range when empty.
    int front() const {
        // Emptiness check, then data_[head_].
        if(size_ == 0) throw std::out_of_range("");
        return data_[head_];
    }

    /// The back element, without removing it. O(1). Throws std::out_of_range when empty.
    int back() const {
        // Emptiness check, then the same last-slot index pop_back
        // computes, without touching size_.
        if(size_ == 0) throw std::out_of_range("");
        return data_[(head_ + size_ - 1) % capacity_];
    }

    // ------------------------------------------------------------------
    // The queue adaptor -- a deque with the extra ends left unused
    // ------------------------------------------------------------------
    //
    // Written out rather than stubbed: these are the adaptor, and the adaptor is the
    // point being made, not an exercise. std::queue is two lines exactly like these
    // over a std::deque it holds as a member.

    void enqueue(int value) { push_back(value); }

    int dequeue() { return pop_front(); }

    // ------------------------------------------------------------------
    // Bookkeeping
    // ------------------------------------------------------------------

    /// Drops every element. Keeps the buffer.
    void clear() {
        // size_ = 0 and head_ = 0, exactly as CircularQueue::clear.
        size_ = head_ = 0;
    }

    /// The contents, front first.
    std::vector<int> to_vector() const {
        // reserve(size_), then data_[(head_ + i) % capacity_] for i
        // from 0 to size_ - 1. The same logical walk as CircularQueue::to_vector -- a
        // deque whose front has wrapped backwards past 0 is no different to read than
        // a queue whose back has wrapped forwards past the end.
        std::vector<int> rs(size_);
        for (size_t i = 0; i < size_; i++) {
            rs[i] = data_[(head_ + i) % capacity_];
        }
        return rs;
    }

    /// Whether `value` is anywhere in the deque. O(n).
    bool contains(int value) const {
        // The same walk, returning true on the first match. Live
        // range only: pop_back and pop_front both leave their value sitting in a slot
        // that is no longer part of the run.
        for (size_t i = 0; i < size_; i++) {
            if (value == data_[(head_ + i) % capacity_]) return true;
        }
        return false;
    }

private:
    /// Allocates a bigger buffer, copies the live elements over, frees the old one.
    void grow() {
        // Identical to CircularQueue::grow -- 1 when capacity_ is 0,
        // otherwise double it; copy in logical order with
        // fresh[i] = data_[(head_ + i) % capacity_]; delete[] the old buffer; update
        // data_ and capacity_; set head_ to 0.
        //
        // A deque reaches a grow from push_front as well as push_back, so it hits the
        // wrapped case far sooner than a queue does: the second push_front into a
        // fresh deque already has the run split across the end of the buffer. If
        // grow() copies slot for slot, this is where it shows.
        if (capacity_ == 0){
            data_ = new int[1];
            capacity_ = 1;
        }
        else{
            int *newArr = new int[capacity_ * 2];
            for (size_t i = 0; i < size_; i++) {
                newArr[i] = data_[(head_ + i) % capacity_];
            }
            head_ = 0;
            delete[] data_;
            data_ = newArr;
            capacity_*=2;
        }
    }

    int *data_ = nullptr;

    /// The slot holding the front element. Meaningless while size_ is 0.
    std::size_t head_ = 0;

    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace dsa
