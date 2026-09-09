# File skeletons

Literal shapes to copy. Placeholders: `Thing` / `thing` (the item), `TopicPascal` /
`NN-topic` (the chapter), `Contract` / `contract-file` (the shared suite's name --
`Stack`/`stack-contract`, `LinkedList`/`linked-list-contract`).

---

## C# implementation -- `csharp/Dsa/NN-topic/Thing.cs`

```csharp
// Title From The Catalog  [structure]
//
// The problem
// -----------
// <the workload, stated concretely: the two things someone needs to do at once>
//
// <what you would reach for first, and the complexity that kills it on that workload.
// Name the earlier chapter it comes from.>
//
// <the observation that cracks it -- the reason a better answer is possible, not the
// mechanism. Show the half-good intermediate idea when the leap is a large one.>
//
// <what it costs: memory, a build step, a lost operation, a restriction. And when the
// trade is not worth taking.>
//
// <what it is, framed against the previous chapter's structure>
//
//     <ASCII diagram of the layout, fields named as they are named below>
//
// <what the design buys, what it costs, the classic bug and which test catches it>
//
// Time:  Push / Pop / Peek   O(1)
//        ToArray / Contains  O(n)
// Space: O(n), <what per element>
//
// Where this shows up
// -------------------
// <two or three named real uses -- systems, problem families, the standard-library type
// the user has already used. Cross-reference STDLIB.md rather than repeating it.>
// <one line of provenance -- who described it, roughly when, and what for -- ONLY if
// actually known. Omit it rather than guessing a name or a year.>

namespace Dsa.TopicPascal;

public sealed class Thing : IThing
{
    private int[] _data = [];
    private int _size;

    /// <summary>How many elements are live.</summary>
    public int Count => _size;

    public bool IsEmpty => _size == 0;

    /// <summary>Does the thing. Amortised O(1).</summary>
    public void Push(int value)
    {
        // TODO: implement. <the algorithm in prose, precise enough to type from:
        // which fields to touch, in what order, and what breaks if the order is
        // wrong. Name the neighbouring method that does the mirror-image work.>
        throw new NotImplementedException();
    }

    /// <summary>Removes and returns the top. O(1).</summary>
    public int Pop()
    {
        // TODO: implement. Throw InvalidOperationException when empty -- popping
        // nothing is a state problem, not a bad argument.
        throw new NotImplementedException();
    }

    // Written out, not stubbed: pure delegation is not an exercise.
    public int[] ToArray() => _values.ToArray();
}
```

Shared-contract file, when the chapter's items share only a contract:

```csharp
// Chapter intro goes here: what the structure is, why this chapter has an interface
// rather than a base class (or the reverse), and what the items are.

namespace Dsa.TopicPascal;

/// <summary>
/// Everything a thing must do. Deliberately small -- note what is missing, and why
/// leaving it out is what makes this the structure it is.
/// </summary>
public interface IThing
{
    int Count { get; }
    bool IsEmpty { get; }
    void Push(int value);
    int Pop();
    void Clear();
    int[] ToArray();
    bool Contains(int value);
}
```

Shared-base file, when they share an algorithm: put the interface at the top of the same
file, then the node type, then `public abstract class ThingBase<TNode> : IThing`. Public
operations are concrete and written out; the four-or-so genuinely differing steps are
`protected abstract` hooks, documented with what they must leave correct and what they
must not touch (usually: must fix head/tail, must not touch Size, so the two can never
disagree). Mark as `protected virtual` anything a subclass can do faster.

---

## C# shared test suite -- `csharp/Dsa.Tests/NN-topic/ContractTests.cs`

