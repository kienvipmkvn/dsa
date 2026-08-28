// Queue (circular buffer)  [structure]
//
// A queue is the other restriction. A stack said "add and remove at the same end";
// a queue says "add at one end, remove at the other". First in, first out. That one
// word of difference is much more expensive than it looks: a stack only ever touches
// the end an array is already good at, and a queue touches both. Removing at the
// front of a plain buffer means shifting every surviving element down a slot, which
// is O(n) per element, and a naive queue of a million things spends its life doing
// memmove.
//
// The trick, in one sentence: when you remove the front element, do not move the
// other elements down -- move the front.
//
// So the queue keeps a buffer and an index saying where the live elements start.
// They occupy size_ slots beginning at head_, and when that run walks off the end of
// the buffer it continues at slot 0. The buffer is a ring:
//
//     data_:  [ ][ ][30][40][50][ ][ ][ ]      head_ = 2, size_ = 3
//                    ^           ^
//                    front       back      next enqueue writes here --^
//
// After three dequeues and four enqueues the run has wrapped:
//
//     data_:  [80][90][ ][ ][ ][ ][60][70]     head_ = 6, size_ = 4
//              ^                    ^
//              back                 front     reading order: 60 70 80 90
//
// Every index is computed modulo capacity_, which is what turns "walked off the end"
// into "started again at 0". enqueue writes at (head_ + size_) % capacity_; dequeue
// reads head_ and advances it to (head_ + 1) % capacity_. Neither touches any other
// element, so both are O(1) -- the same guarantee ArrayStack had, now at both ends.
//
// Full versus empty: the classic bug
// ----------------------------------
// The tempting design is two indices, head_ and tail_, and no count. It fails, and
// it fails in a specific way worth knowing. When the queue is empty, head_ == tail_.
// When it is completely full the back has wrapped all the way around and
// head_ == tail_ again. The two states are indistinguishable from the indices alone,
// so the queue either reports full when it is empty or silently overwrites its
// oldest element. There are exactly three ways out:
//
//   1. Keep a count. size_ is the source of truth and head_ plus size_ gives the
//      back. That is what this file does, and it is the only one of the three that
//      lets the buffer be 100% used.
//   2. Keep tail_ and deliberately waste one slot, so "full" means one gap left.
//      Saves eight bytes and puts every capacity assertion off by one.
//   3. Keep a separate is_full_ flag. Two sources of truth that must agree. Do not.
//
// The other classic bug lives in grow(). A wrapped queue is not in buffer order, so
// copying the old buffer slot for slot into the new one preserves the *storage*
// layout and destroys the *reading* order -- the queue comes back with its two runs
// swapped. grow() has to copy logically, front first, and reset head_ to 0. The case
// that catches it is the one that deliberately wraps before growing; a queue that
// only ever grows before its first dequeue passes everything else in the suite.
//
// Time:  enqueue amortised O(1) (worst case O(n) on a grow), dequeue / front O(1)
//        to_vector / contains O(n)
// Space: O(capacity_) -- one int per slot, plus the head index
//
// ---------------------------------------------------------------------------
// Chapter note: why there is no QueueBase, and no composition either
// ---------------------------------------------------------------------------
// Same answer as the stacks chapter. This file does modular arithmetic on a buffer,
// linked-queue.hpp does pointer surgery, and they have not one line in common -- so
// there is nothing for a base class to own. C# still gave them a shared interface,
// because its test base needed a named type to speak about; queue-contract.hpp is a
// template and needs no declared relationship at all.
//
// The stacks chapter also had a composition item -- MinStack, built out of two
// ArrayStacks. The candidate here would be Deque, and it does not work, which is
// worth understanding because it is the rule for when composition applies. MinStack
// could hold a stack because it needs *less* than ArrayStack already exposes. Deque
// needs *more*: pushing at the front means moving head_ backwards, and head_ is
// exactly what a queue's restriction hides. You can build a narrower structure out
// of a wider one, never the reverse.
//
// Which suggests the reverse, and it is true: CircularQueue is Deque with half its
// methods deleted, and a production library would write the deque and define the
// queue as an adaptor over it. That is precisely what std::queue is -- a wrapper
// over std::deque with the extra ends hidden. This file is written longhand for the
// same reason ArrayStack did not wrap DynamicArray: the index arithmetic is what is
// being practised, and it is easier to meet with one moving end than with two.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

class CircularQueue {
public:
    CircularQueue() = default;

    ~CircularQueue() {
        // One `delete[]`, and note it is NOT clear() -- clear keeps the buffer, the
        // destructor is the one place that actually gives it back. `delete[] nullptr`
        // is explicitly safe, so the never-used case needs no special handling.
        delete[] data_;
    }

    // Copying is disabled: the default copy would duplicate the data_ pointer and
    // hand two queues the same buffer, so both would free it. See
    // cpp\notes\special-members.cpp.
    CircularQueue(const CircularQueue &) = delete;
    CircularQueue &operator=(const CircularQueue &) = delete;

    std::size_t size() const { return size_; }

    /// Slots available before the next grow. LinkedQueue has no such concept, which
    /// is why this is not in the shared contract -- but the growth sequence, and the
    /// fact that a queue at steady state stops allocating entirely, are real
    /// properties of this implementation and circular-queue.test.cpp pins both down.
    std::size_t capacity() const { return capacity_; }

