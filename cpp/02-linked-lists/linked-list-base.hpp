// Linked List -- shared plumbing for the singly and doubly variants  [structure]
//
// A linked list stores each element in its own heap object (a "node") holding the
// value plus a pointer to the next node. Nothing is contiguous, so there is no
// buffer to grow and no amortised anything: inserting is O(1) *once you are holding
// the node to insert after*, but getting to that node costs a walk.
//
//   DynamicArray:  one allocation for many elements, index in O(1), insert O(n)
//   LinkedList:    one allocation per element,       index in O(n), insert O(1)
//
// Singly and doubly linked lists differ in exactly one thing: whether a node also
// points back at its predecessor. Everything else -- counting, walking, searching,
// index validation, the insert/remove *sequence* -- is identical, so it lives here
// once and the subclasses fill in only the pointer surgery:
//
//     LinkedListBase<NodeT>            this file: every public operation
//        |- SinglyLinkedList           next pointers only
//        |- DoublyLinkedList           next + prev pointers
//
// Time (n = size()):
//   size / empty / front / back / push_front / push_back / pop_front   O(1)
//   at / node_at / insert_at / remove_at / index_of / contains         O(n)
//   pop_back                                                          O(n) singly, O(1) doubly
// Space: O(n) nodes, one allocation each -- and one `delete` each, which is the part
//        the C# version never had to think about.
//
// ---------------------------------------------------------------------------
// New C++ syntax in this file, if you are arriving from DynamicArray
// ---------------------------------------------------------------------------
//   template <typename NodeT> class ...   a class TEMPLATE: not a class, a recipe the
//                                         compiler stamps out once per node type used.
//                                         C#'s generics are one compiled body that
//                                         works for any T; a template is a fresh body
//                                         per T, generated at compile time.
//   virtual void f();                     virtual function -- the call goes through the
//                                         object's actual type, like every C# method.
//                                         In C++ non-virtual is the DEFAULT.
//   virtual void f() = 0;                 "pure virtual": no body, subclass must supply
//                                         one. A class holding one is abstract.
//   void f() override;                    says "this overrides a base virtual" -- the
//                                         compiler errors if it does not. C#'s override.
//   virtual ~LinkedListBase();            virtual destructor: without it, deleting a
//                                         subclass through a base pointer runs only the
//                                         base destructor and leaks the rest.
//   class X final : public Base           `public` inheritance (the ": Base" you know
//                                         from C#) and `final` (C#'s sealed).
//   protected:                            visible to this class and its subclasses.
//   static constexpr std::size_t npos     a compile-time constant that belongs to the
//                                         class, not to any object. Same trick
//                                         std::string::npos uses for "not found".
//
// The full runnable tour of templates and virtuals lives in
// cpp\notes\templates-and-virtuals.cpp -- build and run that if any of the above is
// new. It is the sequel to cpp\notes\special-members.cpp.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

/// NodeT must supply: an `int value` member, a `NodeT *next` member, and a
/// constructor taking one int. Nothing enforces that -- a template only fails when
/// you actually instantiate it with a type that does not fit, and the error points
/// at the line inside the template, not at your type. (C++20 concepts exist to fix
/// exactly that; see the notes file.)
template <typename NodeT>
class LinkedListBase {
public:
    /// Returned by index_of when the value is absent. size_t is unsigned, so there is
    /// no -1 to hand back the way C# does -- the convention instead is the largest
    /// possible index, which can never be a real one.
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    LinkedListBase() = default;

    /// Virtual so `delete base_pointer` destroys the whole object. Every base class
    /// meant to be inherited from and deleted polymorphically needs this.
    virtual ~LinkedListBase() {
        // A destructor must never let an exception escape -- the runtime calls
        // std::terminate if one does, during stack unwinding. clear() throws while
        // it is still a stub, hence the guard. Delete the try/catch once clear() is
        // written; the finished version cannot throw.
        clear();
    }

    // Copying is disabled: the default copy would duplicate the head_/tail_ pointers
    // and hand two lists the same nodes, so both would delete them. Same reasoning
    // as DynamicArray -- see cpp\notes\special-members.cpp.
    LinkedListBase(const LinkedListBase &) = delete;
    LinkedListBase &operator=(const LinkedListBase &) = delete;

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    /// First value, as a reference you can assign through. Throws when empty.
    int &front() {
        if (head_ == nullptr) throw std::out_of_range("list is empty");
        return head_->value;
    }

    /// Last value. Throws when empty.
    int &back() {
        if (tail_ == nullptr) throw std::out_of_range("list is empty");
        return tail_->value;
    }

    /// Bounds-checked access by position -- O(n), because there is no arithmetic
    /// that jumps straight to element i, only a walk. Note there is no unchecked
    /// operator[] here: on a linked list it would have to walk anyway, so the check
    /// is free by comparison. That is why this one is named at() and not [].
    int &at(std::size_t index) { return node_at(index)->value; }

    /// Adds a new first element. O(1).
    void push_front(int value) { insert_at(0, value); }

    /// Adds a new last element. O(1), thanks to the tail_ pointer.
    void push_back(int value) { insert_at(size_, value); }

    /// Removes and returns the first element. Throws when empty. O(1).
    int pop_front() {
        if (empty()) throw std::out_of_range("list is empty");
        return remove_at(0);
    }