```csharp
using Dsa.TopicPascal;

namespace Dsa.Tests.TopicPascal;

/// <summary>
/// Every behaviour all N implementations must share, written once. Each closes the
/// type parameter and xunit discovers the inherited [Fact]s separately -- so one edit
/// here retests all of them.
///
/// <para>
/// The hook that makes this pull its weight is AssertMatches: XTests overrides it to
/// also check &lt;the extra invariant&gt;, which means every case below silently
/// verifies that too, without a single duplicated test.
/// </para>
/// </summary>
public abstract class ContractTests<TThing> where TThing : IThing, new()
{
    protected static TThing ThingOf(params int[] values)
    {
        var thing = new TThing();
        foreach (int value in values)
        {
            thing.Push(value);
        }

        return thing;
    }

    /// <summary>
    /// Asserts the contents through every read path there is. Overridden to check
    /// more.
    /// </summary>
    protected virtual void AssertMatches(TThing thing, params int[] expected)
    {
        Assert.Equal(expected.Length, thing.Count);
        Assert.Equal(expected.Length == 0, thing.IsEmpty);
        Assert.Equal(expected, thing.ToArray());

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => thing.Peek());
        }
        else
        {
            Assert.Equal(expected[^1], thing.Peek());
        }
    }

    // ------------------------------------------------------------------
    // Section heading -- Empty / Adding / Removing / Searching / Volume
    // ------------------------------------------------------------------

    [Fact]
    public void FreshThingIsEmpty()
    {
        var thing = new TThing();
        AssertMatches(thing);
    }

    [Fact]
    public void MixedTrafficMatchesAReferenceThing()
    {
        // The most useful test in the file: 2000 pseudo-random operations against
        // <the BCL type> in lockstep. The seed is fixed, so a failure is reproducible.
        // The value range is narrow so duplicates come up constantly.
        var random = new Random(20260826);
        var thing = new TThing();
        var model = new Stack<int>();

        for (int step = 0; step < 2000; step++)
        {
            switch (random.Next(6))
            {
                case 0:
                case 1:
                case 2:
                    int value = random.Next(20);
                    thing.Push(value);
                    model.Push(value);
                    break;

                case 3 when model.Count > 0:
                    Assert.Equal(model.Pop(), thing.Pop());
                    break;

                case 4 when model.Count > 40:
                    thing.Clear();
                    model.Clear();
                    break;
            }

            Assert.Equal(model.Count, thing.Count);
        }

        int[] expected = model.ToArray();
        Array.Reverse(expected);
        AssertMatches(thing, expected);
    }
}
```

Per-implementation file:

```csharp
using Dsa.TopicPascal;

namespace Dsa.Tests.TopicPascal;

/// <summary>
/// Runs the whole shared contract against Thing -- every [Fact] in ContractTests is
/// inherited and discovered here -- plus the cases that only mean anything when
/// &lt;this implementation's distinguishing property&gt;.
/// </summary>
public class ThingTests : ContractTests<Thing>
{
    // Only the strengthened variant overrides this.
    protected override void AssertMatches(Thing thing, params int[] expected)
    {
        base.AssertMatches(thing, expected);
        // ... assert the extra invariant ...
    }

    [Fact]
    public void CapacityDoublesOnDemand()
    {
        // <what bug this catches, not what it does>
    }
}
```

xunit is available via implicit usings -- no `using Xunit;` line. `Assert.Equal` takes
expected first.

---

## C++ implementation -- `cpp/NN-topic/thing.hpp`

```cpp
// Title From The Catalog  [structure]
//
// <same header content as the C# file -- including `The problem` first and
// `Where this shows up` near the end -- plus:>
//
// ---------------------------------------------------------------------------
// New C++ syntax in this file, if you are arriving from <the previous chapter>
// ---------------------------------------------------------------------------
//   <construct>    <what it means, and the C# thing it corresponds to or replaces>
#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dsa {

class Thing {
public:
    Thing() = default;

    ~Thing() {
        // One `delete[]` -- and note it is NOT clear(), which keeps the buffer.
        // `delete[] nullptr` is explicitly safe, so the never-used case needs no
        // special handling.
        delete[] data_;
    }

    // Copying is disabled: the default copy would duplicate data_ and hand two
    // objects the same buffer, so both would free it. See cpp\notes\special-members.cpp.
    Thing(const Thing &) = delete;
    Thing &operator=(const Thing &) = delete;

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    /// Does the thing. Amortised O(1).
    void push(int value) {
        // TODO: implement. <the algorithm in prose>
        (void)value;   // only while the parameter is unused, so -Wextra stays quiet
        throw std::logic_error("Thing::push");
    }

    /// The contents, bottom first.
    std::vector<int> to_vector() const {
        // TODO: implement. size_ is known up front, so reserve(size_) once.
        throw std::logic_error("Thing::to_vector");
    }

private:
    int *data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace dsa
```

