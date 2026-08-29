// The hash function, shared by both tables  [structure]
//
// Not a catalogue item. hash-table-chaining.hpp and hash-table-open-addressing.hpp
// disagree about everything except this, so it is written once and lives here.
//
// What a hash function has to be
// ------------------------------
// Only two things are required, and they are easy:
//
//   1. Deterministic -- the same key gives the same number every time, within a run.
//      If it does not, a key you stored can never be found again.
//   2. Equal keys give equal hashes. Trivially true when the hash is computed from
//      the characters, which is the only sane way to compute it.
//
// Different keys giving different numbers is *not* required. It is impossible --
// there are more strings than there are 64-bit numbers -- and the whole chapter is
// built on the assumption that it fails.
//
// The third property is not required and is the entire point:
//
//   3. Spread. Similar keys should produce dissimilar numbers. "user1" and "user2"
//      must land in unrelated buckets, or a table full of sequential keys piles them
//      into a handful of chains.
//
// A hash satisfying 1 and 2 but not 3 is *correct* and useless: every correctness case
// in the suite passes, and every operation is O(n). That is why the suite checks
// distribution as well as determinism, and it is the only place in this repo where a
// test asserts something statistical.
//
// FNV-1a, which is what to write here
// -----------------------------------
// Start from a fixed odd number, and for each byte of the key: XOR it in, then
// multiply by a fixed prime.
//
//     hash = offset_basis
//     for each byte b of key:
//         hash = hash XOR b
//         hash = hash * prime
//
// The XOR mixes the new byte into the low bits. The multiply smears those low bits
// upwards across the whole word, so a one-character difference at the end of a long
// key changes the entire result. A prime multiplier avoids sharing factors with the
// table capacity, which would systematically waste buckets.
//
// The constants below are the 64-bit FNV pair, because std::size_t is 64 bits here.
// The C# file uses the 32-bit pair, for the same reason in reverse -- its accumulator
// is a uint. Neither is more correct; a hash function only has to agree with itself.
//
// Deliberately not a strong hash. It is trivially reversible, and a hostile client can
// generate as many colliding keys as it likes, which is a real denial-of-service
// against any server that hash-tables untrusted input. Production tables seed a random
// value per process to make that impractical. This one does not, because a
// deterministic hash is a testable hash.
//
// ---------------------------------------------------------------------------
// The overflow is the mechanism, not a bug -- and here it is also the law
// ---------------------------------------------------------------------------
// Multiplying a 64-bit number by 1099511628211 overflows almost immediately, and the
// discarded high bits are exactly what makes the result look random.
//
// This works only because the accumulator is **unsigned**. Unsigned overflow in C++ is
// defined to wrap; *signed* overflow is undefined behaviour, which means an optimiser
// may assume it never happens and delete the code that copes with it. Writing this
// with a std::int64_t accumulator is not a style choice -- it is a bug that compiles
// cleanly, passes at -O0, and changes behaviour at -O2.
//
// C# has no such rule (its signed overflow is defined to wrap) which is why that file
// can say "use uint anyway, for clarity" and this one has to say "use an unsigned type
// or the program is meaningless".
//
// ---------------------------------------------------------------------------
// New C++ in this file
// ---------------------------------------------------------------------------
//   namespace dsa::hashing     a nested namespace, written with the C++17 shorthand
//                              rather than as two nested blocks. These are free
//                              functions, not members: there is no state, so a class
//                              would only be a namespace with extra ceremony. C# had
//                              to make it a static class because C# has no free
//                              functions.
//
//   std::uint64_t              a fixed-width integer from <cstdint>. `unsigned long`
//                              is 32 bits on Windows and 64 on Linux; this is 64
//                              everywhere, which a hash function very much needs.
//
//   static_cast<unsigned char> the cast in the loop. std::string's elements are plain
//                              `char`, whose signedness is implementation-defined --
//                              on this compiler it is signed, so a byte above 127
//                              sign-extends to a huge value when widened. Two
//                              compilers would then hash the same key differently.
//                              Casting through unsigned char first is the fix, and it
//                              is a bug that only appears with non-ASCII keys.
#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace dsa::hashing {

/// FNV-1a's 64-bit offset basis. Not magic -- any odd number with a decent bit
/// pattern would do.
inline constexpr std::uint64_t offset_basis = 14695981039346656037ULL;

/// FNV-1a's 64-bit multiplier: a prime chosen for its bit pattern.
inline constexpr std::uint64_t prime = 1099511628211ULL;

/// A hash of `key`.
inline std::size_t hash_of(const std::string &key) {
    // TODO: implement. Start a std::uint64_t accumulator at offset_basis, then for
    // each char in the key: XOR in static_cast<unsigned char>(c), then multiply by
    // prime. Return the accumulator as a std::size_t.
    //
    // A range-for -- `for (char c : key)` -- is the clearest loop.
    //
    // Do not cast the char straight in. `hash ^= c` sign-extends a byte above 127 into
    // an enormous 64-bit value on any compiler where char is signed, so the same key
    // hashes differently depending on the compiler. static_cast<unsigned char>(c)
    // first, always. It costs nothing and it is a bug you will otherwise meet once, in
    // production, in a file with an accented character in it.
    //
    // No null check, and none is possible: a std::string is a value and there is no
    // null one. The C# file's ArgumentNullException guard has no counterpart here,
    // which is one of the few places C++ has strictly fewer failure modes.
    //
    // An empty key is a perfectly good key and must not be special-cased. The loop
    // simply does not run and the result is offset_basis.
    (void)key;
    throw std::logic_error("hashing::hash_of");
}

/// The index in a table of `capacity` slots that `key` belongs in. Always in
/// [0, capacity).
inline std::size_t bucket_of(const std::string &key, std::size_t capacity) {
    // TODO: implement. hash_of(key) % capacity, and that really is the whole method.
    //
    // Note what is *not* here, and go and read the C# version of this function to see
    // it. There, HashOf returns an int, roughly half of all keys hash to a negative
    // one, and `negative % capacity` is negative in C# -- so that file needs a
    // sign-masking step and a warning about Math.Abs throwing on int.MinValue.
    //
    // std::size_t is unsigned, so none of that exists. The modulo of an unsigned value
    // is always in range, by definition. This is the same unsignedness that made
    // (index - 1) / 2 a trap in the heaps chapter, being helpful for once, and it is
    // worth having the two files open side by side at this line.
    //
    // capacity is never zero when this is called -- both tables allocate their buckets
    // in the constructor and reject a capacity of 0 there -- so there is no
    // divide-by-zero guard. If you want one, the bug is in the caller.
    (void)key;
    (void)capacity;
    throw std::logic_error("hashing::bucket_of");
}

} // namespace dsa::hashing
