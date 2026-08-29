// Hash Set  [structure]
//
// A collection of strings with no duplicates and no order, answering one question in
// constant time: have I seen this before?
//
// It is a hash table with the values thrown away. That is not a simplification for
// the sake of the chapter -- it is genuinely what a set is, in every standard library
// there has ever been. Python's set is its dict with the values elided. Java's HashSet
// holds a HashMap and stores the same dummy object in every entry, which is exactly
// what this file does.
//
//     _entries:  "cat" -> 0
//                "dog" -> 0        the 0 is never read by anything, ever
//                "emu" -> 0
//
// The composition point
// ---------------------
// This class stores nothing itself. No array, no nodes, no _count -- it owns one
// HashTableChaining and its whole job is deciding what to ask it. That is the shape
// worth noticing: HashSet *has* a table, it is not a *kind of* table that inherits
// one. Same argument MinStack made in chapter 3.
//
// And it is the argument chapter 4 could not make. Deque needed *more* than
// CircularQueue exposed -- pushing at the front meant moving the head index, which is
// precisely what a queue hides -- so composition was impossible and the file was
// written longhand. A set needs strictly *less* than a table: every operation here is
// a table operation with an argument dropped or a return value ignored. You can build
// a narrower structure out of a wider one, never the reverse. That rule is the
// chapter's real content and this file is one page of evidence for it.
//
// Which is why most of this file is written out rather than left as an exercise. A
// one-line delegation is not a data structures problem, and pretending otherwise
// would teach the wrong lesson about what composition costs. Four methods are stubbed:
// Add, where the set semantics actually live, and the three set operations.
//
// (It could equally hold a HashTableOpenAddressing -- nothing here touches a chain.
// Swapping the field's type is a one-line change, which is the other thing
// composition buys and inheritance does not.)
//
// The set operations
// ------------------
// Union, Intersect and Except are what a set is *for*, and they are the reason this
// item is not simply "a table you ignore half of". Each returns a new set and leaves
// both operands alone:
//
//     a = {1, 2, 3}        a.Union(b)      = {1, 2, 3, 4, 5}
//     b = {3, 4, 5}        a.Intersect(b)  = {3}
//                          a.Except(b)     = {1, 2}
//
// Each is a loop over one set's elements, testing membership in the other. Note what
// that costs and what it does not: Intersect is O(a + b) because Contains is O(1),
// which is the entire reason anyone builds a set rather than sorting two lists. Doing
// the same thing with arrays is O(a * b), and it is the difference people actually
// notice.
//
// Note also which set you should loop over. a.Intersect(b) and b.Intersect(a) contain
// the same elements, but looping over the *smaller* one does less work -- and Except
// is not symmetric at all, so its loop is forced.
//
// Time:  Add / Contains / Remove              O(1) average, O(n) worst case
//        Count / IsEmpty                      O(1)
//        ToArray / Clear                      O(Capacity + Count)
//        Union / Intersect / Except           O(size of the sets involved)
// Space: whatever the inner table costs, plus one int per entry that nobody reads.
//        A real implementation would store nothing at all in the value slot -- which
//        is why Java's is a HashMap<E, Object> sharing one static PRESENT instance,
//        and why a from-scratch set usually just deletes the value array.
//
// Porting this to C++
// -------------------
//   * The inner table is a member by value, not a pointer, so this class needs no
//     destructor and no deleted copy constructor -- but HashTableChaining itself has
//     both, and a class holding a non-copyable member is itself non-copyable. That
//     falls out for free and is worth confirming in the C++ file.
//   * The three set operations return by value there, which is a copy of a
//     non-copyable type -- so they build the result locally and return it, and the
//     compiler moves it. That is a genuinely useful thing to have met once.

namespace Dsa.HashTables;

/// <summary>
/// A set of strings, built out of a hash table by ignoring its values.
/// </summary>
public sealed class HashSet
{
    /// <summary>
    /// The value stored under every key. Never read. Named rather than written as a
    /// bare 0 at three call sites, so that it is obvious it carries no meaning.
    /// </summary>
    private const int Present = 0;

    /// <summary>
    /// The whole of this class's state. Note that it is readonly: the table is
    /// created once and never replaced, because nothing here ever needs to swap it.
    /// </summary>
    private readonly HashTableChaining _entries;

    public HashSet() => _entries = new HashTableChaining();

