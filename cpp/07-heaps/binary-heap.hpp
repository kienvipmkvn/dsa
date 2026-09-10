// Binary Heap (min + max)  [structure]
//
// A queue serves in arrival order. A heap serves in *value* order -- smallest first,
// or largest first -- and the surprise is that it does so without ever sorting
// anything. Nothing in this file produces a sorted vector, and after every operation
// the contents are still mostly jumbled. That is the whole trick: sorting n things
// costs O(n log n) and a heap refuses to pay it, because it only ever needs to know
// one element -- the next one out.
//
// The one rule
// ------------
// **Every node is at least as good as both of its children.** In a min-heap that
// means `parent <= left child` and `parent <= right child`, for every node that has
// them; in a max-heap it is `parent >= ` both. That is the heap property, and it is
// the only thing the structure ever maintains.
//
// Apply it repeatedly and the root wins outright: the root beats its children, which
// beat theirs, and so on down. So a min-heap's root is the smallest element in the
// whole collection, a max-heap's root is the largest -- which is why top() is O(1),
// and why pop() always hands back the root. Nowhere else in the array does anything
// like that hold.
//
// This file writes that rule as `precedes(above, below)` -- "may `above` sit directly
// above `below`?" -- so that one implementation covers both directions: MinFirst
// answers it with `<=`, MaxFirst with `>=`. Read "precedes" as "is allowed to be the
// parent of" everywhere below.
//
// The shape is a *complete* binary tree: every level full except possibly the last,
// which fills left to right. A tree that shape has no gaps, so it does not need
// pointers. Number the nodes in level order and the tree is just an array:
//
//              1                    data_:  [ 1][ 3][ 2][ 8][ 5][ 9][ 4]
//            /   \                  index:    0   1   2   3   4   5   6
//           3     2
//          / \   / \                parent of i  =  (i - 1) / 2
//         8   5 9   4               left  child  =  2 * i + 1
//                                   right child  =  2 * i + 2
//
// That is a min-heap: 1 <= 3 and 1 <= 2 at the root, 3 <= 8 and 3 <= 5 below it,
// 2 <= 9 and 2 <= 4 on the other side. Six comparisons, one per edge, and every one
// of them holds. Check them against the array indices too, since the array is what
// the code actually touches: data_[0] <= data_[1] and data_[0] <= data_[2],
// data_[1] <= data_[3] and data_[1] <= data_[4], and so on.
//
// Read those three formulas against the picture until they are obvious. Node 1 holds
// 3; its children are at 3 and 4, holding 8 and 5. Node 4 holds 5; its parent is at
// (4 - 1) / 2 = 1, holding 3. Indices 3 and 4 both come back to 1, which is the
// integer division doing real work.
//
// The invariant is local, not global
// ----------------------------------
// Notice what the rule does *not* say. It constrains a node against its own two
// children and nothing else -- not siblings, not cousins, not the array's order. In
// the tree above, 2 sits to the right of 3 despite being smaller, and that is legal:
// they are cousins-by-position, never compared to each other, and 2 is still below
// its own parent 1. The array [1][3][2][8][5][9][4] is a perfectly good min-heap and
// is not close to sorted.
//
// The one thing to *not* carry over from a binary search tree: there is no "smaller
// goes left, larger goes right" here. Left and right are decided by where the tree
// has room, not by value.
//
// That weakness is exactly why the structure is cheap. A sorted array maintains n-1
// relationships and each insert has to repair up to n of them. A heap maintains one
// relationship per node, arranged in a tree of height log2(n), so a repair walks one
// root-to-leaf path and touches log2(n) nodes. A million elements is twenty steps.
//
// Everything is one of two repairs
// --------------------------------
//   sift_up    An element is somewhere it may be too good for. Compare it with its
//              parent; while the parent does not precede it, swap and carry on from
//              the parent's index. Stop at the root.
//   sift_down  An element is somewhere it may be too poor for. Compare it with its
//              *better child* -- the one of the two that would win, not simply the
//              left one -- and while that child precedes it, swap and carry on from
//              the child's index. Stop when there are no children.
//
// push appends at the end of the vector (the only place a complete tree can grow
// without leaving a gap) and sifts it up. pop takes data_[0], moves the *last*
// element into the root -- again, the only removal that keeps the tree complete --
// shrinks the vector, and sifts that element down.
//
// (index - 1) / 2 is a trap here and is not one in C#
// ---------------------------------------------------
// This is the single most important line in the file, and the reason it deserves its
// own heading is that the C# version of this chapter has the same expression and does
// not have the same problem.
//
// Indices here are std::size_t, which is **unsigned**. At index 0 the expression
// (0 - 1) / 2 does not evaluate to 0 as it does in C#. `0 - 1` wraps around to
// SIZE_MAX -- 18446744073709551615 on a 64-bit build -- and dividing that by two
// still leaves a number roughly nine quintillion elements past the end of the vector.
// Reading data_[that] is not a wrong answer, it is a segfault or worse.
//
// So sift_up must check `index > 0` **before** it computes a parent, never after.
// The same unsignedness is what made a negative index show up as a colossal positive
// one in earlier chapters -- one comparison catching both -- and it is the same
// property biting from the other direction here. It is worth checking your loop
// under -fsanitize=address before believing it.
//
// The other classic bugs, and which case catches each
// ---------------------------------------------------
//   * sift_down compares with the left child only. Passes every small ascending case
//     and silently loses the heap property the first time the right child is the
//     better one. Caught by the parent-child walk that heap_match runs after every
//     operation in the suite.
//   * sift_down runs before the vector shrinks, so the element just popped is still
//     inside the live range and gets sifted back in. Caught by "refilled after drain".
//   * The comparison written with < instead of <=. Equal elements then never precede
//     each other, so a parent and child holding the same value look like a violation
//     and the sift loops swap them pointlessly. Caught by the identical-values case.
//   * Assuming to_vector comes back sorted. It does not, ever, and the suite compares
//     contents as multisets so that nobody can quietly rely on an order the structure
//     does not promise.
//
// Time:  push / pop        O(log n)
//        top / size        O(1)
//        build_from        O(n) -- genuinely, not O(n log n); see its guidance
//        to_vector         O(n)
//        contains          O(n), and it cannot be better: a heap orders parents
//                          against children and says nothing about siblings, so
//                          there is no branch a search is allowed to skip.
// Space: O(n) -- one int per element, no pointers, no per-node overhead
//
// ---------------------------------------------------------------------------
// New C++ in this file, if you are arriving from 04-queues
// ---------------------------------------------------------------------------
//   std::vector<int> data_     a member that owns its own storage. That one choice
//                              deletes the destructor, the deleted copy constructor
//                              and the deleted assignment operator that every class
//                              in chapters 2 to 4 needed -- there is no raw pointer
//                              to double-free, so the compiler-generated versions
//                              are all correct. A class made of members that manage
//                              themselves manages itself. Compare with
//                              cpp\notes\special-members.cpp, which is about the
//                              case where that is not true.
//
//   template <typename Order>  the min/max split, done with a type parameter rather
//   class BinaryHeap           than with inheritance. The C# file makes BinaryHeap
//                              abstract with one virtual method and two subclasses;
//                              here MinHeap and MaxHeap are two separate classes
//                              stamped out by the compiler, each with its comparison
//                              inlined. Same design, and this time the difference is
//                              measurable: a virtual call cannot be inlined, and a
//                              heap does nothing but compare.
//
//   struct MinFirst {          a *function object*: a type whose instances are
//     bool operator()(...)     callable. `Order{}(a, b)` constructs one -- it holds
//   };                         nothing, so that is free -- and calls it. This is how
//                              the standard library takes comparisons everywhere:
//                              std::sort, std::priority_queue, std::map. std::less
//                              and std::greater are these two, already written.
//
//   using MinHeap = ...        a type alias for a template instantiation. MinHeap is
//                              not a subclass of anything; it is a name for one
//                              particular stamped-out class.
//
// std::vector already does the doubling that the C# file's Grow() writes by hand, so
// there is no grow() and no capacity() here, and the growth case in the C# suite has
// no counterpart on this side. That is not a gap -- it is chapter 1 having been
// finished, and vector doing the job DynamicArray practised.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

