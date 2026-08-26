// Doubly Linked List  [structure]
//
// Same chain, one extra pointer per node running the other way:
//
//     head_ -> [/|10|*] <-> [*|20|*] <-> [*|30|/] <- tail_
//
// What the back-pointer buys:
//   * predecessor_of is a field read instead of a walk, so remove_at on a node you
//     already hold -- and therefore pop_back -- is O(1) rather than O(n).
//   * node_at can start from whichever end is nearer, halving the average walk.
//     Still O(n): half of n is n.
//   * You can walk backwards, which to_vector_reversed does and the tests use to
//     prove every prev pointer really was maintained. A doubly linked list that is
//     only ever read forwards can hide a broken back-chain for a long time.
//
// What it costs: one extra pointer per node, and every insert/remove now has twice
// as many pointers to get right -- including the ones on the *neighbours*.
//
// Time:  push_front / push_back / pop_front / pop_back   O(1)
//        at / insert_at / remove_at / index_of / reverse O(n)
// Space: O(n), value + two pointers per element
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "linked-list-base.hpp"

namespace dsa {

/// A node pointing at both neighbours.
struct DoublyNode {
    int value;
    DoublyNode *next = nullptr;
    DoublyNode *prev = nullptr;

    explicit DoublyNode(int v) : value(v) {}
};

class DoublyLinkedList final : public LinkedListBase<DoublyNode> {
public:
    /// Reverses the chain in place. O(n) time, O(1) extra space.
    void reverse() override {
        // With back-pointers there is no need to save `next`
        // separately -- after the swap it is sitting in prev:
        //
        //     current = head_
        //     while current != nullptr:
        //         std::swap(current->next, current->prev)
        //         current = current->prev      <- the OLD next, post-swap
        //
        // Then std::swap(head_, tail_). Reversing by copying values around instead
        // would also work and would be simpler; it is not what a linked list is for,
        // and it writes to data rather than to pointers.
        DoublyNode *current = head_;

        while (current != nullptr){
            std::swap(current->next, current->prev);
            current = current->prev;
        }

        std::swap(head_, tail_);
    }

    /// Copies the values out tail first. Has no counterpart on the singly linked
    /// list, which cannot do this at all without reversing first -- that is what the
    /// extra pointer is for. The tests call it after every mutation to check the back
    /// chain still mirrors the forward one.
    std::vector<int> to_vector_reversed() const {
        // Same shape as the inherited to_vector, but start at tail_
        // and follow ->prev.
        std::vector<int> rs;
        rs.reserve(size_);
        DoublyNode *curr = tail_;

        while (curr != nullptr){
            rs.push_back(curr->value);
            curr = curr->prev;
        }
        return rs;
    }

protected:
    /// Splices `fresh` in after `previous` (nullptr = at the head), keeping head_,
    /// tail_ and every prev correct.
    void link_after(DoublyNode *previous, DoublyNode *fresh) override {
        // The forward half is identical to SinglyLinkedList:
        //   previous == nullptr -> fresh->next = head_; head_ = fresh;
        //   otherwise           -> fresh->next = previous->next; previous->next = fresh;
        // then the backward half, which is the whole difference:
        //   fresh->prev = previous;
        //   fresh->next == nullptr -> fresh is the new tail_
        //   otherwise              -> fresh->next->prev = fresh   (the node now behind
        //                             fresh must point back at it, not at previous)
        // Forgetting that last line is the most common bug in this structure: walking
        // forwards still works perfectly, backwards is quietly wrong.
        if(previous == nullptr){
            fresh->next = head_;
            head_ = fresh;
        }
        else{
            fresh->next = previous->next;
            previous->next = fresh;
        }

        fresh->prev = previous;
        if(fresh->next == nullptr){
            tail_ = fresh;
        }
        else{
            fresh->next->prev = fresh;
        }
    }

    /// Unhooks `node`, whose predecessor is `previous` (nullptr = it is the head).
    void unlink_after(DoublyNode *previous, DoublyNode *node) override {
        // Forward, as in the singly list:
        //   previous == nullptr -> head_ = node->next;  else previous->next = node->next;
        // Backward:
        //   node->next == nullptr -> tail_ = previous;  else node->next->prev = previous;
        // Then detach node completely -- both node->next and node->prev to nullptr.

        if(previous == nullptr){
            head_ = node->next;
        }
        else{
            previous->next = node->next;
        }

        if(node->next == nullptr){
            tail_ = previous;
        }
        else{
            node->next->prev = previous;
        }
        node->prev = node->next = nullptr;
    }

    /// The node in front of `node` -- one field read, no walk. `index` is unused
    /// here, which is precisely the point.
    DoublyNode *predecessor_of(DoublyNode *node, std::size_t index) const override {
        // Return node->prev.
        (void)index;
        return node->prev;
    }

    /// The node at `index`, walking in from the nearer end.
    DoublyNode *node_at(std::size_t index) const override {
        // Reject index >= size_ as the base does, then:
        //   index <= size_ / 2 -> walk ->next forwards from head_ (index steps)
        //   otherwise          -> walk ->prev backwards from tail_ (size_ - 1 - index steps)
        // Same big-O as the base version, half the steps on average. Worth writing so
        // the difference between the two structures is visible in the code and not
        // only in the comments.
        if(index >= size_){
            throw std::out_of_range("invalid index");
        }

        DoublyNode *rs;
        if(index <= size_ / 2){
            rs = head_;
            for (size_t i = 0; i < index; i++) {
                rs = rs->next;
            }
        }
        else {
            rs = tail_;
            for (size_t i = size_ - 1; i > index; i--) {
                rs = rs->prev;
            }
        }
        return rs;
    }
};

} // namespace dsa
