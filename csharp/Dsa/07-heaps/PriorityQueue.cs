// Priority Queue  [structure]
//
// Chapter 4's queue served in arrival order and had no opinion about what it was
// holding. A priority queue takes an opinion: every item arrives with a number
// attached, and the item with the *smallest* number leaves first regardless of when
// it turned up. That is the structure behind task schedulers, Dijkstra's shortest
// path, A*, event simulations, hospital triage, and the "urgent" flag on anything.
//
// Lower number = served sooner. That convention looks backwards for about a day and
// then stops, and it is what System.Collections.Generic.PriorityQueue<,> and
// std::priority_queue's usual comparator both mean. A max-priority queue is the same
// class with the priorities negated; there is no separate structure.
//
// Why this is not just a BinaryHeap with extra steps
// --------------------------------------------------
// It very nearly is -- Enqueue is Push, Dequeue is Pop, and the sift loops are the
// ones from BinaryHeap.cs. Two things stop this file from being three delegations,
// and both are the point of the exercise.
//
// **1. The thing being ordered is not the thing being stored.** BinaryHeap holds ints
// and compares them with each other. Here each element is a pair -- a payload, and
// the priority that ranks it -- and the payload takes no part in the comparison. So
// the array is an array of Entry, and Precedes reads only one field of it.
//
// This is also why this class cannot simply *hold* a MinHeap the way MinStack held
// two ArrayStacks. MinStack needed less than ArrayStack already exposed. This needs
// something different in kind: a heap of ints can rank ints and cannot be told to
// rank something else by a key. The real fix is to make the heap generic over both
// the element type and the comparison, which is exactly what the BCL's
// PriorityQueue<TElement, TPriority> and C++'s
// std::priority_queue<T, Container, Compare> are. This chapter writes the specific
// version longhand first, for the same reason ArrayStack did not wrap DynamicArray.
//
// **2. A heap is not stable, and a queue is expected to be.** This is the part worth
// slowing down for.
//
//     Enqueue("a", 1); Enqueue("b", 1); Enqueue("c", 1);
//
// Three items, same priority. Nothing in the heap property says which comes out
// first: the sift loops are free to arrange equal keys any way they like, and they
// do -- the order you get back depends on the tree shape, which depends on how many
// other items happened to be present. It is not random, but it is arbitrary, and it
// changes when unrelated code changes. For a structure whose name ends in "queue"
// that is indefensible: equal priority should mean first come, first served.
//
// The fix is one field. Every entry is stamped with _nextSequence++ as it arrives,
// and the comparison falls back to that stamp when the priorities tie:
//
//     _entries:  [ (1, #0, "a") ][ (1, #1, "b") ][ (1, #2, "c") ]
//                   ^  ^     ^
//                   |  |     the payload, which never takes part in a comparison
//                   |  arrival stamp -- breaks priority ties, and can never itself tie
//                   priority -- lower is served sooner
//
// Because no two entries ever share a sequence number, the comparison becomes a
// total order and the arbitrary case disappears entirely. This is the standard
// trick, and it is what "a stable priority queue" means in practice. Notice what it
// costs: eight bytes an entry, and nothing else. Notice also that it makes Precedes
// safe to write with plain < on the tie-break, because the tie it is breaking cannot
// itself tie -- the opposite of the <= advice in BinaryHeap.cs, and for a reason.
//
// The bugs this file is prone to
// ------------------------------
//   * Comparing the priorities and stopping there. Passes every test with distinct
//     priorities and fails EqualPrioritiesComeOutInArrivalOrder.
//   * Stamping the sequence number in Dequeue, or resetting it in Clear while items
//     are still queued, or reusing it. Any of those reintroduces ties.
//   * Comparing the *payloads* as a tie-break instead of the arrival order. It looks
//     deterministic and passes a careless test, but "a" before "b" is alphabetical
//     order, not queue order, and EqualPrioritiesComeOutInArrivalOrder enqueues them
//     in a deliberately unhelpful sequence to say so.
//   * Forgetting that ToArray must report *dequeue* order here, while BinaryHeap's
//     reports level order. Two different promises, deliberately -- see ToArray.
//
// Time:  Enqueue / Dequeue         O(log n)
//        Peek / PeekPriority       O(1)
//        Count / Clear             O(1)
//        Contains                  O(n)
//        ToArray                   O(n log n) -- it is the only method here that
//                                  sorts, and it exists for the tests
// Space: O(Capacity) entries, each one priority + sequence + payload reference
//
// Porting this to C++
// -------------------
//   * Entry becomes a plain struct holding a std::string by value, so the vector owns
//     its payloads and there is nothing to free by hand.
//   * `long` is 32 bits on Windows in C++ and 64 in C#. The C++ file uses long long
//     for the sequence stamp to mean what `long` means here.
//   * std::priority_queue is a max-queue by default -- the opposite of this file and
//     of the BCL -- which is a real source of confusion and is worth remembering.