/// Orders a min-heap: the smallest element ends up at the root.
///
/// Answers "is `above` allowed to sit directly above `below`?", which is not the same
/// question as "is it strictly better?" -- see the guidance inside.
struct MinFirst {
    bool operator()(int above, int below) const {
        // One comparison, and the whole struct.
        //
        // Use <=, not <. A parent equal to its child is a legal heap -- three copies
        // of 7 have to be able to stack -- and with < the sift loops treat that as a
        // violation and swap them, which does not corrupt the contents but does spin
        // at the root, where sift_up compares an element with itself. Same trap
        // MinStack's mins_ stack had, arriving from a different direction.
        return above <= below;
    }
};

/// Orders a max-heap: the largest element ends up at the root. MinFirst reversed, and
/// if it seems to need more than that, something belongs in BinaryHeap instead.
struct MaxFirst {
    bool operator()(int above, int below) const {
        // MinFirst's comparison, the other way round. Same warning
        // about <=.
        return above >= below;
    }
};

/// A binary heap over ints, stored as a complete tree flattened into a vector.
/// `Order` decides which way up it goes and is the only thing MinHeap and MaxHeap
/// disagree about.
template <typename Order>
class BinaryHeap {
public:
    // No destructor, no deleted copy constructor, no deleted assignment -- and that
    // is deliberate, not an omission. data_ owns its storage and knows how to copy,
    // move and free itself, so every compiler-generated special member is already
    // correct. This heap is copyable, which CircularQueue and LinkedQueue were not.

