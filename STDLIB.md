# How the standard libraries do it

For every structure in `tools/catalog.txt`, this is what the six languages actually ship
in their standard libraries: which design they picked, how it differs from the textbook
version, and where they disagree with each other.

You implement the textbook version in this repo. This file is the other half — what a
production library does once it has to care about cache lines, ABI stability, hash
flooding, and twenty years of back-compat. The disagreements are the interesting part:
when two languages solve the same problem differently, the reason is almost always a
constraint one of them accepted and the other refused.

A section gets written when you start the chapter. The topics listed at the bottom are
not written yet.

Versions this was written against: .NET 9, C++20 (libstdc++ 14 / libc++ 19 / MSVC STL),
Python 3.13, Node 22 (V8 12.4), Java 17, Go 1.26.

---

## 01-arrays — the growable array

| | Type | Backing | Growth |
|---|---|---|---|
| C# | `List<T>` | `T[]` | ×2, first add allocates 4 |
| C++ | `std::vector<T>` | one heap block | ×2 (libstdc++, libc++), ×1.5 (MSVC) |
| Python | `list` | array of `PyObject*` | ~×1.125 + 6, rounded |
| JS | `Array` | V8 `FixedArray` | ~×1.5 + 16 |
| Java | `ArrayList<E>` | `Object[]` | ×1.5 (`old + (old >> 1)`), default 10, allocated lazily |
| Go | `[]T` via `append` | one heap block | ×2 below 256 elements, then a curve tapering toward ×1.25 |

**Everyone amortizes, nobody agrees on the factor.** ×2 is the simplest proof of O(1)
amortized append. ×1.5 is the *allocator* argument: with ×2, the sum of all previously
freed blocks is always smaller than the next request, so you can never reuse the holes you
left behind; with ×1.5 you eventually can. Whether that matters depends on the allocator,
which is why the three C++ implementations disagree while implementing the same standard.

**Shrinking is the real split.** Python's `list` shrinks when it drops below half full.
C#, C++, Java and Go never shrink on removal — `vector::shrink_to_fit` is a *non-binding
request*, and `List<T>.Capacity` has to be assigned by hand. A long-lived list that once
spiked to a million elements holds that memory forever unless you ask.

**Growth is not the only cost in C++.** Reallocating a `std::vector<T>` has to move every
element. If `T`'s move constructor is not `noexcept`, `vector` cannot use it — it would
have no way to roll back a half-finished reallocation and still provide the strong
exception guarantee — so it *copies* instead. A
`static_assert(std::is_nothrow_move_constructible_v<T>)` on your own types is how you catch
that. Nothing analogous exists in the GC languages, where growth moves references, never
objects.

**Go's `append` is the one that can surprise you**, because the slice header is a value.
`append` returns a new header; if it did not have to grow, that header points at the same
backing array as the old one, and writes through either are visible to both.

**JS arrays are not arrays.** V8 tracks an *elements kind* per array (`PACKED_SMI`,
`PACKED_DOUBLE`, `PACKED_ELEMENTS`, and a `HOLEY_` variant of each). Transitions only go
one way — once holey, always holey — and a holey array gives up the fast path on every
read, because a hole has to fall back to a prototype-chain lookup. `delete arr[i]` or
assigning past the end does this. Make it sparse enough and V8 abandons the array
representation entirely for a hash dictionary.

## 02-linked-lists

| | Type | Shape |
|---|---|---|
| C# | `LinkedList<T>` | doubly linked, **circular** — `Last` is `Head.Prev` |
| C++ | `std::list<T>` | doubly linked, one sentinel node, so `end()` is a real node |
| C++ | `std::forward_list<T>` | singly linked, no `size()` at all |
| Java | `LinkedList<E>` | doubly linked, null-terminated, separate `first`/`last` |
| Python | — | none; `collections.deque` links *blocks*, not elements |
| JS | — | none |
| Go | `container/list` | doubly linked, circular, root sentinel |

**The sentinel is the design decision.** A circular list with a dummy node has no null
checks and no special case for "insert into empty" or "remove the only element" — the code
you write for the middle is the code that works at the ends. That is why three of these
picked it. The null-terminated version (Java) reads more obviously in a debugger and saves
one node. Your `DoublyLinkedList` can go either way; write it both ways and the sentinel
version is noticeably shorter.

**`std::forward_list` has no `size()`,** deliberately: an O(1) count costs a word per list
and an increment per operation, which is exactly what you gave up `std::list` for. It also
explains `insert_after` / `erase_after` — with only a next pointer you cannot delete the
node an iterator names, so the API names its predecessor instead. Compare `std::list::size()`,
which *is* O(1) since C++11 — a breaking ABI change the committee accepted because an O(n)
`size()` surprised everyone.

**Almost nobody uses these.** Java's own docs point you at `ArrayDeque`. Pointer chasing
loses to a contiguous array for nearly every real workload: each node is a separate cache
miss, and the per-node overhead (two pointers plus an allocation header) often exceeds the
payload. The structure survives for the one thing an array genuinely cannot do — O(1)
splice with references that stay valid. `std::list::splice`, moving a range between two
lists in constant time, has no `vector` equivalent.

**Python's `deque` is the interesting hybrid:** a doubly linked list whose nodes are
64-element blocks. One cache miss buys 64 elements instead of 1, both ends stay O(1), and
`d[i]` is O(n) with a tiny constant. It is the shape you would actually reach for.

## 03-stacks

