// Priority Queue  [structure]
//
// Chapter 4's queue served in arrival order and had no opinion about what it was
// holding. A priority queue takes an opinion: every item arrives with a number
// attached, and the item with the *smallest* number leaves first regardless of when
// it turned up. That is the structure behind task schedulers, Dijkstra's shortest
// path, A*, event simulations, hospital triage, and the "urgent" flag on anything.
//
// Lower number = served sooner. Note that std::priority_queue is the other way round
// -- it is a max-queue by default, and `std::priority_queue<int>` hands you the
// largest element first, which is a genuinely common surprise. This file follows the
// convention that C# and every graph algorithm use.
//
// Why this is not just a BinaryHeap with extra steps
// --------------------------------------------------
// It very nearly is -- enqueue is push, dequeue is pop, and the sift loops are the
// ones from binary-heap.hpp. Two things stop this file from being three delegations,
// and both are the point of the exercise.
//
// **1. The thing being ordered is not the thing being stored.** BinaryHeap holds ints
// and compares them with each other. Here each element is a triple -- a payload, the
// priority that ranks it, and an arrival stamp -- and the payload takes no part in
// the comparison.
//
// This is also why the class cannot simply *hold* a MinHeap, the way MinStack held
// two ArrayStacks. MinStack needed less than ArrayStack already exposed; this needs
// something different in kind. Reusing the heap properly would mean templating it on
// the element type as well as on the ordering -- which is exactly what
// std::priority_queue<T, Container, Compare> is, and exactly what the C# BCL's
// PriorityQueue<TElement, TPriority> is. This chapter writes the specific version
// longhand first, for the same reason ArrayStack did not wrap DynamicArray.
//
// **2. A heap is not stable, and a queue is expected to be.** This is the part worth
// slowing down for.
//
//     enqueue("a", 1); enqueue("b", 1); enqueue("c", 1);
//
// Three items, same priority. Nothing in the heap property says which comes out
// first: the sift loops are free to arrange equal keys any way they like, and they
// do -- the order you get back depends on the tree shape, which depends on how many
// other items happened to be present. It is not random, but it is arbitrary, and it
// changes when unrelated code changes. For a structure whose name ends in "queue"
// that is indefensible: equal priority should mean first come, first served.
//
// The fix is one field. Every entry is stamped with next_sequence_++ as it arrives,
// and the comparison falls back to that stamp when the priorities tie:
//
//     entries_:  [ {1, #0, "a"} ][ {1, #1, "b"} ][ {1, #2, "c"} ]
//                    ^   ^    ^
//                    |   |    the payload, which never takes part in a comparison
//                    |   arrival stamp -- breaks priority ties, and cannot itself tie
//                    priority -- lower is served sooner
//
// Because no two entries ever share a sequence number, the comparison becomes a total
// order and the arbitrary case disappears entirely. This is the standard trick, and
// it is what "a stable priority queue" means in practice. Notice what it costs: eight
// bytes an entry, and nothing else. Notice also that it makes precedes safe to write
// with plain < on the tie-break, because the tie it is breaking cannot itself tie --
// the opposite of the <= advice in binary-heap.hpp, and for a reason.
//
// The bugs this file is prone to
// ------------------------------
//   * Comparing the priorities and stopping there. Passes every case with distinct
//     priorities and fails "equal priorities come out in arrival order".
//   * Stamping the sequence number in dequeue, or reusing one. Either reintroduces
//     ties, and a tie the comparison cannot break is the state this mechanism exists
//     to prevent.
//   * Comparing the *payloads* as a tie-break instead of the arrival order. It looks
//     deterministic and passes a careless test, but "a" before "b" is alphabetical
//     order, not queue order, and the stability cases enqueue their payloads in a
//     deliberately unhelpful sequence to say so.
//   * Forgetting that to_vector reports *dequeue* order here, while BinaryHeap's
//     reports level order. Two different promises, deliberately -- see to_vector.
//
// Time:  enqueue / dequeue        O(log n)
//        top / top_priority       O(1)
//        size / clear             O(1)
//        contains                 O(n)
//        to_vector                O(n log n) -- the only method here that sorts, and
//                                 it exists for the tests
// Space: O(n) entries, each one an int, a long long and a std::string
//
// ---------------------------------------------------------------------------
// New C++ in this file, if you are arriving from binary-heap.hpp
// ---------------------------------------------------------------------------
//   struct Entry { ... };      a private nested struct. `struct` because every member
//                              is public, which is what a plain data holder wants,
//                              and it has nothing to do with C#'s value-type structs.
//                              Nested inside the class because nothing outside needs
//                              to name it.
//
//   std::vector<Entry>         a vector of a type that itself owns memory -- each
//                              Entry holds a std::string by value. The vector copies,
//                              moves and destroys them for you, so this class still
//                              needs no destructor and no deleted copy constructor.
//                              That is the same argument as in binary-heap.hpp, one
//                              level deeper, and it is why "own things that own
//                              themselves" is the rule worth learning from chapters 5
//                              onwards.
//
//   long long                  64 bits, guaranteed. C++'s `long` is 32 bits on
//                              Windows and 64 on Linux, so it does not mean what C#'s
//                              `long` means; `long long` does. (std::int64_t from
//                              <cstdint> is the version that says so out loud.)
//
//   const std::string &value   taking a string parameter by const reference, so
//                              calling enqueue does not copy it twice. The copy
//                              happens once, on the way into the Entry.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>