    std::size_t size() const { return data_.size(); }

    bool empty() const { return data_.empty(); }

    /// Adds `value`. O(log n), amortised.
    void push(int value) {
        // push_back the value, then sift_up from the index it now
        // occupies -- data_.size() - 1, after the push_back.
        //
        // Appending is not an arbitrary choice of slot. A complete tree may only grow
        // at one place: the next position in level order, which is exactly the next
        // slot in the vector. Anywhere else leaves a hole, and a hole breaks the
        // index arithmetic for every node after it.
        //
        // There is no grow() to call first. std::vector::push_back does the doubling
        // itself, which is chapter 1's DynamicArray as a library component.
        data_.push_back(value);
        sift_up(data_.size() - 1);
    }

    /// Removes and returns the root -- smallest for a MinHeap, largest for a MaxHeap.
    /// O(log n). Throws std::out_of_range when empty.
    int pop() {
        // Throw std::out_of_range when empty. Otherwise remember
        // data_[0], copy data_.back() into data_[0], pop_back(), and sift_down(0).
        // Return the remembered value.
        //
        // The order of those steps is the bug this method is famous for. pop_back
        // *before* sifting. If you sift first, the element you just copied out of the
        // last slot is still in the vector, so sift_down can compare against it, swap
        // with it, and put the popped value straight back into the heap. The suite
        // catches it at "refilled after drain" rather than here, which is worth
        // knowing: a heap can be wrong for a long time before it says so out loud.
        //
        // Two edge cases worth walking through by hand rather than special-casing:
        // one element (data_[0] copies onto itself, pop_back empties the vector,
        // sift_down has nothing to do) and two elements. Written in the order above,
        // both already work.
        if(data_.empty()) throw std::out_of_range("heap is empty");

        const int root = data_[0];
        data_[0] = data_.back();
        data_.pop_back();
        sift_down(0);
        return root;
    }

