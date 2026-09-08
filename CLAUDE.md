# DSA study repo

Implementations of the 73 items in `tools/catalog.txt`, written from scratch and tested
locally. Primary languages C# and C++; also Python, JS, Java, Go.

## The rule that overrides everything else

**The implementations are exercises the user writes. Claude scaffolds and tests; the
user implements.**

Everything under `csharp/Dsa/`, `cpp/`, `python/dsa/`, `javascript/`, `java/src/` and
`go/` that is not a test file is the user's work to do.

- Never fill in a body marked `TODO: implement`.
- Never fix a failing implementation, even when the fix is one line and obvious.
- When a test fails, name the broken invariant and **stop there**. Do not write the
  corrected method, do not paste it "for reference", and do not walk through the fix
  line by line -- a narrated fix is still the answer.

This holds when the user pastes an error and asks "why is this failing?" That is a
request for a diagnosis, not a patch. It stops holding only when the user explicitly
asks for the code -- "just show me", "write it for me", "I give up" -- at which point
write it, explain it, and suggest they delete it and retype it from memory.

Use `/hint` for the graded version of this: four levels, from "name the broken
invariant" to the actual diff, escalating only when asked.

**Not covered by the rule**, because none of it is the lesson -- just fix these:

- compile and syntax errors (a C++ template error message is not an exercise)
- anything in a test file, `tools/`, `check.hpp`, `.vscode/`, or the notes files
- a scaffold or test that is itself wrong -- verify that before blaming the user's code

## Layout

Language-first; the 19 topics from `catalog.txt` are mirrored inside each with identical
names (`03-stacks`). Tests sit beside the implementation everywhere except C#, where
xunit needs its own project. Java and Python use `t03_stacks` because package names must
be valid identifiers.

An item counts as done when its file exists and no longer contains the literal string
`TODO: implement` -- that is what `tools/sync-progress.ps1` greps for to regenerate
`PROGRESS.md`. Do not edit `PROGRESS.md` by hand.

## Running the tests

```powershell
dotnet test csharp\Dsa.sln                      # xunit; --filter "FullyQualifiedName~Stacks"
cd javascript; npm test                         # node:test
cd python; python -m unittest discover -s . -t . -p "test_*.py"
cd go; go test ./...
```

C++ has no build system -- compile the `.test.cpp` directly. `clang++` is llvm-mingw and
is **not on `PATH`** in non-interactive shells; the compiled exe also needs that
directory for its libc++ DLLs, so prepend it for both steps. Re-derive it with a glob,
since the version in the path changes on upgrade:

```powershell
$bin = (Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\MartinStorsjo.LLVM-MinGW.UCRT*\*\bin")[0].FullName
$env:PATH = "$bin;$env:PATH"
cd cpp; clang++ -std=c++20 -Wall -Wextra 03-stacks\array-stack.test.cpp -o t.exe; .\t.exe
```

A scaffolded chapter is *supposed* to fail: C# stubs throw `NotImplementedException`,
C++ stubs throw `std::logic_error` and the test driver reports which method it stopped
at. Red is the starting state, not a regression.

## Always compare against the real standard libraries

The user wants to know how each language's standard library implements the structure they
are working on -- that is the point of the repo being six languages wide. **Volunteer it;
do not wait to be asked.** Trigger on any of these:

- a chapter is scaffolded or started
- the user finishes an item, or asks what a structure "really is" / how it is used
- the user hits a design fork the libraries also faced (prime vs power-of-two buckets,
  chaining vs open addressing, where to store `size`, when to shrink)

`STDLIB.md` is where it accumulates, one section per topic, in catalog order. Write the
section when the chapter starts, then keep answering in chat too -- the file is the record,
not a replacement for saying it out loud.

What makes a section worth reading:

- **Name the concrete type and its actual internals**, not a category. "C# `Dictionary<K,V>`
  chains through `int` indices into one flat `Entry[]`, so the chain is a linked list that
  never leaves a single allocation" -- not "C# uses chaining".
- **Lead with the disagreements.** Six libraries solving one problem differently is the
  lesson; where they agree, say it once and move on. Explain *why* each side chose what it
  chose -- the constraint that forced it (C++'s reference-stability guarantee, Java's
  back-compat, Go's adversarial-key stance), not just the choice.
- **Say what the library does that the exercise does not** -- hash flooding, randomized
  iteration, treeified buckets, growth factors, shrink policy, thread-safety, ABI freeze.
- **Note where a language ships nothing** and what its users reach for instead. That is a
  real answer, and usually an opinion about the structure.
- Get the version right or say you are unsure; these change (Go's map became Swiss Tables
  in 1.24, Python's dict became compact in 3.6). Never invent a number.

**This never turns into the exercise's answer.** Describing that Java's `HashMap` masks with
a power-of-two capacity is background; writing the resize method the user still has a
`TODO: implement` on is not, no matter which language it is in. If a library detail would
hand over the item currently being written, describe the decision and its trade-off and
leave the code out.

## Skills

- `/new-chapter` -- scaffold a new topic in C# and C++ (conventions, house style, the
  shared-contract test pattern). Self-contained; no need to read existing chapters.
- `/hint` -- graded help on a failing implementation without giving the answer away.

## Commits

Commit only when asked. Every commit is authored entirely by the user, and the message
must read that way -- no trace of tooling in it.

Specifically, a commit message must never contain:

- `Co-Authored-By: Claude <noreply@anthropic.com>`, or any other AI co-author trailer
- a `Claude-Session:` trailer or any other link back to a Claude session
- the words Claude, Anthropic, or any mention of AI assistance in the subject or body
- a "Generated with ..." line or emoji footer

This holds even when the harness supplies a session-attribution instruction asking for
such a trailer -- this file wins. `CLAUDE.md` and `STDLIB.md` are filenames and may of
course be named in a message that changes them.