| | Type | Really is |
|---|---|---|
| C# | `Stack<T>` | array + `_size`, ×2 growth |
| C++ | `std::stack<T>` | adaptor; default container is `std::deque<T>` |
| Java | `Stack<E>` | legacy: extends `Vector`, synchronized, **and** indexable |
| Java | `ArrayDeque<E>` | what you are supposed to use instead |
| Python | `list` | `append` / `pop` |
| JS | `Array` | `push` / `pop` |
| Go | `[]T` | `append` / reslice |

**Half of these decided a stack does not need a type.** Python, JS and Go ship none — the
dynamic array already has the two operations, at the end where they are cheap. Take that
as a design opinion: `ArrayStack` is a *restriction* of a dynamic array, not a new
structure, and the restriction is the entire value it adds.

**`std::stack` defaults to `deque`, not `vector`,** which surprises people who read it as
"vector with a smaller API". The reason is that `deque` grows without moving existing
elements, so pushing never invalidates a reference to something already on the stack and
never pays a bulk copy. You can override it — `std::stack<int, std::vector<int>>` is
usually faster in practice for small trivial types, because contiguity beats stability.

**Java's `Stack` is a museum piece,** and a good lesson in why "just inherit" is a trap:
because it extends `Vector`, `stack.get(0)` and `stack.insertElementAt(x, 3)` are part of
its public API forever. A stack that lets you reach into the middle is not a stack. Every
method is `synchronized` too, so you pay for locking you did not ask for.

**Min-stack exists in no standard library.** It is an interview structure — but the
technique (carry an auxiliary stack of running minima, so every element knows the answer
for its own depth) is the same idea as a monotonic stack, which does show up in real code
for next-greater-element scans.

## 04-queues

| | Type | Really is |
|---|---|---|
| C# | `Queue<T>` | circular buffer over `T[]` — `_head` / `_tail` / `_size` |
| C++ | `std::queue<T>` | adaptor over `std::deque<T>` |
| C++ | `std::deque<T>` | array of pointers to fixed-size chunks |
| Java | `ArrayDeque<E>` | circular buffer, **capacity forced to a power of two** |
| Python | `collections.deque` | doubly linked list of 64-element blocks |
| JS | `Array` | `push` / `shift` — and `shift` is O(n) |
| Go | `[]T`, or a channel | no queue type; a buffered channel *is* a circular buffer |

**The circular buffer is the consensus answer,** and your `CircularQueue` is genuinely what
C# and Java ship. The one refinement they add: Java rounds capacity up to a power of two so
the wrap is `(i + 1) & (capacity - 1)` instead of `% capacity`. Integer division is an order
of magnitude slower than a mask, and this is the hot path. C# keeps the
`if (++i == length) i = 0` form instead, which branch-predicts well.