    /// <summary>
    /// A set with a chosen starting capacity, passed straight through to the table.
    /// The tests use it to force collisions.
    /// </summary>
    public HashSet(int capacity) => _entries = new HashTableChaining(capacity);

    /// <summary>How many distinct values are in the set.</summary>
    public int Count => _entries.Count;

    public bool IsEmpty => _entries.IsEmpty;

    /// <summary>The inner table's capacity. Here so the tests can see it.</summary>
    public int Capacity => _entries.Capacity;

    /// <summary>
    /// Adds <paramref name="value"/>. Returns true if it was added, false if it was
    /// already there.
    /// </summary>
    public bool Add(string value)
    {
        // TODO: implement. The one method where the set differs from the table it is
        // made of, and the whole difference is in the return value.
        //
        // The table's Put says nothing about whether the key was new -- it overwrites
        // silently, because for a map that is the sensible behaviour. A set has to
        // report it: `if (set.Add(x))` is how "have I seen this before?" is actually
        // written, and it is the reason Add returns bool rather than void.
        //
        // So: if _entries.ContainsKey(value), return false and change nothing.
        // Otherwise _entries.Put(value, Present) and return true.
        //
        // That is two lookups for one insert, which is a real cost and is what
        // composition charges you here: a set built *into* the table could report
        // newness from the single probe it was already doing. The BCL's HashSet<T>.Add
        // does exactly that. Whether two O(1) lookups or one O(1) lookup matters is a
        // question about your program, not about the structure -- but know that you
        // paid it, and know that the fix is to widen the table's contract rather than
        // to abandon composition.
        //
        // A null value throws, from inside HashOf, with no guard needed here.
        throw new NotImplementedException();
    }

    /// <summary>Whether <paramref name="value"/> is in the set.</summary>
    public bool Contains(string value) => _entries.ContainsKey(value);

    /// <summary>
    /// Removes <paramref name="value"/>. Returns whether it was there. Pure
    /// delegation: the table already returns exactly this.
    /// </summary>
    public bool Remove(string value) => _entries.Remove(value);

    /// <summary>Drops every value.</summary>
    public void Clear() => _entries.Clear();

    /// <summary>The values, in no particular order.</summary>
    public string[] ToArray() => _entries.Keys();

    /// <summary>
    /// A new set holding every value that is in this set or in
    /// <paramref name="other"/> or both. Neither operand is modified.
    /// </summary>
    public HashSet Union(HashSet other)
    {
        // TODO: implement. Make a new HashSet, Add everything from this set's
        // ToArray, Add everything from other's, return it.
        //
        // Duplicates need no special handling at all -- adding a value twice is what
        // Add is defined to cope with, and it returns false the second time. That is
        // the entire reason this is four lines rather than a merge.
        //
        // Throw ArgumentNullException on a null `other`. This is the first method in
        // the chapter where null is a bad *argument* rather than an unhashable key, so
        // it is the one place the guard has to be written by hand.
        throw new NotImplementedException();
    }

    /// <summary>
    /// A new set holding every value that is in both this set and
    /// <paramref name="other"/>. Neither operand is modified.
    /// </summary>
    public HashSet Intersect(HashSet other)
    {
        // TODO: implement. Make a new HashSet, then loop over one set's values adding
        // those the other Contains.
        //
        // Which one to loop over is a real choice and worth making deliberately: the
        // result is the same either way, but the loop runs once per element of
        // whichever set you walk, so walking the smaller one is strictly less work.
        // Compare this.Count with other.Count and walk the smaller. It is two extra
        // lines and it is the difference between O(min) and O(max).
        //
        // Null check as in Union.
        throw new NotImplementedException();
    }

    /// <summary>
    /// A new set holding every value that is in this set but not in
    /// <paramref name="other"/>. Neither operand is modified.
    /// </summary>
    public HashSet Except(HashSet other)
    {
        // TODO: implement. Loop over this set's values, add the ones other does not
        // contain.
        //
        // No choice about which set to walk this time. Except is the only one of the
        // three that is not symmetric -- a.Except(b) and b.Except(a) are different
        // sets -- so the loop is over `this` and nothing else will do. Worth pausing
        // on: the asymmetry is why the parameter is named `other` rather than
        // something neutral.
        //
        // Null check as in Union.
        throw new NotImplementedException();
    }
}