    bool empty() const { return size_ == 0; }

    /// Adds `value` at the back. Amortised O(1).
    void enqueue(int value) {
        // If size_ == capacity_, grow() first -- which also covers
        // the fresh-buffer case, so by the time you compute an index capacity_ is at
        // least 1 and the modulo cannot divide by zero. Then write into slot
        // (head_ + size_) % capacity_ and bump size_.
        //
        // Read that index slowly. head_ is where the front is and size_ slots are in
        // use, so head_ + size_ is the first free slot -- and the modulo is what
        // makes "first free slot" mean anything once the run has passed the end of
        // the buffer. head_ does not move here. Only dequeue moves head_.
        if (size_ == capacity_) grow();
        data_[(head_ + size_) % capacity_] = value;
        size_++;
    }

    /// Removes and returns the front element. O(1). Throws std::out_of_range when empty.
    int dequeue() {
        // Throw std::out_of_range when empty. Otherwise read
        // data_[head_], advance head_ to (head_ + 1) % capacity_, drop size_ by one,
        // return the value.
        //
        // The point of the structure is what is *not* here: no loop, no shifting,
        // nothing proportional to size_. Compare with DynamicArray::remove_at(0),
        // which did all three.
        //
        // Nothing is freed here either. The vacated slot keeps its old value until
        // some later enqueue wraps around and overwrites it -- harmless for ints, and
        // worth noticing that it would not be harmless for a type with a destructor,
        // which is why std::deque has real work to do at this line and this does not.
        if (size_ == 0) throw std::out_of_range("");
        int rs = data_[head_];
        head_ = (head_ + 1) % capacity_;
        size_--;
        return rs;
    }

    /// The front element, without removing it. O(1). Throws std::out_of_range when empty.
    ///
    /// Returns by value, not by reference -- deliberately, and unlike the linked
    /// list's front() and back() from chapter 2. A reference into a ring buffer stays
    /// valid only until the next grow reallocates it, and all three queues agree on
    /// this so the shared contract can treat them identically.
    int front() const {
        // Same emptiness check as dequeue, then return data_[head_]
        // and change nothing.
        if (size_ == 0) throw std::out_of_range("");
        return data_[head_];
    }

    /// Drops every element. Keeps the buffer.
    void clear() {
        // size_ = 0, and put head_ back to 0 as well.
        //
        // Strictly, leaving head_ where it is would also be correct: an empty ring
        // can start anywhere and the next enqueue would work from there. Resetting is
        // the better habit anyway, because it makes a cleared queue indistinguishable
        // from a fresh one, and a state you cannot distinguish is a state you cannot
        // get wrong.
        //
        // Deliberately not freeing: see the note at the top of the file.
        size_ = 0;
        head_ = 0;
    }

    /// The contents, front first: index 0 is the element dequeue would return next,
    /// and the last entry is the most recently enqueued. That is both the order they
    /// will come out in and the order they went in -- a coincidence only a queue
    /// enjoys, since for a stack those two orders were opposites.
    std::vector<int> to_vector() const {
        // size_ is known up front, so reserve(size_) once, then walk
        // logical positions rather than slots: data_[(head_ + i) % capacity_] for i
        // from 0 to size_ - 1.
        //
        // This is the only place the difference between the two orders is visible,
        // and it is the loop the rest of the file is a variation on -- contains walks
        // it looking for a value, grow walks it copying into a bigger buffer.
        std::vector<int> rs(size_);
        for (size_t i = 0; i < size_; i++) {
            rs[i] = data_[(head_ + i) % capacity_];
        }
        return rs;
    }

    /// Whether `value` is anywhere in the queue. O(n), and not something real queue
    /// code should want -- it is here so the tests can check that clear and dequeue
    /// actually let go of what they claim to.
    bool contains(int value) const {
        // The same walk as to_vector, returning true on the first
        // match. Live range only: running i from 0 to capacity_ - 1 instead would
        // find values that were dequeued ages ago and are still lying in vacated
        // slots, which is the bug the "dequeued value is gone" case is looking for.
        for (size_t i = 0; i < size_; i++) {
            if (value == data_[(head_ + i) % capacity_]) return true;
        }
        return false;
    }

private:
    /// Allocates a bigger buffer, copies the live elements over, frees the old one.
    void grow() {
        // New capacity is 1 when capacity_ is 0, otherwise
        // capacity_ * 2. Allocate it, copy element by element in *logical* order --
        // fresh[i] = data_[(head_ + i) % capacity_] -- then delete[] the old data_,
        // point data_ at the new buffer, update capacity_, and set head_ to 0.
        //
        // Copy before you free; the order is the whole difference between this and a
        // use-after-free.
        //
        // Setting head_ to 0 is not tidying up. You have just moved the front to slot
        // 0 by construction, so leaving head_ pointing wherever it used to be makes
        // every later read start in the middle of nowhere.
        //
        // A single block copy is not enough here, unlike in ArrayStack: a wrapped
        // queue is two separate runs in the buffer, so std::copy either preserves the
        // wrong order or turns into two calls with three indices to get right. The
        // element loop is slower and obviously correct. Write that one.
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
