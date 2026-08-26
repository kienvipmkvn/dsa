// Singly Linked List  [structure]
//
// Each node points forward only:
//
//     head_ -> [10|*] -> [20|*] -> [30|/] <- tail_
//
// Having no back-pointer shows up in exactly two places: predecessor_of has to walk
// from the head to find the node in front of a given one (O(n)), which is what makes
// pop_back O(n) here; and reverse has to save the next node before overwriting the
// pointer to it, because once flipped there is no way back.
//
// Everything else -- insert_at, remove_at, index_of, to_vector, index validation --
// is inherited from LinkedListBase and shared with DoublyLinkedList.
//
// Time:  push_front / push_back / pop_front   O(1)
//        pop_back / at / insert_at / remove_at / index_of / reverse   O(n)
// Space: O(n), value + one pointer per element
#pragma once

#include <cstddef>

#include "linked-list-base.hpp"

namespace dsa {

/// A node with a forward pointer only.
///
/// `struct` rather than `class` only means members default to public -- there is no
/// other difference in C++, and no relation at all to C#'s value-type structs. This
/// is still a heap object reached through a pointer.
///
/// `SinglyNode *next` inside SinglyNode is legal even though the type is not
/// complete yet: a pointer to a type is always a known size.
struct SinglyNode {
    int value;
    SinglyNode *next = nullptr;

    /// `explicit` stops the compiler quietly turning a stray int into a node.
    /// The `: value(v)` part is the member initialiser list -- it initialises the
    /// member directly instead of default-initialising then assigning.
    explicit SinglyNode(int v) : value(v) {}
};

class SinglyLinkedList final : public LinkedListBase<SinglyNode> {
public:
    /// Reverses the chain in place. O(n) time, O(1) extra space.
    void reverse() override {
        // The classic three-pointer walk:
        //
        //     previous = nullptr, current = head_
        //     while current != nullptr:
        //         next = current->next      <- save it BEFORE you overwrite it
        //         current->next = previous  <- flip
        //         previous = current        <- shuffle both forward
        //         current = next
        //
        // When the loop ends `previous` is the old last node, so tail_ = the old
        // head_ and head_ = previous. Skipping the saved `next` is the classic way to
        // lose the rest of your list -- and in C++ you do not lose it to the garbage
        // collector, you leak it.
        SinglyNode *curr = head_;
        SinglyNode *next;
        SinglyNode *prev = nullptr;

        while (curr != nullptr) {
            next = curr->next;
            curr->next = prev;
            prev = curr;
            curr = next;
        }

        std::swap(head_, tail_);
    }

protected:
    /// Splices `fresh` in after `previous` (nullptr = at the head), keeping head_
    /// and tail_ correct.
    void link_after(SinglyNode *previous, SinglyNode *fresh) override {
        // Two cases, then one shared fix-up:
        //   previous == nullptr -> fresh->next = head_; head_ = fresh;
        //   otherwise           -> fresh->next = previous->next; previous->next = fresh;
        // and afterwards, if fresh->next == nullptr then fresh is the new tail_.
        // Order matters: read the pointer you are about to overwrite first.
        if (previous == nullptr){
            fresh->next = head_;
            head_ = fresh;
        }
        else{
            fresh->next = previous->next;
            previous->next = fresh;
        }

        if (fresh->next == nullptr){
            tail_ = fresh;
        }
    }

    /// Unhooks `node`, whose predecessor is `previous` (nullptr = it is the head).
    /// Does not free it -- remove_at does that, so this stays symmetric with
    /// link_after, which does not allocate.
    void unlink_after(SinglyNode *previous, SinglyNode *node) override {
        // Route the chain around node:
        //   previous == nullptr -> head_ = node->next;
        //   otherwise           -> previous->next = node->next;
        // then, if node was the tail (node->next == nullptr), previous becomes the
        // new tail_ -- which is nullptr when the list just went empty, exactly right.
        // Finally set node->next = nullptr so the detached node no longer points
        // into a list it is not part of.
        if (previous == nullptr){
            head_ = node->next;
        }
        else{
            previous->next = node->next;
        }

        if(node->next == nullptr){
            tail_ = previous;
        }

        node->next = nullptr;
    }

    /// The node in front of `node`. No back-pointer exists, so this is a walk -- the
    /// position is already known, which is why the base hands it over.
    SinglyNode *predecessor_of(SinglyNode *node, std::size_t index) const override {
        // index == 0 means node is the head, so there is no
        // predecessor -- return nullptr. Otherwise node_at(index - 1) is it.
        (void)node;
        if(index == 0){
            return nullptr;
        }
        return node_at(index - 1);
    }
};

} // namespace dsa
