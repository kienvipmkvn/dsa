---
name: new-chapter
description: Scaffold a new DSA topic chapter (stacks, queues, hash tables, trees, ...) in this repo -- the implementation files with guidance comments and TODO stubs, plus the full test suites that will fail until they are written. Use when asked to "move to the next chapter", "start the queues chapter", "scaffold <topic>", or to add an existing chapter in another language. Contains every convention needed, so there is no need to read the existing chapters first.
---

# Scaffolding a chapter

This repo is a study repo. **Claude writes scaffolds and tests; the user writes the
implementations.** A chapter is done when it has prose that teaches the structure,
method bodies that are described precisely but not typed, and a test suite thorough
enough that finishing the bodies is the only way to make it pass.

Read `references/templates.md` next -- it has the literal file skeletons. This file is
the procedure and the rules.

## 0. The one rule that matters

**Never implement the exercise.** Every method that is the point of the chapter gets a
guidance comment and a throwing stub. The comment describes the algorithm well enough
to type from; it does not contain the code.

Write out only what is genuinely not an exercise:

- one-line delegations (`public void PushFront(int v) => InsertAt(0, v);`)
- guards that are a precondition for a stub below (`if (IsEmpty) throw ...; return RemoveAt(0);`)
- accessors over a field (`public int Count => _size;`)
- composition pass-throughs (`public int[] ToArray() => _values.ToArray();`)

Everything else -- pointer surgery, buffer arithmetic, index math, the actual
algorithm -- stays a stub.

Every stub body carries the literal string `TODO: implement`. This is not decorative:
`tools/sync-progress.ps1` greps for exactly that string to mark an item `~` (scaffolded)
rather than `x` (done). Guidance phrased any other way does not count, which is
deliberate -- it lets the user leave notes to themselves while working.

## 1. Pick the chapter

`tools/catalog.txt` is `slug|title|topic|kind`, in study order. A chapter is every row
sharing a topic. Read it to get the exact slugs and titles -- do not invent them.

```
array-stack|Stack (array-backed)|03-stacks|structure
linked-stack|Stack (linked-node-backed)|03-stacks|structure
min-stack|Min Stack (O(1) minimum)|03-stacks|structure
```

`PROGRESS.md` shows which chapters are already done. "The next chapter" means the first
topic in catalog order with no marks.

**Languages: C# and C++ first, together, unless told otherwise.** They are the primary
pair -- the C# file teaches the structure and the C++ file teaches what changes when
nobody collects your garbage. The other four languages come later, one at a time.

## 2. Design the chapter before writing any file

Answer these four questions first. They determine the whole shape:

**What breaks without this chapter?** Find the workload that the previous chapters
handle badly, and the complexity that makes it bad. Every header in the chapter opens
with it (section 5, "The problem section"), so work it out once here rather than
improvising it per file. If the honest answer is "nothing, this is just faster", say
that instead -- it is a real answer and the user would rather hear it than a story.

**What do the items share?** Two possibilities, and picking wrong produces a bad chapter:

- *A shared algorithm* -- the items differ only in a few steps. Write a base class that
  owns the algorithm and abstract hooks the subclasses fill in (the template method
  pattern). This is what `02-linked-lists` did: singly and doubly lists run the same
  insert-at-index sequence and differ only in the pointer surgery.
