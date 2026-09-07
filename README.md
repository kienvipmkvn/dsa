# Data Structures & Algorithms

Implementations written from scratch and **tested locally** — unlike the
[leetcode](../leetcode) repo, nothing here gets pasted into a website. Every item ships
with a test file next to it, and every language uses its built-in test runner so there
is nothing to install beyond the toolchain itself.

Primary language: **C#**, migrating to **C++**. Also: JS, Java, Python, Go.

See [PROGRESS.md](PROGRESS.md) for the checklist (regenerate with `.\tools\sync-progress.ps1`).

See [STDLIB.md](STDLIB.md) for the other half of each chapter: what the six languages
actually ship for the structure you just implemented, and why they disagree about it.

## Layout

Same language-first shape as the leetcode repo: each language owns its build system,
and the 19 topics are mirrored inside with identical names.

```
dsa/
├─ csharp/
│  ├─ Dsa.sln
│  ├─ Dsa/                        # the implementations (class library)
│  │  └─ 11-sorting/MergeSort.cs          -> namespace Dsa.Sorting
│  └─ Dsa.Tests/                  # xunit, mirrors the same folders
│     └─ 11-sorting/MergeSortTests.cs
├─ cpp/
│  ├─ check.hpp                   # tiny assert helper, no framework needed
│  └─ 11-sorting/merge-sort.hpp + merge-sort.test.cpp
├─ python/
│  └─ dsa/t11_sorting/merge_sort.py + test_merge_sort.py
├─ javascript/
│  ├─ package.json                # `npm test` -> node --test
│  └─ 11-sorting/merge-sort.js + merge-sort.test.js
├─ java/
│  └─ src/dsa/Check.java          # tiny assert helper, no JUnit jar needed
│     src/dsa/t11_sorting/MergeSort.java + MergeSortTest.java
├─ go/
│  └─ 11-sorting/merge_sort.go + merge_sort_test.go
└─ tools/
   ├─ catalog.txt                 # 73 items: slug, title, topic, kind
   ├─ new.ps1                     # scaffold implementation + test
   └─ sync-progress.ps1           # regenerate PROGRESS.md
```

Tests sit beside the implementation everywhere **except C#**, where xunit needs its own
project. Java and Python use `t01_arrays`-style folder names because their package names
have to be valid identifiers — `01-arrays` is not.

## Workflow

```powershell
.\tools\new.ps1 -List sort        # find the slug you want
.\tools\new.ps1 merge-sort        # C# implementation + test stub
.\tools\new.ps1 merge-sort cs,py  # several languages at once
.\tools\new.ps1 trie go -Open     # and open in VS Code
```

Stubs come with a skipped placeholder test, so a fresh scaffold never reports a false
pass and never breaks the suite. Replace it with real cases as you implement.

## Where to test them

### 1. Locally — this is the main loop

| Language | Command | Runner |
|---|---|---|
| C# | `dotnet test csharp\Dsa.sln` | xunit |
| Python | `python -m unittest discover -s . -t . -p "test_*.py"` from `python\` | stdlib `unittest` |
| JS | `npm test` (or `node --test`) from `javascript\` | built-in `node:test` |
| Java | `javac -d bin -sourcepath src src\dsa\t11_sorting\MergeSortTest.java` then `java -cp bin dsa.t11_sorting.MergeSortTest` from `java\` | `dsa.Check` |
| Go | `go test ./...` from `go\` | built-in `go test` |
| C++ | `clang++ -std=c++20 11-sorting\merge-sort.test.cpp -o t.exe; .\t.exe` from `cpp\` | `check.hpp` |

VS Code also runs C# and Python tests from the Testing sidebar — `.vscode/settings.json`
is already configured for both.

### 2. Online, if you want to try something without a local toolchain

- **[Compiler Explorer](https://godbolt.org)** — C++ especially: shows the generated assembly
  next to your code, which is genuinely useful as you move from C# to C++.
- **[Go Playground](https://go.dev/play)** — runs `go test` too, not just `main`.
- **[.NET Fiddle](https://dotnetfiddle.net)** — quick C# scratch runs.
- **[OneCompiler](https://onecompiler.com)** / **[Programiz](https://www.programiz.com/online-compiler/)** — all six languages in one place.
- **[Python Tutor](https://pythontutor.com)** — steps through execution and draws the pointers
  and stack frames. The best tool on this list for *understanding* a linked list or a
  recursion tree, as opposed to just checking output.

### 3. Where to prove the implementations actually work on real problems

Unit tests confirm your code is correct; these confirm you can *apply* it under constraints:

- **[CSES Problem Set](https://cses.fi/problemset/)** — ~300 problems grouped by exactly these
  topics (Sorting and Searching, Dynamic Programming, Graph Algorithms, Range Queries,
  String Algorithms, Mathematics). The closest match to this repo's structure, and the
  judge is strict about complexity, so an O(n²) solution genuinely fails.
- **[HackerRank](https://www.hackerrank.com/domains/data-structures)** — Data Structures and
  Algorithms tracks, ordered easiest-first per structure. Gentler ramp than CSES.
- **[Codeforces EDU](https://codeforces.com/edu/courses)** — the ITMO course has full lesson
  + test suites for binary search, segment trees, and suffix structures.
- **[VisuAlgo](https://visualgo.net)** — animates every structure here. Use it to check your
  mental model when a test fails and you can't see why.
- **[LeetCode](https://leetcode.com)** — your [neetcode repo](../leetcode) is where these get
  applied to interview problems.

Suggested order: implement here with tests → apply on CSES or HackerRank for that topic →
then the matching NeetCode section.

## Toolchain status on this machine

| | Status |
|---|---|
| .NET | 9.0.301 ✅ (xunit restores fine) |
| Node | 22.17.1 ✅ (`node:test` is built in) |
| Python | 3.13 ✅ (stdlib `unittest`; pytest not installed and not needed) |
| Java | Corretto 17 ✅ |
| C++ | clang 22.1.8 ✅ (`winget install MartinStorsjo.LLVM-MinGW.UCRT`) |
| Go | 1.26.7 ✅ (`winget install GoLang.Go`) |

The C++ toolchain is llvm-mingw, not the plain `LLVM.LLVM` package: bare clang on
Windows targets the MSVC ABI and needs Visual Studio's C++ workload for its standard
library headers, which is a multi-GB install this repo has no other use for. llvm-mingw
ships its own libc++ and linker, so `clang++ -std=c++20` works standalone.