namespace dsa {

/// A min-priority queue of string payloads keyed by int priorities, stable within a
/// priority. Built on the same array-as-complete-tree layout as BinaryHeap, over
/// entries rather than bare ints.
class PriorityQueue {
public:
    std::size_t size() const { return entries_.size(); }

    bool empty() const { return entries_.empty(); }

    /// Queues `value` at `priority`. Lower priorities are served first; equal
    /// priorities are served in arrival order. O(log n).
    void enqueue(const std::string &value, int priority) {
        // push_back an Entry -- priority as given, sequence taken
        // from next_sequence_++ (post-increment, so the first item ever queued is #0),
        // value as given -- then sift_up from entries_.size() - 1.
        //
        // Same shape as BinaryHeap::push. The one line that is not is the stamp, and
        // it must be taken here, at the moment of arrival. Anywhere else and it is not
        // recording what it claims to record.
        Entry t;
        t.priority = priority;
        t.value = value;
        t.sequence = next_sequence_++;
        entries_.push_back(t);
        sift_up(size() - 1);
    }

    /// Removes and returns the payload of the most urgent item. O(log n). Throws
    /// std::out_of_range when empty.
    std::string dequeue() {
        // Throw std::out_of_range when empty. Otherwise take a copy
        // of entries_[0].value -- a copy, not a reference, because the entry it lives
        // in is about to be overwritten and then destroyed -- move entries_.back()
        // into entries_[0], pop_back(), sift_down(0), and return the copy.
        //
        // pop_back before sifting, for the reason spelled out in BinaryHeap::pop.
        //
        // That "a copy, not a reference" line is the C++-only hazard in this method
        // and it is a real one: `const std::string &result = entries_[0].value;`
        // followed by the overwrite leaves `result` referring to a string that has
        // been assigned over, and returning it hands back the wrong payload -- or
        // worse, if the vector reallocates. C# has no version of this mistake,
        // because a string variable there is a reference to an immutable object.
        if(size() == 0) throw std::out_of_range("");
        std::string top = entries_[0].value;
        entries_[0] = std::move(entries_.back());
        entries_.pop_back();
        sift_down(0);
        return top;
    }

    /// The payload of the most urgent item, without removing it. O(1).
    ///
    /// Returns by value, like every accessor since chapter 3: a reference into a
    /// vector stays valid only until the next enqueue reallocates it.
    std::string top() const {
        // Emptiness check, then entries_[0].value.
        if(size() == 0) throw std::out_of_range("");
        return entries_[0].value;
    }

    /// The priority of the most urgent item, without removing it. O(1).
    ///
    /// Worth having as its own method rather than folding into top(): Dijkstra spends
    /// its whole life asking "how far is the nearest unvisited node?" without caring
    /// which node that is.
    int top_priority() const {
        // Emptiness check, then entries_[0].priority.
        if(size() == 0) throw std::out_of_range("");
        return entries_[0].priority;
    }

    /// Drops every queued item.
    ///
    /// Written out, not stubbed. Note what it does *not* do: next_sequence_ keeps
    /// counting. Resetting it would in fact be harmless, because the queue is empty
    /// and no surviving entry could collide with a reissued number -- but "a sequence
    /// number is never reused" is a much easier rule to keep true than "never reused
    /// while it still matters", and a long long counts to nine quintillion.
    ///
    /// vector::clear also keeps the allocation, so the refill that usually follows a
    /// clear does not have to buy the buffer again.
    void clear() { entries_.clear(); }