    /// The root, without removing it. O(1). Throws std::out_of_range when empty.
    ///
    /// Returns by value, like every accessor since chapter 3: a reference into a
    /// vector stays valid only until the next push reallocates it.
    int top() const {
        // Same emptiness check as pop, then return data_[0] and
        // change nothing.
        //
        // O(1) is the entire selling point of the structure and it is this method.
        // Finding the minimum of an unsorted vector is O(n); the heap spends a little
        // work on every push and pop so that this question is free.
        if(empty()) throw std::out_of_range("stack is empty");
        return data_[0];
    }

    /// Discards the current contents and rebuilds from `values` in O(n). Heapify,
    /// also known as Floyd's algorithm.
    void build_from(const std::vector<int> &values) {
        // Assign values into data_ (data_ = values copies it, which
        // is what you want -- the caller keeps their own), then sift_down from index
        // (data_.size() / 2) - 1 downwards to 0.
        //
        // Three things to understand before writing it.
        //
        // Why start at (size / 2) - 1: every index from size / 2 upwards is a leaf,
        // and a leaf is already a valid heap of one element. Half the vector needs no
        // work at all, and the loop starts at the last node that actually has a child.
        //
        // Why it must count *downwards*: sift_down assumes both subtrees below the
        // index are already valid heaps and only repairs the node at the top. Going
        // upwards from the last parent guarantees that assumption holds every time.
        // Run it the other way and you get a vector that is not a heap, with no error
        // to show for it.
        //
        // And the unsigned trap again, in a new place. For an empty or one-element
        // input, (size / 2) - 1 wraps to SIZE_MAX and a `for (i = start; i >= 0; --i)`
        // loop runs essentially forever, indexing far out of bounds -- and note that
        // `i >= 0` is *always true* for an unsigned i, so that loop never terminates
        // on its own even for a normal input. clang will warn about the tautology if
        // you write it that way; the usual fix is to count a size_t downwards from
        // size / 2 and index at i - 1, so the loop condition is `i > 0`.
        //
        // Why it is O(n) rather than O(n log n), which is the genuinely surprising
        // part: only the root can be sifted the full log2(n) levels, and half the
        // nodes are leaves that move zero levels. Summing the real distances gives
        // n * (1/2 + 2/4 + 3/8 + ...) which converges to 2n.
        data_ = values;
        if(size() <= 1) return;
        std::size_t index = size() / 2;
        while (index > 0) {
            sift_down(index - 1);
            index--;
        }
    }

    /// Drops every element.
    ///
    /// Written out, not stubbed: there is no index to reset, unlike CircularQueue --
    /// the root of a heap is always slot 0 -- and vector::clear is exactly this
    /// method. Note that it keeps the allocation, so the refill that usually follows
    /// a clear does not have to buy the buffer again.
    void clear() { data_.clear(); }

    /// The contents in level order -- that is, the raw vector: index 0 is the root,
    /// then its two children, then their four children.
    ///
    /// Deliberately not sorted, and the suite never assumes it is. Level order is what
    /// the structure actually holds, and handing it out unchanged is what lets the
    /// tests verify the parent-child invariant directly after every operation. A
    /// to_vector that sorted on the way out would hide the exact bug worth catching.
    ///
    /// Written out, not stubbed: returning a std::vector by value *is* the copy, so
    /// there is nothing to write. The C# version has to allocate and copy by hand,
    /// and has a real mistake available to it -- handing out the internal array, which
    /// is a reference -- that does not exist here.
    std::vector<int> to_vector() const { return data_; }