namespace Dsa.Heaps;

/// <summary>
/// A min-priority queue of string payloads keyed by int priorities, stable within a
/// priority. Built on the same array-as-complete-tree layout as BinaryHeap, over
/// entries rather than bare ints.
/// </summary>
public sealed class PriorityQueue
{
    /// <summary>
    /// One queued item. A readonly record struct because it is small, immutable and
    /// only ever copied around inside the array -- exactly what a value type is for,
    /// and it keeps the heap one allocation rather than one per entry.
    /// </summary>
    /// <param name="Priority">Lower is served sooner.</param>
    /// <param name="Sequence">Arrival stamp. Unique, and never reused.</param>
    /// <param name="Value">The payload. Takes no part in any comparison.</param>
    private readonly record struct Entry(int Priority, long Sequence, string Value);

    private Entry[] _entries = [];

    private int _size;

    /// <summary>
    /// The stamp the next Enqueue will use. Only ever increases -- see Clear.
    /// </summary>
    private long _nextSequence;

    /// <summary>How many items are queued.</summary>
    public int Count => _size;

    public bool IsEmpty => _size == 0;

    /// <summary>Slots available before the next grow. Same idea as BinaryHeap.</summary>
    public int Capacity => _entries.Length;

    /// <summary>
    /// Queues <paramref name="value"/> at <paramref name="priority"/>. Lower
    /// priorities are served first; equal priorities are served in arrival order.
    /// O(log n).
    /// </summary>
    public void Enqueue(string value, int priority)
    {
        // TODO: implement. Grow if _size == Capacity. Build the entry -- priority as
        // given, Sequence taken from _nextSequence++ (post-increment, so the first
        // item ever queued is #0), value as given -- write it at _entries[_size],
        // bump _size, and SiftUp from _size - 1.
        //
        // Same shape as BinaryHeap.Push. The one line that is not is the stamp, and
        // it must be taken here, at the moment of arrival. Anywhere else and it is
        // not recording what it claims to record.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Removes and returns the payload of the most urgent item. O(log n). Throws when
    /// empty.
    /// </summary>
    public string Dequeue()
    {
        // TODO: implement. Throw InvalidOperationException when empty. Otherwise
        // remember _entries[0].Value, move _entries[_size - 1] into slot 0, decrement
        // _size, SiftDown from 0, and return the remembered payload.
        //
        // Decrement before sifting, for the reason spelled out in BinaryHeap.Pop.
        //
        // Note what is not returned: the priority. Callers who need it call
        // PeekPriority first -- returning a tuple would be the tidier API and is left
        // out so that the two questions stay separately testable.
        throw new NotImplementedException();
    }

    /// <summary>The payload of the most urgent item, without removing it. O(1).</summary>
    public string Peek()
    {
        // TODO: implement. Emptiness check, then _entries[0].Value.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The priority of the most urgent item, without removing it. O(1).
    ///
    /// <para>
    /// Worth having as its own method rather than folding into Peek: Dijkstra spends
    /// its whole life asking "how far is the nearest unvisited node?" without caring
    /// which node that is.
    /// </para>
    /// </summary>
    public int PeekPriority()
    {
        // TODO: implement. Emptiness check, then _entries[0].Priority.
        throw new NotImplementedException();
    }

    /// <summary>Drops every queued item. Keeps the buffer.</summary>
    public void Clear()
    {
        // TODO: implement. _size = 0, and leave _nextSequence exactly where it is.
        //
        // That second half is deliberate and is the interesting line in the method.
        // Resetting the stamp would in fact be harmless here, because the queue is
        // empty and no surviving entry could collide with a reissued number -- but
        // "a sequence number is never reused" is a much easier rule to keep true than
        // "a sequence number is never reused while it still matters", and a long
        // counts to nine quintillion, so there is nothing to save.
        //
        // Deliberately not reallocating, for the same reason as everywhere else in
        // the repo: a Clear is usually followed by a refill.
        throw new NotImplementedException();
    }

    /// <summary>
    /// The payloads in <b>dequeue order</b> -- index 0 is what Dequeue would return
    /// next, and the last entry is what would come out last.
    ///
    /// <para>
    /// A different promise from BinaryHeap.ToArray, which reports level order, and
    /// the difference is on purpose. There it was the raw tree, so the tests could
    /// check the parent-child invariant. Here the interesting property is the
    /// ordering the queue is *for*, including the arrival-order tie-break, and that
    /// is not visible from the tree at all. Costs O(n log n) and allocates; it exists
    /// for the tests and for debugging, not for production code.
    /// </para>
    /// </summary>
    public string[] ToArray()
    {
        // TODO: implement. Copy the live prefix of _entries into a scratch array,
        // sort that copy into dequeue order, and project out the Value of each.
        //
        // Sorting a copy is the point: sorting _entries in place would also work,
        // since a sorted array happens to satisfy the heap property, but a read-only
        // accessor that rearranges the structure is a trap for whoever calls it
        // twice. Array.Sort with a comparison is fine here -- the sift loops are the
        // exercise, not this.
        //
        // Comparison rule: the same one Precedes encodes, expressed as an ordering.
        // Priority first, arrival stamp second. If the sorted result ever ties, one
        // of the two fields is not being consulted.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Whether <paramref name="value"/> is queued. O(n), for the reason given in
    /// BinaryHeap: a heap can prune nothing.
    /// </summary>
    public bool Contains(string value)
    {
        // TODO: implement. A straight scan of the live range comparing payloads with
        // string equality (== on string in C# compares contents, not references).
        //
        // Note that priorities are not consulted at all. A heap ordered by priority
        // tells you nothing about where a given payload is, so this is a plain linear
        // search -- a real scheduler that needs "is this task queued?" keeps a
        // separate dictionary from payload to index and updates it inside the sift
        // loops. That is how a decrease-key operation is built, and it is the reason
        // production Dijkstra implementations look more complicated than the textbook.
        throw new NotImplementedException();
    }

    /// <summary>
    /// Whether <paramref name="above"/> is allowed to sit directly above
    /// <paramref name="below"/>. The whole ordering policy of the class, in one
    /// method.
    /// </summary>
    private static bool Precedes(Entry above, Entry below)
    {
        // TODO: implement. If the priorities differ, the smaller one wins. If they
        // are equal, the smaller Sequence wins -- the item that arrived first.
        //
        // Unlike BinaryHeap's Precedes, this one may use strict <. Two entries can
        // never be equal on both fields, because sequence numbers are unique, so the
        // "equal parent and child" case that forced <= there simply does not arise
        // here. Getting to write < is the payoff for stamping every arrival.
        //
        // Compare priorities with < rather than subtracting them. Subtraction
        // overflows for priorities far apart in sign -- int.MinValue and 1 is the
        // classic -- and comparison-by-subtraction is the reason a surprising number
        // of real comparators are wrong.
        throw new NotImplementedException();
    }

    /// <summary>Moves the entry at <paramref name="index"/> up to where it belongs.</summary>
    private void SiftUp(int index)
    {
        // TODO: implement. Identical to BinaryHeap.SiftUp with Entry in place of int
        // and the static Precedes above: while index > 0, parent = (index - 1) / 2,
        // stop once Precedes(_entries[parent], _entries[index]), otherwise swap and
        // continue from parent.
        throw new NotImplementedException();
    }

    /// <summary>Moves the entry at <paramref name="index"/> down to where it belongs.</summary>
    private void SiftDown(int index)
    {
        // TODO: implement. Identical to BinaryHeap.SiftDown, entries instead of ints.
        // Pick the better of the two children before comparing -- and check that the
        // right child exists before reading it. Writing this a second time is not
        // busywork: the two bounds tests are exactly where the first version most
        // often turns out to have been wrong.
        throw new NotImplementedException();
    }

    /// <summary>Allocates a bigger buffer and copies the entries across.</summary>
    private void Grow()
    {
        // TODO: implement. 1 when Capacity is 0, otherwise Capacity * 2; allocate,
        // block-copy the live prefix, reassign. Same as BinaryHeap.Grow over a
        // different element type.
        throw new NotImplementedException();
    }
}