    /// The payloads in **dequeue order** -- index 0 is what dequeue would return next,
    /// and the last entry is what would come out last.
    ///
    /// A different promise from BinaryHeap::to_vector, which reports level order, and
    /// the difference is on purpose. There it was the raw tree, so the tests could
    /// check the parent-child invariant. Here the interesting property is the ordering
    /// the queue is *for*, including the arrival-order tie-break, and that is not
    /// visible from the tree at all. Costs O(n log n) and allocates; it exists for the
    /// tests and for debugging, not for production code.
    std::vector<std::string> to_vector() const {
        // Copy entries_ into a local vector, sort that copy into
        // dequeue order, and build a vector<std::string> of the values.
        //
        // Sorting a copy is the point: sorting entries_ in place would also work,
        // since a sorted array happens to satisfy the heap property, but this method
        // is const and a const method that rearranges the object is a lie. (The
        // compiler agrees, which is one of the few times const-correctness catches a
        // design mistake rather than a typo.)
        //
        // std::sort with a lambda is fine here -- the sift loops are the exercise, not
        // this. The comparison is the same rule precedes encodes: priority first,
        // arrival stamp second. std::sort needs a strict weak ordering, which the pair
        // gives it; if the sorted result ever ties, one of the two fields is not being
        // consulted. (std::stable_sort would paper over exactly that bug, so use
        // std::sort here on purpose.)
        std::vector<Entry> temp = entries_;
        std::sort(temp.begin(), temp.end(), [](const Entry &a, const Entry &b){
            return precedes(a, b);
        });
        std::vector<std::string> rs;
        for(std::size_t i = 0; i < size(); i++){
            rs.push_back(temp[i].value);
        }
        return rs;
    }

    /// Whether `value` is queued. O(n), for the reason given in binary-heap.hpp: a
    /// heap can prune nothing.
    bool contains(const std::string &value) const {
        // A straight scan of entries_ comparing the value field.
        //
        // Priorities are not consulted at all. A heap ordered by priority tells you
        // nothing about where a given payload is, so this is a plain linear search --
        // a real scheduler that needs "is this task queued?" keeps a separate map from
        // payload to index and updates it inside the sift loops. That is how a
        // decrease-key operation is built, and it is the reason production Dijkstra
        // implementations look more complicated than the textbook.
        for(std::size_t i = 0; i < size(); i++){
            if(entries_[i].value == value) return true;
        }
        return false;
    }

private:
    /// One queued item.
    struct Entry {
        int priority;         ///< Lower is served sooner.
        long long sequence;   ///< Arrival stamp. Unique, and never reused.
        std::string value;    ///< The payload. Takes no part in any comparison.
    };

    /// Whether `above` may sit directly above `below`. The whole ordering policy of
    /// the class, in one function.
    static bool precedes(const Entry &above, const Entry &below) {
        // If the priorities differ, the smaller one wins. If they are
        // equal, the smaller sequence wins -- the item that arrived first.
        //
        // Unlike BinaryHeap's comparison, this one may use strict <. Two entries can
        // never be equal on both fields, because sequence numbers are unique, so the
        // "equal parent and child" case that forced <= there simply does not arise.
        // Getting to write < is the payoff for stamping every arrival.
        //
        // Compare priorities with < rather than subtracting them. Signed overflow is
        // undefined behaviour in C++, INT_MIN - 1 overflows, and an optimiser is
        // allowed to assume that never happens -- so the resulting bug can survive a
        // debug build and appear only under -O2.
        if (above.priority != below.priority) return above.priority < below.priority;
        else return above.sequence < below.sequence;
    }

    /// Moves the entry at `index` up to where it belongs.
    void sift_up(std::size_t index) {
        // Identical to BinaryHeap::sift_up with Entry in place of int
        // and the static precedes above: while index > 0, parent = (index - 1) / 2,
        // stop once precedes(entries_[parent], entries_[index]), otherwise std::swap
        // and continue from parent.
        //
        // The `index > 0` test still has to come before the subtraction. std::size_t
        // is unsigned here too, and (0 - 1) / 2 is still nine quintillion.
        while (index > 0) {
            std::size_t parent = (index - 1) / 2;
            if(precedes(entries_[index], entries_[parent])){
                std::swap(entries_[index], entries_[parent]);
            }
            else{
                break;
            }
            index = parent;
        }
    }

    /// Moves the entry at `index` down to where it belongs.
    void sift_down(std::size_t index) {
        // Identical to BinaryHeap::sift_down, entries instead of
        // ints. Pick the better of the two children before comparing -- and check that
        // the right child exists before reading it.
        //
        // Writing this a second time is not busywork: the two bounds tests are exactly
        // where the first version most often turns out to have been wrong, and here
        // std::swap is moving strings rather than ints, so an out-of-bounds read is
        // not a stale number but a std::string built out of whatever was in memory.
        while(index < size()){
            std::size_t left = 2 * index + 1;
            if(left >= size()) break;
            std::size_t right = 2 * index + 2;
            std::size_t best = right >= size() || precedes(entries_[left], entries_[right]) ? left : right;

            if(precedes(entries_[best], entries_[index])){
                std::swap(entries_[index], entries_[best]);
            }
            else{
                break;
            }
            index = best;
        }
    }

    std::vector<Entry> entries_;
    long long next_sequence_ = 0;
};

} // namespace dsa