- *Only a shared contract* -- the items have no lines in common. Write an interface (C#)
  and nothing at all (C++, where the test template needs no declared relationship).
  This is what `03-stacks` did. Do not invent a base class whose every method is
  abstract; that is an interface with extra steps.

Say which one it is, out loud, in the chapter's header comment. The comparison with the
previous chapter is itself a lesson.

**What is the shared test contract, and what strengthens it?** See section 4. Every item
in the chapter should satisfy one contract if it plausibly can -- a variant with an extra
operation (min-stack's `Min`) still satisfies the plain contract and *adds* to it.

**Which item is the natural "built out of the others" one?** Chapters often have a third
item that should be composed rather than inherited (min-stack holds two array stacks).
Use it to make the composition-over-inheritance point concretely, and in C++ note that a
class made of members that manage themselves needs no destructor and no deleted copy
constructor.

## 3. Where the files go

`NN-topic` is the catalog topic verbatim (`03-stacks`). `Pascal` is the slug in Pascal
case (`array-stack` -> `ArrayStack`). `TopicPascal` drops the number (`Stacks`,
`LinkedLists`, `HashTables`).

| | Path | Namespace |
|---|---|---|
| C# impl | `csharp/Dsa/NN-topic/Pascal.cs` | `Dsa.TopicPascal` |
| C# test | `csharp/Dsa.Tests/NN-topic/PascalTests.cs` | `Dsa.Tests.TopicPascal` |
| C# shared | `csharp/Dsa/NN-topic/IThing.cs` or `ThingBase.cs`, `csharp/Dsa.Tests/NN-topic/ThingContractTests.cs` | same |
| C++ impl | `cpp/NN-topic/slug.hpp` | `dsa` |
| C++ test | `cpp/NN-topic/slug.test.cpp` | -- |
| C++ shared | `cpp/NN-topic/thing-contract.hpp`, `cpp/NN-topic/thing-base.hpp` | `contract`, `dsa` |

For the other four languages, when their turn comes:

| | Impl | Test |
|---|---|---|
| Python | `python/dsa/tNN_topic/snake.py` | `python/dsa/tNN_topic/test_snake.py` |
| JS | `javascript/NN-topic/slug.js` | `javascript/NN-topic/slug.test.js` |
| Java | `java/src/dsa/tNN_topic/Pascal.java` | `java/src/dsa/tNN_topic/PascalTest.java` |
| Go | `go/NN-topic/snake.go` | `go/NN-topic/snake_test.go` |

Java and Python use `t03_stacks` because package names must be valid identifiers.
Only C# separates tests into their own project; everywhere else the test sits beside the
implementation. Create directories as needed -- nothing else needs registering, the C#
project globs and the C++ files are compiled directly.

## 4. The test architecture

This is the repo's signature and it is not optional. Both chapters so far use it and the
next one should too.

**One shared suite, closed over per implementation.**

C#: an abstract `ThingContractTests<T> where T : IThing, new()` holding every `[Fact]`.
Each implementation gets a `class ArrayStackTests : StackContractTests<ArrayStack>`,
which xunit discovers the inherited facts through separately. One edit retests all of
them.

C++: a `contract::run<ThingT>(prefix, match)` function template in
`thing-contract.hpp`, called from each `.test.cpp`. A template needs no interface, which
is worth pointing out in the header comment -- it is the clearest generics-vs-templates
example in the repo.

**A strengthening hook.** The shared suite checks contents through a single overridable
assertion (`protected virtual void AssertMatches(T, params int[])` in C#; a `match`
lambda parameter in C++). One implementation overrides it to assert its extra invariant,
and every inherited case silently starts checking that too:

- `DoublyLinkedListTests` overrides it to walk the chain backwards -- so every insert,
  remove and reverse case also proves the `Prev` pointers were maintained.
- `MinStackTests` overrides it to check `Min()` -- so the 2000-step random run also
  verifies the minimum tracking.

Find this chapter's equivalent. It is the single highest-value thing in the suite.

**Required content of the shared suite**, in this order:

1. Empty state -- fresh object, every read path, every operation that must throw.
2. Adding -- one at a time, asserting the whole contents after each.
3. Reading -- every accessor, and the indexes/keys that must be rejected.
4. Removing -- head, middle, tail; and *drain then refill*, which catches the stale
   head/tail/size pointer that a plain drain does not.
5. Searching, clearing, and "cleared object is reusable".
6. The structure's own operations (reverse, min, resize, rehash...).
7. Volume -- 1000 to 100_000 elements, to prove nothing is accidentally quadratic and
   nothing recursive blows the stack.
8. **Mixed traffic** -- 2000+ pseudo-random operations against a standard-library model
   (`List<int>`/`Stack<int>`, `std::vector`) in lockstep, with a hard-coded seed so a
   failure reproduces. This finds more bugs than the rest of the file combined. Narrow
   the value range (0..19) so duplicates and repeated extremes come up constantly.

Per-implementation test files then add only what is specific to that implementation:
capacity growth sequence for array-backed, "no capacity to run out" for node-backed,
"walks in from the nearer end" for doubly linked, and so on.

Write comments on the tests that say *what bug the case catches*, not what the case does.

## 5. House style

**Prose.** ASCII only -- `--` for an em dash, never a real one. Wrap comments at about 88
columns. Write in plain declarative sentences; the tone is a colleague explaining, not a
textbook. Do not hedge and do not pad.

**Every implementation file opens with a header comment** containing, in order:

1. `// Title From The Catalog  [structure|algorithm]` -- the kind comes from catalog.txt.
2. **`The problem` -- why this exists at all.** See below; this comes before any
   description of the structure, and it is the first thing the user reads.
3. What the structure is, framed as what it *restricts or costs* relative to the previous
   chapter. ("A stack is not a new way of storing things. It is a restriction on ways you
   already have.")
4. An ASCII diagram of the actual memory layout, with the pointers or indices named the
   way the fields are named.
5. What the design buys and what it costs, concretely, in the terms the tests measure.
6. The classic bug this structure is prone to, and which test catches it.
7. A `Time:` / `Space:` block, per operation, using the real method names.
8. **`Where this shows up`** -- one short block, near the end. See below.
9. For the C# file: a short "what changes when you port this to C++" list, when the
   chapter has porting hazards worth naming. For the C++ file: a "new C++ syntax in this
   file" list, when the chapter introduces any.

### The problem section

The user's standing complaint is that a structure arrives already invented: the file says
what it *is* before saying what it is *for*, so it reads as arbitrary. Fix that in every
implementation file. Open with the need, not the answer, and walk to the answer in four
beats, in this order, in about 15 to 30 lines:

**1. The task, as a workload.** State the thing someone actually needed to do, in the
concrete, before any structure existed to do it. "Keep answering the sum of elements 3
through 900 while individual elements keep changing" -- not "supports range queries".
A workload has two halves that fight each other; a definition does not, which is exactly
why the definition explains nothing.

**2. What you would try first, and where it breaks.** Name the one or two obvious
approaches -- almost always a plain array, or a structure from an earlier chapter -- and
give the complexity that kills each on that workload. This is the load-bearing beat. A
structure looks arbitrary precisely as long as the reader has not felt the cheap answer
fail, and this is also where the chapter earns its place in the study order: the thing
that breaks is usually the thing the user implemented two chapters ago.

**3. The observation that cracks it.** One or two sentences, stated so the user could
plausibly have arrived at it themselves. It is the *reason the mechanism is possible*,
not the mechanism. "Any range is a handful of ranges you have already added up" is the
observation; "node i's children are 2i and 2i+1" is the mechanism and belongs further
down. Where the leap is genuinely large, show the intermediate idea that fails --
"halve the array, cache each half's sum, now a query is at worst n/2 additions" -- and
then the step that finishes it. Recursing on a half-good idea is how most of these were
actually invented, and it is much more useful than a finished structure handed over.

**4. What it costs.** Nothing is free. Memory (4n longs to answer questions about n
ints), a build step, a lost operation (a heap cannot search), a restriction (only
associative operations, only invertible ones), an invariant that must now be maintained
on every write. Name it, and say when the trade is not worth taking -- "if the array
never changes, stop at the prefix-sum array from chapter 1; this whole file is for the
case where it does."

Then the structure follows and the reader has somewhere to put it.

### Where this shows up

One short block, three to six lines, near the end of the header, before the porting
notes. Two things go in it:

- **Real uses, named concretely.** "Undo stacks, the call stack, and every recursive
  algorithm's implicit state" -- not "widely used in computer science". If the user has
  already met it in a language's standard library, say which type, and cross-reference
  `STDLIB.md` rather than repeating that file here.
- **Where it came from**, one line, *only when you actually know*: who described it,
  roughly when, and what they needed it for (Fenwick's 1994 paper was about cumulative
  frequency tables for arithmetic coding). Provenance makes a structure feel like
  something a person invented for a reason. **Never invent a name, a year, or a paper.**
  Omit the line, or write "the usual attribution is X, though the idea predates it", if
  you are unsure. A confident wrong citation is worse than nothing here, and the user
  cannot easily tell it is wrong.

Both of these sections are motivation and history, so the rule from
`CLAUDE.md`'s standard-library section applies unchanged: they explain why the code
exists, and they never contain the code. If a sentence about the origin would hand over
a `TODO: implement` body, cut it back to the decision and its trade-off.

**Naming.** C#: `PascalCase` members, `_camelCase` private fields, `sealed` on concrete
classes, `///` XML docs on public members. C++: `snake_case` members, `trailing_`
member fields, `#pragma once`, `///` on public members.

**Errors.** C# splits them: `InvalidOperationException` for a bad *state* ("pop from
empty"), `ArgumentOutOfRangeException` for a bad *argument* ("index 7 of 3"). C++ uses
`std::out_of_range` for both, because `std::size_t` is unsigned and one comparison
catches a negative index as a colossal positive one -- which is worth a comment where it
first appears.

**C++ specifics.** Header-only, `namespace dsa`. `std::size_t` for sizes and indices.
`static constexpr std::size_t npos = static_cast<std::size_t>(-1)` where C# would return
-1. Delete the copy constructor and assignment on anything owning a raw pointer, with a
comment saying the default copy would double-free. Give any class meant to be inherited
from a `virtual` destructor. Return by value rather than by reference from an accessor
whose result the structure caches something about.

**Formatting.** 4-space indent, LF line endings. C# puts `{` on its own line; C++ keeps
it on the same line.

## 6. Verify before reporting

Run all of it. Do not report a scaffold you have not built.

```powershell
dotnet build csharp\Dsa.sln                                      # must succeed
dotnet test csharp\Dsa.sln --filter "FullyQualifiedName!~<TopicPascal>"   # must still pass
dotnet test csharp\Dsa.sln --filter "FullyQualifiedName~<TopicPascal>"    # must fail, at the stubs
```

C++ needs its toolchain on `PATH` -- `clang++` is llvm-mingw and is not resolvable from a
non-interactive shell, and the compiled exe also needs that directory for its libc++
DLLs. Re-derive the path with a glob; the version number changes on upgrade:

```powershell
$bin = (Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\MartinStorsjo.LLVM-MinGW.UCRT*\*\bin")[0].FullName
$env:PATH = "$bin;$env:PATH"
cd cpp
clang++ -std=c++20 -Wall -Wextra 03-stacks\array-stack.test.cpp -o t.exe; .\t.exe
```

Each C++ test must compile clean under `-Wall -Wextra` and exit 1 with
`FAIL every method written (stopped at Class::method)`.

Expect, and mention, these warnings -- they clear as the user implements:
C# `CS0649`/`CS0169` on fields nothing assigns yet, clang `-Wunused-private-field`.

Then regenerate the checklist and confirm the new rows show `~`:

```powershell
.\tools\sync-progress.ps1
```

## 7. Write the standard-library section

Add this chapter's section to `STDLIB.md`, in catalog order: what each of the six languages
ships for this structure, how it differs from the version being scaffolded, and why the
libraries disagree with each other. The house rules for that file are in `CLAUDE.md` under
"Always compare against the real standard libraries" -- concrete types and internals, the
disagreements first, and no code that would hand over a `TODO: implement` body.

## 8. Report

State what was created, the design decisions taken and why (especially base class vs
interface, and what the strengthening hook checks), what was verified, which warnings are
expected, and the suggested implementation order -- dependencies first, so the item other
items are composed of comes first.

Do not commit unless asked. When asked: never mention Claude, AI, or add a co-author
trailer.