A destructor that calls a still-stubbed `clear()` must swallow the stub's exception --
letting one escape a destructor calls `std::terminate`:

```cpp
    ~Thing() {
        // A destructor must never let an exception escape. clear() throws while it is
        // still a stub, hence the guard. Delete the try/catch once clear() is written;
        // the finished version cannot throw.
        try {
            clear();
        } catch (const std::logic_error &) {
        }
    }
```

Node types are `struct` (members public by default; no relation to C#'s value-type
structs) with an `explicit` one-argument constructor using a member initialiser list.

---

## C++ shared suite -- `cpp/NN-topic/contract-file.hpp`

```cpp
// Every behaviour all N implementations must share, written once.
//
// Each .test.cpp calls contract::run<TheThing>(...) and gets the whole suite. C#
// needed an interface before its test base could say "any thing"; a function template
// needs nothing -- it just uses the members it uses, and fails to compile if the type
// does not have them. That is the practical difference between generics and templates.
//
// Not a catalogue item and never compiled on its own.
#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "../check.hpp"

namespace contract {

template <typename F>
inline void throws_out_of_range(const std::string &label, F body) {
    try {
        body();
        check::is_true(label + " throws", false);
    } catch (const std::out_of_range &) {
        check::is_true(label + " throws", true);
    }
}

/// Checks the contents through every forward read path there is.
template <typename ThingT>
inline void forward_match(const std::string &label, ThingT &thing, const std::vector<int> &expected) {
    check::equal(label + " size", thing.size(), expected.size());
    check::equal(label + " empty", thing.empty(), expected.empty());
    check::equal(label + " to_vector", thing.to_vector(), expected);
}

template <typename ThingT>
inline void fill(ThingT &thing, const std::vector<int> &values) {
    for (int value : values) thing.push(value);
}

/// The shared suite. Pass contract::forward_match, or something stricter.
template <typename ThingT, typename MatchFn>
inline void run(const std::string &prefix, MatchFn match) {
    const std::string p = prefix + ": ";

    // ---------------- empty ----------------
    {
        ThingT thing;
        match(p + "fresh", thing, {});
    }

    // ... one braced block per case, each with its own fresh object ...
}

} // namespace contract
```

`check.hpp` API: `check::equal(label, actual, expected)` (actual first, unlike xunit),
`check::is_true(label, cond)`, `check::skip(label)`, `check::report()` -> exit code.
`equal` knows how to print a `std::vector`.

Loops that would assert per iteration set a `bool ok` and report once, so a broken
implementation prints one line rather than 100_000.

---

## C++ test driver -- `cpp/NN-topic/thing.test.cpp`

```cpp
#include "thing.hpp"
#include "contract-file.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

// The whole shared suite runs first, then the cases that only mean anything when
// <this implementation's distinguishing property>.
//
// While the implementation is still stubbed, every unwritten method throws
// std::logic_error. main catches it, names the method, and reports whatever passed up
// to that point -- so the run stops at the first thing left to write instead of calling
// std::terminate, and still exits non-zero. An out_of_range from a finished method is a
// real result and is not caught here.
int main() {
    try {
        contract::run<dsa::Thing>(
            "thing",
            [](const std::string &label, dsa::Thing &thing, const std::vector<int> &expected) {
                contract::forward_match(label, thing, expected);
                // the strengthened variant adds its extra assertion here
            });

        {
            // <one braced block per implementation-specific case>
            dsa::Thing thing;
            contract::fill(thing, {1, 2, 3});
            check::equal("thing: does the thing", thing.pop(), 3);
        }
    } catch (const std::logic_error &e) {
        // Counted as a failure on purpose: a run that stopped early must not exit 0 and
        // look like a pass.
        check::is_true(std::string("every method written (stopped at ") + e.what() + ")", false);
    }

    return check::report();
}
```

A test file may `#include` a sibling implementation purely to compare `sizeof` and print
it as a `note` line -- the memory argument in bytes rather than in prose. Mention the
sanitizer build for anything that frees memory:

```
clang++ -std=c++20 -Wall -Wextra -fsanitize=address 03-stacks\linked-stack.test.cpp -o t.exe
```
