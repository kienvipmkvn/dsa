// Dynamic Array (resizable)  [structure]
//
// Idea: a fixed-size heap buffer plus a count of how many slots are actually in
// use. Pushing into a full buffer allocates a bigger one, copies everything
// across, and frees the old one. Because each grow doubles the capacity, those
// expensive copies get rarer as the array gets larger -- the cost spread over n
// pushes is a constant, which is what "amortised O(1)" means. This is what
// std::vector does under the hood.
//
// Growth policy used here: capacity goes 0 -> 1 -> 2 -> 4 -> 8 -> ... The tests
// assert this exact sequence, so grow to `capacity_ == 0 ? 1 : capacity_ * 2`.
//
// Time:  push_back amortised O(1), worst case O(n) on a grow
//        pop_back / operator[] / size  O(1)
// Space: O(capacity)
#pragma once

#include <cstddef>
#include <stdexcept>

namespace dsa {

class DynamicArray {
public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    ~DynamicArray() {
        // TODO: release the buffer.
        delete[] data_;
    }

    // Copying is disabled so a half-finished implementation cannot double-free.
    // Implementing these properly (the "rule of three") is a good follow-up.
    DynamicArray(const DynamicArray &) = delete;
    DynamicArray &operator=(const DynamicArray &) = delete;

    /// Appends `value`, growing the buffer if it is full.
    void push_back(int value) {
        // TODO: if size_ == capacity_, grow() first, then store and bump size_.
        if(size_ == capacity_){
            grow();
        }

        data_[size_] = value;
        size_++;
    }

    /// Removes and returns the last element. Throws if empty.
    int pop_back() {
        // TODO: throw std::out_of_range when empty_, otherwise shrink size_ by
        // one and return the element that was sitting there. Do not free memory
        // here -- capacity stays put.

        if(empty()){
            throw std::out_of_range("array is empty");
        }

        int rs = data_[size_ - 1];
        size_--;
        return rs;
    }

    /// Unchecked access -- fast path, mirrors std::vector::operator[].
    int &operator[](std::size_t index) {
        // TODO: return the slot at `index`.
        return data_[index];
    }

    /// Bounds-checked access. Throws std::out_of_range past the end.
    int &at(std::size_t index) {
        // TODO: validate against size_ (not capacity_), then reuse operator[].

        if(index >= size_)
        {
            throw std::out_of_range("index out of range");
        }
        return data_[index];
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

private:
    /// Allocates a bigger buffer, moves the elements over, frees the old one.
    void grow() {
        // TODO: new capacity is 1 when capacity_ is 0, otherwise capacity_ * 2.
        //       allocate -> copy size_ elements -> delete[] the old data_ ->
        //       point data_ at the new buffer -> update capacity_.

        if(capacity_ == 0){
            capacity_ = 1;
            data_ = new int[1];
            return;
        }

        std::size_t newCap = capacity_*2;
        int *newData = new int[newCap];
        for(std::size_t i = 0; i < size_; i++){
            newData[i] = data_[i];
        }

        delete[] data_;
        data_ = newData;
        capacity_ = newCap;
    }

    int *data_;
    std::size_t size_;
    std::size_t capacity_;
};

} // namespace dsa
