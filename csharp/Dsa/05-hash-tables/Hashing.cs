// The hash function, shared by both tables  [structure]
//
// Not a catalogue item. HashTableChaining and HashTableOpenAddressing disagree about
// everything except this, so it is written once and lives here.
//
// What a hash function has to be
// ------------------------------
// Only two things are *required*, and they are easy to satisfy:
//
//   1. Deterministic. The same key must give the same number every time, within a
//      run. If it does not, a key you stored can never be found again.
//   2. Equal keys give equal hashes. Trivially true when the hash is computed from
//      the characters, which is the only sane way to compute it.
//
// Note what is not required: different keys giving different numbers. That is
// impossible -- there are more strings than there are ints -- and a hash table is
// built on the assumption that it fails.
//
// The third property is not required but is the whole point:
//
//   3. Spread. Keys that are similar should produce numbers that are not. "user1"
//      and "user2" must land in unrelated buckets, or a table full of sequential keys
//      piles them all into a handful of chains.
//
// A hash function satisfying 1 and 2 but not 3 is *correct* and useless: every test
// in the suite passes, and every operation is O(n). That is why HashingTests checks
// distribution as well as determinism, and it is the only place in this repo where a
// test asserts something statistical.
//
// FNV-1a, which is what to write here
// -----------------------------------
// Start from a fixed odd number, and for each byte of the key: XOR it in, then
// multiply by a fixed prime. Both steps matter.
//
//     hash = 2166136261
//     for each byte b of key:
//         hash = hash XOR b
//         hash = hash * 16777619
//
// The XOR mixes the new byte into the low bits. The multiply is what smears those
// low bits upwards across the whole 32-bit word, so that a one-character difference
// at the end of a long key changes the entire result. Multiplying by a prime avoids
// the multiplier sharing factors with the table capacity, which would systematically
// waste buckets.
//
// It is deliberately not the strongest hash available -- it is the one you can write
// from memory, and it is genuinely good enough for a hash table. (It is not good
// enough for anything security-related, and it is not meant to be: it is trivially
// reversible, and a hostile client can generate as many colliding keys as it likes.
// Production tables seed a random value per process to make that attack impractical.
// This one does not, because a deterministic hash is a testable hash.)
//
// The overflow is not a bug
// -------------------------
// Multiplying a 32-bit number by 16777619 overflows almost immediately, and that is
// the mechanism, not an accident -- the discarded high bits are exactly what makes
// the result look random. C# throws on overflow only inside a `checked` block, and
// arithmetic is unchecked by default, so this works as written. But `unchecked` is
// worth writing explicitly anyway, because it tells the next reader that the overflow
// is intended, and because a project that turns on CheckForArithmeticOverflow would
// otherwise break this file and nothing else.
//
// Use uint for the accumulator, not int. Signed overflow is defined in C# so int
// would also work, but the shifting-and-multiplying is easier to reason about when
// every bit is a magnitude bit and nothing is a sign.

namespace Dsa.HashTables;

/// <summary>
/// The hash function both tables in this chapter use, and the arithmetic that turns
/// its result into a bucket index.
/// </summary>
public static class Hashing
{
    /// <summary>
    /// FNV-1a's starting value. Not magic -- it is FNV's chosen offset basis, and any
    /// odd number with a decent bit pattern would work.
    /// </summary>
    private const uint OffsetBasis = 2166136261;

    /// <summary>FNV-1a's multiplier: a prime chosen for its bit pattern.</summary>
    private const uint Prime = 16777619;

    /// <summary>
    /// A hash of <paramref name="key"/>. May be any int, including a negative one --
    /// see <see cref="BucketOf"/>, which is where that matters.
    /// </summary>
    public static int HashOf(string key)
    {

        if (key == null) throw new ArgumentNullException("key");
        uint accumulator = OffsetBasis;
        foreach(char c in key)
        {
            unchecked
            {
                accumulator = accumulator ^ c;
                accumulator = accumulator * Prime;
            }
        }
        return (int) accumulator;
    }

    /// <summary>
    /// The index in a table of <paramref name="capacity"/> slots that
    /// <paramref name="key"/> belongs in. Always in [0, capacity).
    /// </summary>
    public static int BucketOf(string key, int capacity)
    {

        return (HashOf(key) & 0x7FFFFFFF) % capacity;
    }
}