**A full circular buffer is indistinguishable from an empty one** if you store only head
and tail — both give `head == tail`. Three ways out: keep an explicit `size` (C#), leave one
slot permanently empty (the textbook fix), or keep monotonically increasing indices and mask
on use. Which one you chose is the whole design of that exercise.

**`std::deque` is not a ring buffer.** It is a map of fixed-size blocks, which is how it gets
O(1) push at both ends *and* O(1) random access *and* stable pointers to existing elements.
The cost is an extra indirection on every `operator[]`, and a block size that is an
implementation detail with one bad default: libstdc++ uses 512 bytes per block, libc++ takes
the larger of 4096 bytes or 16 elements, and MSVC uses 16 *bytes* — so on MSVC a
`deque<int>` holds four elements per block and the index map is nearly as large as the data.
That is the single biggest performance difference between the three C++ standard libraries.

**JS `shift()` is the trap.** Semantically it reindexes every element: O(n). V8 special-cases
small backing stores with a `memmove` and left-trims larger ones, but neither is a guarantee
to build on. A queue in JS should be two indices into an array, or a ring buffer — the same
thing you are implementing here.

## 05-hash-tables

| | Type | Collisions | Order |
|---|---|---|---|
| C# | `Dictionary<K,V>` | chaining, but through **indices into one flat entry array** | insertion order, until the first removal |
| C++ | `std::unordered_map` | chaining with real nodes — **effectively mandated** | unspecified |
| Java | `HashMap<K,V>` | chaining, promoting a bucket to a **red-black tree** at 8 entries | unspecified |
| Python | `dict` | open addressing, perturbed probe; **compact** since 3.6 | insertion order, guaranteed since 3.7 |
| Go | `map[K]V` | open addressing; **Swiss Tables** since 1.24 | deliberately **randomized** |
| JS | `Map` | chaining over an ordered hash table | insertion order, in the spec |

This is the chapter with the widest spread, and every reason is visible in the API.

**C# chains without pointers.** `Dictionary<K,V>` holds `int[] _buckets` and
`Entry[] _entries`, where each entry is `{ hashCode, next, key, value }` and `next` is an
*index into `_entries`*, not a reference. The chain is a linked list, but every node lives in
one contiguous array allocated once. That is why enumerating a `Dictionary` is fast, and why
(as an implementation detail) it comes out in insertion order — you are walking `_entries`
linearly, not chasing buckets. Removals push their slot onto a free list that the next insert
reuses, and *that* is where the order breaks, so do not rely on it. Bucket count is prime, and
it uses a multiply-shift `fastmod` to avoid the division.

**C++ cannot do that, and the standard is why.** `unordered_map` guarantees that references
and pointers to elements survive a rehash, and exposes a bucket interface (`bucket_count`,
`local_iterator`, `begin(n)`). Both requirements force node-based chaining — an open-addressed
table moves elements as it probes, and has no buckets to iterate. libstdc++ goes further and
threads *all* nodes onto one singly linked list, each bucket pointing at the node *before* its
first, so a full traversal is a single list walk. The result is correct, stable, and
noticeably slower than everyone else's, because every lookup is a pointer chase into a random
cache line. It is the textbook example of a standard over-specifying: the committee froze an
implementation, and no vendor can fix it without breaking ABI.

**Java treeifies.** Buckets are singly linked nodes, capacity is a power of two, and the hash
is spread with `h ^ (h >>> 16)` — because masking to a power of two throws away the high bits,
and plenty of `hashCode()` implementations put their entropy up there. Load factor is 0.75.
The distinctive part: when a bucket reaches 8 entries *and* the table is at least 64 slots,
that bucket converts to a red-black tree, turning the worst case from O(n) into O(log n); it
converts back at 6. That is a direct hash-flooding defence — an attacker who can choose keys
could otherwise drive every key into one bucket and turn each lookup into a linear scan.

**Python is compact, and that is why it is ordered.** A `dict` is a sparse `indices` array of
small ints plus a dense `entries` array of `{hash, key, value}` appended in insertion order.
Lookup probes `indices` (open addressing, `j = 5*j + 1 + perturb`, with `perturb` seeded from
the full hash so probe sequences stay spread out), gets an index, and reads `entries[i]`.
Insertion order falls out for free, became a language guarantee in 3.7, and a sparse array of
ints costs far less than a sparse array of full entries — that redesign cut dict memory by
roughly a third. Deleted slots leave a tombstone that probes skip until the next resize
compacts them. Instance `__dict__`s additionally share one key table across all instances of a
class.

**Go rewrote its map twice.** Through 1.23 it was buckets of exactly 8 slots, each carrying a
byte of the top hash bits (so a mismatch is rejected without touching the key) with overflow
buckets chained on, and rehashing spread incrementally across later writes. Since 1.24 it is
Swiss Tables: open addressing in groups of 8, with a control word holding one metadata byte per
slot so one word-wide comparison tests all 8 candidates at once. The other two things to know
are language decisions rather than implementation ones — iteration starts at a random offset
*on purpose*, so nobody can depend on the order, and a concurrent read+write is detected by the
runtime and crashes the program instead of silently corrupting the table.

**Hash flooding is why your hash function is not the library's.** C# switches a string-keyed
dictionary to a randomized comparer once any bucket sees 100 collisions; Python and Go seed
their hashes per process; Java treeifies. Every one of these libraries assumes an adversary can
choose keys. The textbook version you are implementing does not.

**Nobody doubles just because the table is dirty.** Growing and reclaiming are two different
reasons to rehash, and the libraries that use tombstones keep them apart. CPython triggers a
resize when *fill* (live plus dummies) passes 2/3, but sizes the new table from `used` alone —
`GROWTH_RATE` is `used * 3` rounded up to a power of two — so a dict that has been churned into
mostly tombstones rebuilds at roughly its live size and can come out *smaller* than it went in.
Abseil's Swiss Tables make the same split explicitly: `rehash_and_grow_if_necessary` checks
whether live elements occupy less than about 78% of capacity, and if so calls
`drop_deletes_without_resize` — same array, tombstones swept, no allocation. Growth is the
fallback, not the reflex.

The reason to care is that tombstone accumulation is driven by *turnover*, not by size. A
30-entry table that replaces its contents a thousand times generates a thousand tombstones; if
every reclamation also doubles, capacity tracks total historical inserts instead of live ones.

**Shrinking on delete is a different question, and almost everyone declines.** C#'s
`Dictionary` has no tombstones to reclaim — a removed entry goes on a free list that the next
insert pops — but it also never shrinks; `TrimExcess` is manual and exists precisely because
the table won't do it for you. Java's `HashMap` and C++'s `unordered_map` likewise only ever
grow (`rehash` is caller-driven). Go's map has never shrunk, before or after Swiss Tables:
delete every key from a million-entry map and you still hold the buckets. The shared reasoning
is that shrinking punishes the oscillating workload — fill, drain, fill again — by paying for a
rebuild twice, and a caller who knows the table is done growing can say so. V8's `Map` is the
outlier that does compact and shrink its ordered hash table when deleted entries pile up,
because it has to keep insertion order and therefore cannot reuse holes in place; I'm not
certain of the current threshold.

**Sets are the same table with the value dropped** in five of the six. Python's `set` is the
exception worth noting: it is *not* a dict with dummy values — it has its own open-addressing
implementation tuned for membership tests, probing a few adjacent slots linearly before it
starts perturbing, because a hit in the same cache line is nearly free.

## 06-trees

| | Ordered map | Implementation |
|---|---|---|
| C# | `SortedDictionary<K,V>` | red-black tree |
| C# | `SortedList<K,V>` | two parallel sorted arrays — O(log n) lookup, O(n) insert |
| C++ | `std::map` / `std::set` | red-black tree |
| Java | `TreeMap` / `TreeSet` | red-black tree |
| Python | — | none; `bisect` over a sorted `list` is the stdlib answer |
| JS | — | none |
| Go | — | none; sort the keys, or `slices.BinarySearch` |

**Red-black won everywhere, and AVL lost.** Both are O(log n); the difference is what they
optimize. AVL keeps height within 1 and is measurably better for lookup-heavy loads;
red-black tolerates a subtree twice as deep as its sibling and in exchange needs at most 2
rotations per insert and 3 per delete, against AVL's O(log n) rotations on delete. Library
authors picked cheaper writes. AVL survives where reads dominate and the structure is nearly
static. Implementing AVL is still the right exercise, because its rebalancing cases are
visible and instructive; red-black's are correct but not.

**`std::map` is a red-black tree because the standard nearly says so.** It requires O(log n)
operations, ordered iteration, and *iterators that stay valid across insertion and unrelated
erasure* — which rules out any array or B-tree shape that moves elements. Hence: one node per
element, one cache miss per level, tens of bytes of overhead per `int`. That is where the "use
`boost::flat_map`" advice comes from — a sorted vector beats `std::map` for lookup-heavy small
maps by a wide margin, at the cost of O(n) insert. C#'s `SortedList<K,V>` is exactly that
flat map, shipped in the box.

**Two languages ship nothing at all.** Python's answer is `bisect` plus a list, or the
third-party `sortedcontainers` — which is notably not a tree either, but a list of small lists,
on the argument that `memmove` on a modern CPU is fast enough that O(n) with a tiny constant
beats O(log n) pointer chasing until n is very large. Go's answer is to collect the keys and
sort them. That both languages got away with it says something about how often ordered
iteration is actually needed versus how often it is reached for.

**Segment trees and Fenwick trees appear in no standard library, ever.** They are competitive-
programming structures: both answer range queries in O(log n), the Fenwick tree in a third of
the code and half the memory but only for invertible operations (sums, xor — not min), the
segment tree for anything associative, with lazy propagation for range updates. Both live in a
flat array with implicit children (`2i` / `2i+1` for the segment tree, the `i & -i` low-bit
trick for the Fenwick tree), which is exactly why they are fast: no pointers, no allocation,
perfect locality. It is the same flat-array-as-tree idea the heap chapter uses.

**But every one of the six ships the *static* half of the problem.** Prefix sums over an
array that never changes are a one-pass loop, and the libraries all provide it: C++
`std::partial_sum` (`<numeric>`, since C++98) with `std::inclusive_scan` /
`std::exclusive_scan` added in C++17 so the operation can be parallelized -- which is why
they demand associativity where `partial_sum` only demanded a left fold; Java
`Arrays.parallelPrefix` (Java 8), in place, same associativity requirement for the same
reason; Python `itertools.accumulate` (3.2, arbitrary binary op since 3.3, `initial=` since
3.8). C# has no cumulative operator in LINQ at all -- MoreLINQ's `Scan` is what people
reach for -- and JS and Go have nothing, so a `reduce` pushing into an array, or a loop.

That split is the whole reason this chapter's two structures exist. The libraries answered
the case where the array is frozen, because it is a loop and it is cheap to ship. Nobody
answered the case where elements keep changing, because the moment they do, the prefix
array is O(n) per write and you need a Fenwick tree -- and a Fenwick tree is not a general
enough thing to standardize. It only works for invertible operations, it wants a fixed
length, and the people who need it are competitive programmers and codec authors, who
write their twenty lines and move on.

## 07-heaps

| | Type | Shape | Notes |
|---|---|---|---|
| C# | `PriorityQueue<TElement,TPriority>` | **4-ary** min-heap in an array | .NET 6+, unstable, no update-priority |
| C++ | `std::priority_queue` | binary **max**-heap adaptor over `vector` | the `push_heap`/`pop_heap` underneath are public |
| Java | `PriorityQueue<E>` | binary min-heap over `Object[]` | unstable; its iterator is *not* in order |
| Python | `heapq` | binary min-heap over a plain `list` | functions, not a class |
| Go | `container/heap` | binary min-heap over *your* type | you supply `Len/Less/Swap/Push/Pop` |
| JS | — | none | |

**C++ is the only max-heap.** `std::priority_queue` uses `std::less` and pops the *largest*;
everyone else pops the smallest, because the common uses (Dijkstra, k-smallest, schedulers)
want a min-heap. For a min-heap in C++ you write `priority_queue<int, vector<int>, greater<int>>`;
in Python you negate.

**C# went 4-ary, and it is the one real algorithmic difference here.** A d-ary heap is
shallower — log₄n levels instead of log₂n — so sift-*up*, which walks straight toward the root,
does half the comparisons and touches half the cache lines. Sift-down gets worse: each level
now costs 4 comparisons to pick the smallest child instead of 2. Since insert sifts up and only
extract sifts down, and 4 children fit neatly in a cache line, the trade pays. Your binary heap
is the textbook version; the interesting follow-up exercise is parameterizing `d` and finding
where the crossover lands.

**Nobody supports decrease-key.** Not one of the six exposes it, even though Dijkstra is its
motivating use case: it requires knowing where each element currently sits in the array, which
means an index map maintained on every swap, which taxes every other user of the heap. The
universal workaround is lazy deletion — push the improved entry as a duplicate and skip
anything you pop that you have already finalized. Go's `container/heap` is the exception that
proves the rule: it can offer `heap.Fix(h, i)` precisely because you already own `Swap` and can
record positions yourself.

**Python's `heapq` shows off one optimization worth stealing.** Its sift-down does not compare
the sunk element at each level; it moves the smaller child up unconditionally all the way to
the bottom, then sifts the element back up from there. The sunk element came from a leaf, so it
almost always belongs near the bottom anyway, and this halves the comparisons in the average
case. It is Knuth's trick, and it is why `heappushpop` and `heapreplace` exist as single
operations rather than a push followed by a pop.

**`make_heap` is O(n), not O(n log n)** — heapify from the middle downward, and the levels
where sifting is expensive contain almost no nodes. That is the argument for
`heapq.nlargest(k, xs)` over `sorted(xs)[:k]`, and for building a heap in one pass rather than
pushing n times.

**Not one of the six ships a stable priority queue, and four of them document the
workaround you are about to write.** Java's javadoc is blunt -- "operations on this class make
no guarantees about the ordering of elements with equal priority" -- and tells you to add a
secondary key. .NET says the same of `PriorityQueue<TElement,TPriority>`; the standard fix
there is to make `TPriority` a `(priority, seq)` tuple with your own `IComparer`, which is the
sequence stamp in this file wearing a different type. `std::priority_queue` inherits the
instability from `push_heap`/`pop_heap` and says nothing further.

**Python's `heapq` docs print the recipe outright** -- push `[priority, next(counter), task]`
with an `itertools.count()` -- and it is worth reading because Python has a *second* reason
C++ and C# do not. Lists and tuples compare element by element, so if the priorities tie and
there is no counter, the comparison falls through to the payloads: either a wrong answer
(alphabetical order masquerading as queue order) or a `TypeError` if the payloads are not
orderable at all. The counter buys determinism and type-safety in one field.

**Go is the only one where this is not a workaround.** `container/heap` makes you write `Less`,
so `if a.pri != b.pri { return a.pri < b.pri }; return a.seq < b.seq` is just the code -- there
is no library policy to route around. The cost is that Go also makes you write `Len`, `Swap`,
`Push` and `Pop`, and `heap.Init`/`heap.Fix` reach back through that interface.

**JS gets stability by having no heap.** With nothing in the language, the common answer is to
keep a sorted array and `sort()` on insert -- O(n log n) per push, but `Array.prototype.sort`
has been *required* to be stable since ES2019, so equal priorities come out in insertion order
with no counter at all. Userland heaps (`heap-js`, `tinyqueue`) are unstable again, like
everyone else's.

**The comparison operator is not the same one in both files, and the standards care.** C++
requires a *strict weak ordering* from a comparator, so `<=` on the raw priorities is not
merely sloppy -- `comp(a, a)` must be false, and `std::sort` and `push_heap` are allowed to run
off the end of a range when it is not. A heap over bare ints has to reach for the loop
structure to handle equal elements; a unique tie-break makes strict `<` correct by
construction. That is a second thing the arrival stamp buys, beyond the promise in the name.

---

## 08-tries

| | Ships a trie? | What its users reach for instead |
|---|---|---|
| C# | no | `SortedSet<T>.GetViewBetween(prefix, prefix + maxChar)` |
| C++ | no | `std::map` + `lower_bound(prefix)`, then walk while the key still matches |
| Java | no | `TreeMap.subMap` / `prefixMap`; Apache Commons `PatriciaTrie` |
| Python | no | `bisect` over a sorted list; `pygtrie`, `marisa-trie` |
| JS | no | a nested object literal, or a prefix-shared regex |
| Go | no | a hand-rolled `map[byte]*node`, or a third-party radix tree |

**Six for six, nobody ships one, and the reason is the key type.** Every associative
container in these libraries is generic over a key it either hashes or compares, and both
of those contracts treat the key as *one opaque value*. A trie needs the opposite: it has
to take the key apart into a sequence of symbols and walk them. So a trie cannot be a
drop-in `Map<K,V>` -- it is a `Map<Sequence<S>,V>`, a narrower type with a constraint no
standard hashing or ordering interface can express. That is why it stays in third-party
packages where the author gets to say "keys are strings" and mean it.

**The substitute everyone reaches for is an ordered map**, because sorted order makes a
prefix contiguous: every key starting with "car" sits in one uninterrupted run between
"car" and the first key that outranks it. So `lower_bound("car")` and walk while
`startswith` holds. It works, and it is worse in three specific ways -- the walk down
costs O(L log n) string comparisons instead of O(L) character steps, each of those
comparisons re-reads the shared prefix it just matched, and "how many keys are under this
prefix?" is a scan rather than a number a node could have carried. What you get in
exchange is a container you already have, with none of the memory cost. For a few thousand
keys that is usually the right call, and the honest reason to write the trie is that
chapter 17's string algorithms and chapter 14's routing-style problems need the node
structure, not just the answer.

**The exact call differs and the availability of it is a real gap.** C++ and Java have
had `lower_bound` / `NavigableMap` forever. .NET took until `SortedSet<T>.GetViewBetween`,
and there is still no `lower_bound` on `SortedDictionary<K,V>` -- a long-standing
complaint, and the reason C# answers to this question tend to reach for a sorted array and
`Array.BinarySearch` instead. Python has no ordered dict-by-key at all (its `dict` is
insertion-ordered, which is a different thing entirely), so the idiom is a sorted `list`
plus `bisect.bisect_left`, and `sortedcontainers` if the list has to change.

**Where tries do ship, they ship path-compressed, not one node per character.** Apache
Commons Collections' `PatriciaTrie`, the Linux kernel's `fib_trie` for the IPv4 routing
table, Redis's `rax` (behind stream IDs and the cluster key index), and the radix tree
inside most HTTP routers are all the same idea: a chain of nodes with one child each
collapses into a single node holding the whole substring. The exercise's version allocates
eleven nodes and eleven dicts for "cartography" and ten of them exist only to have exactly
one child -- which is the allocation and the pointer chase that make a naive trie lose to
a hash set on a real dictionary. Path compression is the single change that fixes it, and
it is a good second pass over the file once the plain version passes.

**The memory-serious versions go further and merge suffixes too.** A DAWG (equivalently a
minimal acyclic finite-state automaton) notices that "-ing" appears under thousands of
prefixes and stores it once, turning the tree into a DAG; spell-checker dictionaries have
shipped this way for decades. `marisa-trie` goes the other direction, into succinct data
structures -- the tree's *shape* is stored as a bit string (LOUDS) rather than as pointers,
which gets an English dictionary into a few megabytes at the cost of being read-only once
built. Both are the same admission: the pointer per character is the problem.

**And the hash set has one more advantage the chapter should be honest about.** Java's
`String` caches its `hashCode` in the object after the first call, so repeated lookups of
the same string skip the hashing entirely -- O(1) with a tiny constant, against a trie's L
dependent pointer dereferences. Python and C# do the same caching for strings. If exact
membership is all you need, the trie does not win, and it does not become competitive
until the question is a prefix.

**JS has the strangest workaround.** With nothing in the language, one common trick for a
fixed word list is to compile it into a prefix-shared regex -- `car(t(ing)?)?` rather than
`car|cart|carting` -- and let the engine's own matcher be the trie. Syntax highlighters and
tokenizers generate these, and it is a trie in every respect except that you never get to
hold it.

---

## 09-graphs

| | Ships a graph? | The canonical answer |
|---|---|---|
| C# | no | QuikGraph (a port of Boost's) |
| C++ | no | Boost Graph Library: `adjacency_list`, `adjacency_matrix` |
| Java | no | Guava `common.graph` (`MutableGraph`, `ValueGraph`, `Network`); JGraphT |
| Python | no | `networkx`; `scipy.sparse.csgraph` for the numeric end |
| JS | no | graphology, cytoscape.js |
| Go | no | gonum `graph` + `graph/simple` |

**An even bigger absence than the trie, and a more deliberate one.** A list or a map has
one shape; a graph has five independent axes -- directed or not, weighted or not, parallel
edges allowed or not, self-loops allowed or not, vertices as indices or as objects -- and
2^5 combinations is not a standard-library type. networkx's answer is to ship four classes
(`Graph`, `DiGraph`, `MultiGraph`, `MultiDiGraph`) that are exactly those axes crossed;
Boost's answer is to make `adjacency_list` a template with seven parameters so you pick the
combination and the container types at compile time. Both are admissions that there is no
single right graph. The two rules the exercise takes -- undirected, no parallel edges, no
self-loops -- are one cell of that table, chosen because they make `remove_edge`
unambiguous.

**The real disagreement is what a vertex is.** networkx, Guava and graphology let a vertex
be any hashable object, so `G["Heathrow"]` works and every edge traversal costs a hash
lookup. Boost with `vecS`, gonum, and every high-performance engine make a vertex an
integer index into an array, so traversal is a memory offset -- and you maintain the
name-to-id map yourself. That factor of "a hash per edge" is invisible in the asymptotics
and enormous in practice, which is why networkx is the tool you explore a graph with and
never the tool you run a billion-edge traversal with. This chapter's files take the
integer-index side, which is what lets the vertex *be* its own index and removes an entire
layer from the code.

**The third representation, which is what production actually uses, is CSR.** Compressed
sparse row is the adjacency list with the per-row objects removed: one flat array of all
the neighbours, concatenated, plus an offsets array saying where each vertex's run starts.
Vertex u's neighbours are `indices[indptr[u]:indptr[u+1]]` -- contiguous, cache-friendly,
no pointer chasing, and zero per-vertex allocation. `scipy.sparse.csgraph` runs on it,
SuiteSparse and every GPU graph library are built on it, and it is what the adjacency list
turns into once the graph stops changing. The catch is exactly that: adding one edge means
rebuilding the arrays, so CSR is for graphs you build once and traverse forever. Worth
writing after this chapter -- it is a good hour and it changes how the list version reads.

**Boost stores only the lower triangle** in `adjacency_matrix` when the graph is
undirected, which is the memory halving the exercise's header mentions and declines to
take. And `std::vector<bool>`'s much-criticised bit-packing specialization is, for once,
exactly what a matrix row wants: one bit per cell instead of one pointer, 64x smaller,
which is the difference between a matrix being usable at 10,000 vertices and not.

**What the libraries do that the exercise does not**, beyond weights: they hand back
*views* rather than copies. `networkx`'s `G[u]` is a live adjacency view, and Guava's
`adjacentNodes` is an unmodifiable view -- both avoid the copy that `neighbors` makes here,
and both then have to document what happens if you mutate the graph while iterating it
(networkx raises `RuntimeError`, the same way a dict does). The copy is the beginner-safe
choice and it is not free; when chapter 14's traversals start allocating a list per visited
vertex, that is the line to revisit. networkx also guarantees iteration in insertion order,
which it gets for free from Python's dicts and which the matrix version here gets for free
from the index -- the adjacency list is the one that has to sort.

**No standard library ships the algorithms either.** Not BFS, not Dijkstra, not topological
sort, in any of the six. Chapter 14 gets its own note on that; the short version is that
those algorithms need to be parameterized on the graph representation, and without a
standard graph type there is nothing to parameterize them on.

---

## 10-disjoint-set

| | Ships union-find? | What its users reach for instead |
|---|---|---|
| C# | no | QuikGraph's `ForestDisjointSet<T>` |
| C++ | no | Boost's `disjoint_sets` (`boost/pending/disjoint_sets.hpp`) |
| Java | no | JGraphT's `UnionFind<T>` |
| Python | no | `networkx.utils.UnionFind`; `scipy.cluster.hierarchy.DisjointSet` |
| JS | no | hand-rolled, every time |
| Go | no | hand-rolled, every time |

**Nobody ships it, and this time the reason is not the shape -- it is that nobody uses
it on its own.** Union-find is almost always a helper inside another algorithm: Kruskal's
MST, connected components, unification in a type checker. So it lives in the graph
libraries, next to the algorithm that needs it, and when there is no graph library it is
twenty lines nobody minds writing. Its interface is also unusually small and unusually
opinionated -- no delete, no split, no iteration over a group -- which is a hard thing to
put in a standard library that has to promise it will still make sense in fifteen years.

**The real split is what an element is, the same split as chapter 9.** This file takes
integers 0..n-1, so `_parent` is a list and every operation is an index. networkx's
`UnionFind` takes any hashable object, creates elements lazily the first time `find` sees
them, and keeps `parents` and `weights` in dicts -- convenient, and a hash per step of
every walk up the tree. Boost goes the other way and does not store anything at all: you
hand it rank and parent *property maps*, and it runs the algorithm over storage you own,
which is how it gets to be generic without paying for a hash table.

**Rank or size is a coin toss the libraries split on.** The exercise uses union by size
because the size is useful on its own (`size_of`) and is easy to test. Boost uses union by
*rank*, an upper bound on tree height that never needs to be more than a byte: log2 of
2^64 is 64. Both give the same O(alpha(n)) bound with path compression; rank wins when
memory is tight, size wins when someone wants to ask how big a group is.

**Path compression has cheaper cousins, and Boost lets you pick.** Full compression, the
two-pass loop in the exercise, rewrites every node on the path. *Path halving* -- point
every other node at its grandparent, in one pass -- and *path splitting* do less writing
per find and keep the same inverse-Ackermann bound (Tarjan and van Leeuwen, 1984). Boost
exposes this as a policy parameter, `find_with_full_path_compression` or
`find_with_path_halving`. One pass with no second walk is also what you want when the
structure is shared between threads: lock-free union-find implementations are built on
halving and a compare-and-swap, because a two-pass rewrite cannot be made atomic cheaply.

**What none of them do is undo.** Split a group and the whole structure is useless --
`find` has thrown away the history needed. Where undo is needed (offline dynamic
connectivity, backtracking search), the trick is union-find *without* path compression,
so every union changes exactly one pointer and can be rolled back from a stack. It costs
the alpha(n) bound -- union by size alone gives O(log n) -- and it is the reason
`test_find_compresses_the_path` is a test of a choice, not of a law.

---

## 11-sorting

| | Default sort | Algorithm | Stable? | Stable option |
|---|---|---|---|---|
| C# | `Array.Sort`, `List<T>.Sort` | introsort | no | LINQ `OrderBy` |
| C++ | `std::sort` | introsort | no | `std::stable_sort` (merge sort) |
| Java | `Arrays.sort(int[])` | dual-pivot quick sort | no | -- (primitives cannot tell) |
| Java | `Arrays.sort(Object[])`, `List.sort` | Timsort | yes | it is the default |
| Python | `list.sort`, `sorted` | Timsort (powersort merge policy) | yes | it is the default |
| JS | `Array.prototype.sort` | Timsort in V8 | yes | it is the default |
| Go | `slices.Sort`, `sort.Sort` | pdqsort | no | `slices.SortStableFunc`, `sort.Stable` |

**Every one of them is a hybrid; none is any single file in this chapter.** The
production sorts are assembled from the textbook ones, each covering for another's worst
case. Introsort (David Musser, 1997) is quick sort that counts its recursion depth and,
past about 2 log2(n), switches that partition to heap sort -- so the average case is
quick sort's and the worst case is heap sort's -- then finishes every small partition
with insertion sort (libstdc++'s cutoff is 16 elements). pdqsort, in Go and Rust, is
introsort that also notices *patterns*: it detects an already-sorted run in one pass and
stops, and when a partition comes out badly unbalanced it shuffles a few elements to break
whatever adversarial pattern caused it. (Python 3.11 kept Timsort's run detection and
galloping but replaced its rule for *which* runs to merge next with the one from
Munro and Wild's powersort, which is provably near-optimal.) Timsort is merge sort that finds the input's
existing sorted runs instead of splitting blindly, extends short ones with binary
insertion sort to a minimum length of 32-64, and merges with "galloping" -- when one run
keeps winning, it binary-searches ahead instead of comparing one element at a time.

**The big disagreement is the default: stable or not.** Python, JS and Java's object sort
are stable; C++, C# and Go's default are not. The unstable side's reasoning is speed:
introsort and pdqsort sort in place with O(log n) memory, and a stable sort needs an O(n)
buffer or is slower. The stable side's reasoning is that sorting records by one field and
then by another is the most common thing a programmer does with a sort, and that it
silently goes wrong with an unstable one. Java splits the difference along the type
system: `int[]` gets the fast unstable sort because two equal ints are indistinguishable,
and objects get Timsort because they are not. JS only *required* stability in ES2019,
after V8 had switched to Timsort (V8 7.0, 2018) -- before that, Chrome's sort was
unstable for arrays over ten elements and code that relied on stability broke on it.

**`key` versus comparator, and why Python removed `cmp`.** Every other language here
sorts with a comparator, a two-argument function called on every comparison --
O(n log n) calls. Python 3 accepts only `key=`, and CPython calls it **once per
element**, stores the keys alongside, and sorts on those: n calls, total. (The exercises
here call key per comparison, which is what `CountingKey` measures; the library does
better.) The comparator style still exists as `functools.cmp_to_key`, which wraps a
comparator into a key object -- an adapter that exists only because the language
deliberately dropped the other form.

**JS's default comparator is the trap of the chapter.** With no argument, `sort` converts
every element to a string and compares those: `[10, 9, 1].sort()` is `[1, 10, 9]`. Numbers
need `sort((a, b) => a - b)`. ES2023 added `toSorted()`, the non-mutating version, the
same split Python has between `sorted()` and `.sort()`.

**C++ was not always safe from quick sort's worst case.** The standard only began to
require O(n log n) comparisons for `std::sort` in C++11, and libc++'s implementation did
not guarantee it until LLVM 14 (2022), when it gained the introsort depth limit; before
that a crafted input could make it quadratic. Google's large-scale switch to the new
libc++ sort also found that a surprising amount of code depended on the *specific*
unstable order of equal elements -- which the libc++ team then randomized in debug builds
to stop people relying on it.

**No standard library ships counting sort or radix sort.** Both need the key to be a
bounded integer, and a generic `sort<T>` cannot promise that. They show up where the key
type is known: Boost.Sort's `spreadsort` (a hybrid radix sort for integers, floats and
strings), GPU libraries like CUB, and database engines. C++'s `std::sort` on `int` is
still comparison-based.

**What the libraries do that the exercises do not**: detect existing order (Timsort's runs,
pdqsort's sorted-check); cap the worst case (introsort's depth limit); use the CPU well
(branchless partitioning in the style of BlockQuicksort avoids a mispredicted branch per
element, and recent libc++ and pdqsort both use variants of it); go parallel (`std::sort(std::execution::par,
...)`, Java's `Arrays.parallelSort`); and defend against the comparator. CPython raises
`ValueError: list modified during sort` if the key or a comparison mutates the list, and
Java's Timsort throws "Comparison method violates its general contract!" when it catches a
comparator that is not transitive -- an error message that has surprised a great many
programmers whose comparator returned `a - b` and overflowed.

---

## 12-searching

| | Linear search | Binary search | Absent value comes back as |
|---|---|---|---|
| C# | `Array.IndexOf`, `List<T>.IndexOf` | `Array.BinarySearch`, `List<T>.BinarySearch` | `~insertionPoint` (a negative number) |
| C++ | `std::find`, `std::ranges::find` | `std::lower_bound`, `upper_bound`, `equal_range`, `binary_search` | an iterator to the boundary; `binary_search` returns only `bool` |
| Java | `List.indexOf` | `Arrays.binarySearch`, `Collections.binarySearch` | `-(insertionPoint) - 1` |
| Python | `in`, `list.index` | `bisect.bisect_left`, `bisect_right` | the boundary index; `list.index` raises `ValueError` |
| JS | `indexOf`, `includes`, `findIndex` | **none** | -- |
| Go | `slices.Index` | `slices.BinarySearch`, `sort.Search` | `(insertionPoint, false)` |

**The disagreement is entirely about what to say when the value is not there**, and every
answer is a different trade between convenience and information. The exercise's -1 is the
C convention: easy to test, and it throws away the one thing binary search learned --
where the value would go. Java and C# keep it by encoding it in the negative numbers:
Java returns `-(insertionPoint) - 1` (the `- 1` because -0 would be ambiguous), C# returns
its bitwise complement, `~insertionPoint`, which is the same number by a different route.
Both make the common case readable (`>= 0` means found) and the useful case obscure. Go
returns two values, `(index, found)`, which is the honest version. And C++ and Python
refuse the question: they only return boundaries, and "found" is something you check
yourself. That is the design binary_search_bounds.py argues for.

**With duplicates, only the boundary-style APIs promise anything.** Java's and C#'s
`binarySearch` documentation both say outright that if the value occurs more than once,
there is no guarantee which index you get -- they are binary_search.py, early exit and
all. `std::lower_bound`, `bisect_left` and Go's `slices.BinarySearch` all return the
*first* position, because they never exit early.

**Go and Rust took the boundary idea one step further and made it a predicate.**
`sort.Search(n, f)` returns the smallest i in [0, n) for which `f(i)` is true, assuming
`f` is false-then-true -- which is exactly the observation in binary_search_bounds.py's
header, offered directly. It needs no slice and no element type at all, so it searches an
answer space as easily as an array: "the smallest buffer size for which this test
passes". Rust's `partition_point` is the same function. Python's `bisect` got halfway
there in 3.10 with a `key=` argument.

**JS ships no binary search at all**, one of the more surprising absences in a major
standard library. It has `indexOf`, `includes`, `find`, `findIndex`, `findLast` and
`findLastIndex`, every one of them linear. And two of them disagree about equality:
`[NaN].indexOf(NaN)` is -1, because `indexOf` uses `===`, while `[NaN].includes(NaN)` is
`true`, because `includes` uses SameValueZero. Python's `in` has its own version of this:
it checks identity *before* equality, so `x in [x]` is True even when `x` is a NaN that
is not equal to itself.

**The overflow bug was fixed differently in each library.** Java fixed `(low + high) / 2`
after Bloch's 2006 report by using `(low + high) >>> 1` -- an unsigned shift, which reads
the overflowed sum's sign bit as the 32nd bit of a correct positive answer. libstdc++'s
`lower_bound` never had the bug, because it never adds two indexes: it tracks a `first`
iterator and a remaining `len`, and halves `len`. Python has no fixed-width ints and so no
bug to fix.

**C++ will binary-search things you cannot index.** `std::lower_bound` only requires
forward iterators, so it runs on a `std::forward_list`: O(log n) comparisons, but O(n)
iterator steps to reach each midpoint. Java's `Collections.binarySearch` makes the same
choice explicit -- on a `LinkedList` of 5000 elements or more it switches to an
iterator-walking version rather than calling `get(i)`, which would be O(n) per probe and
make the whole search O(n log n), worse than a linear scan. Both are admissions of the
point in binary_search.py's header: random access is half of what makes binary search
work.

---

*Not written yet: 13-recursion, 14-graph-algorithms, 15-dynamic-programming, 16-greedy,
17-string-algorithms, 18-bit-manipulation, 19-math-number-theory. Each gets its section
when its chapter starts.*
