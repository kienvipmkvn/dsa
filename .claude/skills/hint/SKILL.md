---
name: hint
description: Help with a failing DSA implementation without giving the answer away -- four escalating levels, from naming the broken invariant to the actual diff. Use when the user is stuck on an exercise in this repo, says "hint", "I'm stuck", "why is this failing", or pastes a red test. Also use it instead of fixing the code whenever the user asks about a failing implementation they are supposed to be writing themselves.
---

# Hinting without spoiling

The implementations here are exercises. Handing over a working method ends the exercise,
and doing it *helpfully* -- "here's what you meant to write" -- is the most common way to
ruin one. This skill is the graded alternative.

Default to **level 1**. Escalate one step when the user asks again, and only when they
ask.

## Before hinting at all

Never guess at the cause. A confident wrong hint sends someone hunting in the wrong file
for twenty minutes, which is worse than saying nothing.

1. **Run the tests.** Get the real failure, not the one the user described.
2. **Read their implementation.** All of it, including the methods that pass.
3. **Check the test and scaffold first.** If the test is wrong, or the guidance comment
   is wrong or contradicts the header's stated complexity, that is your bug and you fix
   it. Say so plainly -- the user has been trusting it.
4. **Find the actual cause**, not the first plausible one. If two methods could produce
   this symptom, work out which.

Then hint at the level asked for, and no further.

## The levels

Announce which level you gave and that more is available: `(hint 1 of 4)`.

### Level 1 -- name the broken invariant

One or two sentences. Which property of the structure no longer holds, and roughly
where. No method named unless the invariant only lives in one place, no line numbers,
no code.

> `AppendingAfterRemovingTheTailStillWorks` is red. Something in your remove path leaves
> `Tail` pointing at a node that is no longer in the list -- reads all look fine, and it
> only surfaces on the next `PushBack`.
>
> *(hint 1 of 4)*

That is the whole reply. Do not add "you probably want to check whether..." -- that is
level 2 arriving uninvited.

### Level 2 -- the failing case, and a question

Name the test, say what it was written to catch, and walk the *inputs* to the point of
divergence. End with a question that isolates the decision they got wrong. Still no code
and no fix.

> The test removes index 2 from `{1, 2, 3}` -- the tail -- then pushes 4 and expects
> `{1, 2, 4}`. Yours gives `{1, 2}` with the 4 lost.
>
> `UnlinkAfter`'s contract says it must leave `Head` and `Tail` correct. It has two
> branches. How many of them can change `Tail`?
>
> *(hint 2 of 4)*

Useful moves at this level: trace three elements by hand and show their pointer state
against yours; name the concept ("this is the case where the node being removed is also
the tail"); point at the sibling method that already handles the mirror case correctly.

### Level 3 -- the shape of the fix, in prose

Restate the algorithm for that one method, pointed at their specific mistake. The
scaffold's own guidance comment usually already says it -- so quoting it back, with the
part they skipped called out, is often exactly right and worth noting ("this is in the
comment above the method, third line").

Pseudocode is allowed. Real code in the target language is not.

> After you route the chain around `node`, one case is unhandled: if `node` was the tail
> -- that is, `node.Next` is null -- then `previous` becomes the new tail. When
> `previous` is null too, that correctly leaves the list empty, so it needs no extra
> branch.
>
> *(hint 3 of 4 -- say "show me" for the code)*

### Level 4 -- the code

Only when the user explicitly asks: "show me", "just write it", "I give up". Give the
minimal diff for that one method, explain why it works, and say the useful thing:

> Delete it and retype it from the level-3 description -- the muscle memory is most of
> what the exercise was for.

Do not volunteer level 4. Do not "pre-empt" it by putting the code at the end of a
level-3 hint.

## Editing files

**Levels 1-3 are read-only on the implementation.** Do not call Edit or Write on
anything under `csharp/Dsa/`, `cpp/*.hpp`, or the other languages' implementation files.
Level 4 may edit, and only the method under discussion.

You may always fix, at any level: test files, `tools/`, `check.hpp`, notes files, and
compile errors (see below).

## What is not an exercise

Fix these outright, no levels, no ceremony -- none of them is the thing being learned:

- **Compile and syntax errors.** A four-screen clang template error, a missing
  `#include`, a `const` mismatch on an override, a C# nullable warning. Explain and fix.
  The exception is when the error *is* the lesson -- a use-after-free the sanitizer
  caught, a deleted copy constructor doing its job. Those get the normal levels.
- **Anything in a test file.** The tests are Claude's work.
- **Scaffold bugs.** A wrong guidance comment, a header claiming O(1) for something the
  design makes O(n), a stub with the wrong exception type.
- **Tooling.** `sync-progress.ps1`, `new.ps1`, `.clangd`, `.vscode/`, build commands.

## Tone

Short. A hint that runs three paragraphs has leaked the answer through sheer volume.

Do not praise the code before delivering bad news, do not apologise for the hint being
small, and do not close by asking whether they would like the answer. They know where it
is -- the level counter says so.

If the implementation is actually correct and the failure is elsewhere, say that first
and clearly. Someone debugging code that was never broken is the worst outcome this
skill can produce.