    /// Removes and returns the last element. Throws when empty.
    /// O(n) singly (the new tail has to be found by walking), O(1) doubly.
    int pop_back() {
        if (empty()) throw std::out_of_range("list is empty");
        return remove_at(size_ - 1);
    }

    /// Inserts `value` so it ends up at `index`. index == size() appends.
    /// Throws std::out_of_range past that.
    void insert_at(std::size_t index, int value) {
        // Reject index > size_ -- and note that catches a negative
        // int too: passing -1 converts to a colossal size_t, so one unsigned
        // comparison covers what C# needed two for. Then pick the node to insert
        // after:
        //     index == 0      -> nullptr  (new head)
        //     index == size_  -> tail_    (append -- O(1), no walk)
        //     otherwise       -> node_at(index - 1)
        // and finish with link_after(previous, new NodeT(value)) plus ++size_.

        if (index > size_){
            throw std::out_of_range("index is out of range");
        }
        NodeT *previous;
        if (index == 0){
            previous = nullptr;
        }
        else if (index == size_){
            previous = tail_;
        }
        else{
            previous = node_at(index - 1);
        }

        link_after(previous, new NodeT(value));
        size_++;
    }

    /// Removes the element at `index` and returns it.
    int remove_at(std::size_t index) {
        // node_at validates the index for you -- on an empty list
        // every index is out of range. Grab the node, ask predecessor_of for the one
        // in front of it, copy out node->value BEFORE unlinking, unlink_after the
        // pair, then `delete` the node (this is the line with no C# equivalent),
        // drop size_ by one, and return the saved value.
        if (index >= size_){
            throw std::out_of_range("index is out of range");
        }
        NodeT *node = node_at(index);
        int result = node->value;
        NodeT *prev = predecessor_of(node, index);
        unlink_after(prev, node);
        size_--;
        delete node;
        return result;
    }

    /// Position of the first `value`, or npos.
    std::size_t index_of(int value) const {
        // Walk from head_ counting as you go; return the index of
        // the first match, or npos after falling off the end.
        NodeT *node = head_;
        int i = 0;
        while(node != nullptr){
            if(node->value == value){
                return i;
            }
            i++;
            node = node->next;
        }
        return npos;
    }

    bool contains(int value) const { return index_of(value) != npos; }

    /// Removes the first `value`. Returns false if it was not there.
    bool remove(int value) {
        const std::size_t index = index_of(value);
        if (index == npos) return false;
        remove_at(index);
        return true;
    }

    /// Drops and frees every node.
    void clear() {
        // Walk the chain deleting as you go -- and save `next`
        // BEFORE deleting the node that holds it, because reading through a deleted
        // pointer is undefined behaviour that usually appears to work. Reset head_,
        // tail_ and size_ afterwards. C#'s Clear() was three assignments; this is
        // the whole difference between a GC and a destructor.
        NodeT *node = head_;
        while (node != nullptr) {
            NodeT *temp = node;
            node = node->next;
            delete temp;
        }
        size_ = 0;
        head_ = nullptr;
        tail_ = nullptr;
    }

    /// Copies the values out, head first.
    std::vector<int> to_vector() const {
        // size_ is known up front, so `reserve(size_)` once and
        // push_back as you walk.
        NodeT *node = head_;
        std::vector<int> rs;
        rs.reserve(size_);
        while (node != nullptr){
            rs.push_back(node->value);
            node = node->next;
        }
        return rs;
    }

    /// Reverses the list in place, relinking nodes rather than shuffling values.
    /// Pure virtual: the two do genuinely different work, so there is no sensible
    /// shared body -- and no way to forget to write one.
    virtual void reverse() = 0;

protected:
    // ---------------------------------------------------------------------
    // Hooks -- what actually differs between the two lists.
    // ---------------------------------------------------------------------

    /// Splices `fresh` into the chain directly after `previous`, or at the head when
    /// `previous` is nullptr. Must leave head_ and tail_ correct. Must NOT touch
    /// size_ -- insert_at does that, so the two can never disagree.
    virtual void link_after(NodeT *previous, NodeT *fresh) = 0;

    /// Removes `node` from the chain; `previous` is the node in front of it, or
    /// nullptr when `node` is the head. Must leave head_ and tail_ correct and clear
    /// the removed node's own pointers. Must NOT delete it (remove_at owns that) and
    /// must NOT touch size_.
    virtual void unlink_after(NodeT *previous, NodeT *node) = 0;

    /// The node in front of `node`, which sits at `index`, or nullptr when it is the
    /// head. The entire reason a doubly linked list exists: singly walks to find it,
    /// doubly reads one field.
    virtual NodeT *predecessor_of(NodeT *node, std::size_t index) const = 0;

    /// The node at `index`. Throws std::out_of_range when out of range.
    /// Virtual so DoublyLinkedList can start from whichever end is nearer.
    virtual NodeT *node_at(std::size_t index) const {
        // Reject index >= size_, then step ->next `index` times
        // from head_ and return where you land.
        if(index >= size_){
            throw std::out_of_range("invalid index");
        }
        NodeT *rs = head_;
        for (size_t i = 0; i < index; i++) {
            rs = rs->next;
        }
        return rs;
    }

    NodeT *head_ = nullptr;
    NodeT *tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace dsa