    /// Whether `value` is anywhere in the heap. O(n) -- see the header.
    bool contains(int value) const {
        // A straight scan of data_. A range-for is the clearest
        // version; std::find from <algorithm> is the library one.
        //
        // Resist the urge to be clever. In a binary search tree you would compare and
        // descend into one side; here the two children are unordered with respect to
        // each other, so a value not at the root could be in either subtree and there
        // is no branch you are allowed to skip. The only shortcut a heap permits is
        // the negative one: if the value strictly precedes the root it cannot be
        // present at all.
        for(std::size_t i = 0; i < data_.size(); i++){
            if(data_[i] == value) return true;
        }
        return false;
    }

private:
    /// True when `above` may sit directly above `below`. Constructs an Order -- which
    /// is empty, so this compiles down to the comparison itself -- and calls it.
    ///
    /// Written out: it is the plumbing that reaches MinFirst and MaxFirst, not the
    /// exercise. Everything else in this class asks its ordering question here.
    static bool precedes(int above, int below) { return Order{}(above, below); }

    /// Moves the element at `index` up until its parent precedes it.
    void sift_up(std::size_t index) {
        // While index > 0: parent = (index - 1) / 2; if
        // precedes(data_[parent], data_[index]) the element has arrived, so stop;
        // otherwise std::swap the two and set index = parent.
        //
        // `index > 0` is the loop's real terminating condition and it must be tested
        // **before** the subtraction, for the unsigned reason set out at the top of
        // this file. Writing the loop as `while (true)` with the guard inside, after
        // computing the parent, is the version that appears to work on every test
        // until it reaches index 0 and then reads nine quintillion elements past the
        // end of the vector.
        //
        // One value is moving and everything else on the path shifts down one slot.
        // Swapping in a loop like this is the clear version and is what to write.
        // (The tuned version holds the value in a local, shifts parents down without
        // swapping, and writes the value once at the end. Same algorithm, and only
        // worth doing after this works.)

        while (index > 0) {
            std::size_t parent = (index - 1) / 2;
            if(!precedes(data_[parent], data_[index])){
                auto temp = data_[parent];
                data_[parent] = data_[index];
                data_[index] = temp;
            }
            else{
                break;
            }
            index = parent;
        }
    }

    /// Moves the element at `index` down until it precedes both of its children.
    void sift_down(std::size_t index) {
        // Loop: left = 2 * index + 1, and stop if left >= size(),
        // because then the node is a leaf. Otherwise pick `best`, the child to
        // compare against: start with left, and if right = left + 1 is still inside
        // size() and precedes(data_[right], data_[left]), use right instead. Then if
        // precedes(data_[index], data_[best]) the element has arrived, so stop;
        // otherwise std::swap index with best and set index = best.
        //
        // Choosing `best` correctly is the hard half, and skipping it is the most
        // common heap bug there is. Swapping with the left child whenever the left
        // child looks better does not work: you may promote a 4 above a 2 that was
        // sitting on the right, and the tree is silently no longer a heap. The
        // element being sifted must go under whichever child would win between
        // themselves, or the new parent will not precede its new sibling.
        //
        // The two bounds checks are not the same check. `left >= size()` decides
        // whether to stop; `right < size()` decides whether the right child exists at
        // all, and a complete tree's last parent very often has only a left child.
        // Reading data_[right] without that second test is a genuine out-of-bounds
        // read here -- vector does not keep slack the way the C# buffer does, so this
        // is the version of the bug that -fsanitize=address will actually report.

        while (index < size()) {
            std::size_t left = 2*index + 1;
            if(left >= size()) break;
            std::size_t right = 2*index + 2;
            std::size_t best;
            if (right < size() && !precedes(data_[left], data_[right])){
                best = right;
            }
            else{
                best = left;
            }
            if(!precedes(data_[index], data_[best])){
                std::swap(data_[index], data_[best]);
            }
            else{
                break;
            }
            index = best;
        }
    }

    std::vector<int> data_;
};

/// The smallest element is at the root; pop returns the elements in ascending order.
using MinHeap = BinaryHeap<MinFirst>;

/// The largest element is at the root; pop returns the elements in descending order.
using MaxHeap = BinaryHeap<MaxFirst>;

} // namespace dsa
