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

## Skills

- `/new-chapter` -- scaffold a new topic in C# and C++ (conventions, house style, the
  shared-contract test pattern). Self-contained; no need to read existing chapters.
- `/hint` -- graded help on a failing implementation without giving the answer away.

## Commits

Never mention Claude, AI assistance, or add a co-author trailer. Commit only when asked.
