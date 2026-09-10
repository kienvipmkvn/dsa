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

*Not written yet: 08-tries, 09-graphs, 10-disjoint-set, 11-sorting, 12-searching,
13-two-pointers, 14-sliding-window, 15-recursion, 16-backtracking, 17-greedy,
18-dynamic-programming, 19-strings. Each gets its section when its chapter starts.*
