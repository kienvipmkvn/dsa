"""Trie (prefix tree)  [structure]

The problem
-----------
You have a dictionary -- 300,000 English words -- and a text box. Every keystroke
has to answer two different questions before the next one arrives:

    "is `carting` a word?"                       exact membership
    "what words start with `car`?"               everything under a prefix

and the dictionary is not frozen: words get added and removed while it runs.

What you would reach for first is a hash set (chapter 5). It answers the first
question perfectly -- O(L) to hash the string, one bucket probe, done, and it does
not care that there are 300,000 words. Then it fails the second question as badly
as it is possible to fail it, and not by accident: a hash function's whole job is
to scatter, so "car" and "cart" are guaranteed to land in unrelated buckets. There
is no "look near car" to do. Answering the prefix question from a hash set means
scanning all 300,000 keys, on every keystroke.

The other obvious answer is a sorted array of the words plus binary search
(chapter 12). That one *can* do prefixes -- sorted order puts every word starting
with "car" in one contiguous run, so it is two binary searches for the ends of the
block. But inserting a word shifts an average of n/2 strings, and every one of the
log2(n) comparisons on the way down re-reads the same shared leading characters:
comparing "cartography" against "cartwheel" walks past "cart" before it learns
anything.

The observation: "car", "cart" and "carting" are three separate strings in both of
those designs, and the characters `c`, `a`, `r` are stored three times over.
Store each character *once*, as a step on a path, and the words that share a
prefix share the path. Then a word is a path from the root, and -- this is the part
that pays -- **a prefix is a node**. Reaching it costs the length of the prefix,
and everything under it is exactly the answer set. Nothing in that sentence
mentions n. A trie holding the whole dictionary answers in the same time as a trie
holding four words.

What it costs is memory, and quite a lot of it. Every distinct prefix in the
dictionary becomes an object with a dict in it, so the tree can easily outweigh the
strings it was built from -- a `set` of the same words is smaller and, for pure
exact membership, usually *faster*, because it hashes the string once instead of
chasing one pointer per character. Take the trade when you need the prefix
question. If you only ever ask "is this a word?", close this file and use a `set`.
The second cost is that removal now has an obligation: nodes that stop leading
anywhere have to be pruned, or a long-running trie grows forever.

What it is
----------
A tree where the edges carry the characters and the nodes carry nothing but a flag.
No node stores a word. The word is the path you took to reach it.

After insert("car"), insert("cart"), insert("do"), insert("dog"):

        root
         |
         +-- 'c' -- 'a' -- 'r'* -- 't'*           * = is_word
         |
         +-- 'd' -- 'o'* -- 'g'*

    node "car"  : children {'t': ...}, is_word True
    node "ca"   : children {'r': ...}, is_word False   <- a real node, not a word
    node "do"   : children {'g': ...}, is_word True

`is_word` is doing the load-bearing work: "ca" and "car" are both nodes and only
one of them is a word, and "do" is both a word and on the way to "dog". A node's
flag and a node's children are completely independent -- all four combinations of
the two happen in the picture above.

What it buys, what it costs, and the bug
----------------------------------------
Buys:  every operation is O(L) in the length of the *key*, never in the number of
       words. Prefix queries stop being a search at all -- they are a walk to one
       node.
Costs: one node and one dict per distinct prefix. And keys must be sequences you
       can walk a step at a time; a trie cannot hold something you can only hash.

The classic bug is in `remove`, and it has two halves that fail in opposite
directions:

  * Pruning too much. remove("car") deletes the nodes for 'r', 'a', 'c' on the way
    back up -- and takes "cart" with them, because "cart" was hanging off the 'r'
    node. Caught by `test_removing_a_word_keeps_its_extensions`.
  * Pruning too little. remove("cart") clears the flag and stops, leaving a dead
    't' node behind forever. Caught by `test_remove_prunes_nodes_that_lead_nowhere`,
    which reaches into `_root` and counts the nodes.

A node may be deleted only when it has no children *and* is not itself a word.
Both halves of that, or you have one of the two bugs above.

Time:  insert / contains / starts_with / remove   O(L), L = len(word)
       words_with_prefix                          O(L + total characters returned)
       __len__ / is_empty                         O(1)
Space: O(total distinct prefixes) nodes, each holding a dict

Where this shows up
-------------------
Autocomplete and typeahead everywhere, spell checkers, and the old T9 phone
keypads. IP routing tables are the industrial version -- a bitwise trie over
address prefixes, doing a longest-prefix match on every packet that moves. Git's
object store splits each hash into a two-character directory plus the rest, which
is a two-level trie made out of the filesystem. None of the six standard libraries
ships one; see STDLIB.md for what each language's users reach for instead.

The name is Edward Fredkin's, from 1960 -- he took it from re*trie*val, which is
why half the field says "tree" and the other half says "try". Rene de la Briandais
had described the structure the year before, for exactly this problem: file
searching where the keys share long prefixes and comparing whole keys was the cost
to avoid.

Porting from python/dsa/t01_arrays/dynamic_array.py -- what is new
------------------------------------------------------------------
Chapter 1 was one class over a flat list. This is two classes and a tree, so:

  a second class in one file        `_TrieNode`, leading underscore -- internal to
                                    this module, not part of the public surface
  dict instead of list              children are keyed by character, not by index
  recursion                         the collector and the remover both call
                                    themselves; write the base case first

Python syntax this file needs
-----------------------------
Only what the methods below actually use, on top of what chapter 1 already covered
(indentation, `self`, `@property`, dunders, `raise`, no `++`).

**A dict is the children map.** `{}` is an empty dict, not an empty set::

    node.children['c'] = _TrieNode()      store
    'c' in node.children                  membership, O(1)
    node.children['c']                    read -- raises KeyError if absent
    node.children.get('c')                read -- returns None if absent
    del node.children['c']                remove
    len(node.children)                    how many children
    not node.children                     True when the dict is empty

`.get` is the one to reach for in a lookup walk: it turns "missing child" into a
`None` you can test, with no try/except and no double lookup. It is C#'s
`TryGetValue` and C++'s `find() != end()` in one expression.

**Iterating a dict gives you the keys**, so `for ch, child in node.children.items()`
is how to get both halves at once. `sorted(node.children.items())` walks them in
character order, which is what makes `words_with_prefix` return sorted output
without a sort at the end.

**Strings are iterable and sliceable.** `for ch in word` yields one-character
strings; `word[i]`, `word[:i]` and `word[i:]` are strings too. There is no separate
`char` type -- a character is a string of length 1, which is why dict keys and
string concatenation mix so freely below.

**The empty string is a real key.** `""` is falsy, has length 0, and `for ch in ""`
runs zero times -- so a method that walks the characters of `""` lands on the root
and stops, which is exactly right. Do not special-case it; let it fall out.
`trie.insert("")` marks the root as a word, and the tests check that it does.

**Never write `def f(self, out=[])`.** A default argument is evaluated once, when
the `def` runs, so the *same* list is reused by every call and leaks results from
one call into the next. The idiom is `out=None` then `if out is None: out = []`.
This is the language's most famous footgun and a collector method is exactly where
it bites.

**`_TrieNode | None` is the annotation for "might be None"** -- the return type of
a lookup that can fail. Nothing enforces it at runtime; it tells the reader a None
check is required at the call site.

**`prefix + ch` builds the string on the way down.** Strings are immutable, so this
allocates a new one per node visited -- fine at these sizes, and the alternative
(carrying a list of characters and `"".join`ing at each word) is the optimisation
to reach for only if the volume test says so.
"""


class _TrieNode:
    """One node: a character-keyed map of children, and a flag.

    The node does not know which character led to it or what word it ends -- the
    edges carry the characters and the path carries the word. That is the whole
    difference between a trie and a tree of strings.
    """

    # No per-instance __dict__: one of these exists per distinct prefix, so the
    # saving is multiplied by the size of the tree.
    __slots__ = ("children", "is_word")

    def __init__(self) -> None:
        # A fresh dict per node. Written here in __init__ rather than as a class
        # attribute on purpose: a dict at class level would be shared by every node
        # ever created, which is the same trap as the mutable default argument in
        # the header notes.
        self.children: dict[str, "_TrieNode"] = {}
        self.is_word: bool = False


class Trie:
    def __init__(self) -> None:
        # The root is a real node that is never removed and holds no character. An
        # empty trie is a root with no children -- not None -- so every walk below
        # can start at self._root with no guard.
        self._root: _TrieNode = _TrieNode()
        self._size: int = 0

    def __len__(self) -> int:
        """How many distinct words are stored. O(1) -- maintained, not counted."""
        return self._size

    def is_empty(self) -> bool:
        return self._size == 0

    def insert(self, word: str) -> bool:
        """Add `word`. True if it was not already there, False if it was. O(len)."""
        # Walk from self._root one character at a time. When the
        # character is not already a child, create a _TrieNode and store it under
        # that character; either way, step into the child and carry on.
        #
        # At the end of the word you are standing on the node the path leads to. If
        # it is already flagged, the word was present -- change nothing, return
        # False. Otherwise flag it, bump self._size, return True.
        #
        # The size bump belongs *inside* that check. Inserting "car" twice must
        # leave len(self) at 1, and the only thing that distinguishes the second
        # call from the first is the flag you are about to set.
        node = self._root
        for ch in word:
            child = node.children.get(ch)
            if child is None:
                child = _TrieNode()
                node.children[ch] = child
            node = child

        if node.is_word:
            return False
        node.is_word = True
        self._size += 1
        return True

    def _find_node(self, prefix: str) -> "_TrieNode | None":
        """The node `prefix` leads to, or None if the path runs out.

        The shared half of contains, starts_with and words_with_prefix -- write
        this one first and the other three get short.
        """
        # The same walk as insert, minus the creating: step
        # through the characters, and the moment a character is not among the
        # current node's children, return None. Return the node you end on.
        #
        # For prefix "" the loop body never runs and you return the root. That is
        # correct, not an edge case to guard -- the root is where the empty path
        # ends.
        node = self._root
        for ch in prefix:
            node = node.children.get(ch)
            if node is None:
                return None
        return node

    def contains(self, word: str) -> bool:
        """Is `word` stored? O(len(word))."""
        # Find the node, and answer with *both* facts: the node
        # exists, and it is flagged. Arriving at a node is not the same as having
        # stored a word there -- after insert("cart") alone, "car" walks to a
        # perfectly good node whose flag is False.
        node = self._find_node(word)
        return node is not None and node.is_word

    def __contains__(self, word: str) -> bool:
        # Delegation, not an exercise: this is what makes `"car" in trie` work.
        return self.contains(word)

    def starts_with(self, prefix: str) -> bool:
        """Is any stored word prefixed by `prefix`? O(len(prefix))."""
        # The mirror image of contains: here the node existing is
        # the whole answer and the flag is irrelevant. Compare the two bodies
        # afterwards -- they are one line apart, and that line is the reason this
        # structure exists.
        return self._find_node(prefix) is not None

    def words_with_prefix(self, prefix: str) -> list[str]:
        """Every stored word starting with `prefix`, in ascending order.

        O(len(prefix) + the total length of the words returned).
        """
        # Two halves. Walk to the prefix node -- no node means no
        # matches, so return []. Then collect everything at or below it, which is
        # the recursive half: at each node, if it is flagged the path so far is a
        # word to append, then recurse into the children.
        #
        # Two things to get right:
        #   * the string carried down starts as `prefix` itself, not "". The
        #     characters above the prefix node were never visited, so nothing else
        #     can reconstruct them.
        #   * walk `sorted(node.children.items())` and the output arrives sorted
        #     with no sort at the end. Take a moment to see why that is enough: a
        #     node's own word is appended before any of its children's, and the 'a'
        #     branch is exhausted before the 'b' one starts.
        #
        # A helper method taking (node, path, out) is the natural shape. If you
        # give `out` a default, make it None -- see the header note.
        start = self._find_node(prefix)
        if start is None:
            return []

        # Explicit stack instead of recursion, so depth is not capped by the
        # recursion limit. Pushed in reverse so the smallest character pops first.
        result: list[str] = []
        stack: list[tuple[str, _TrieNode]] = [(prefix, start)]
        while stack:
            path, node = stack.pop()
            if node.is_word:
                result.append(path)
            for ch, child in sorted(node.children.items(), reverse=True):
                stack.append((path + ch, child))
        return result

    def words(self) -> list[str]:
        # Delegation: every word is a word with the empty prefix.
        return self.words_with_prefix("")

    def count_with_prefix(self, prefix: str) -> int:
        """How many stored words start with `prefix`.

        Note the cost this settles for: it builds the list and measures it, so it
        is O(size of the answer) rather than O(len(prefix)). Making it genuinely
        O(len(prefix)) means every node carrying a count of the words beneath it,
        maintained by insert and remove -- a good follow-up once the rest passes.
        """
        return len(self.words_with_prefix(prefix))

    def remove(self, word: str) -> bool:
        """Remove `word`. True if it was there, False if it was not. O(len)."""
        # Clearing the flag is easy; the cleanup is the exercise.
        #
        # Recursion is the natural shape, because "may I delete this node?" can
        # only be answered on the way back *up*. A helper
        # _remove_from(node, word, depth) works like this:
        #
        #   at the end of the word (depth == len(word)):
        #       not flagged -> the word was never here, nothing to do
        #       flagged     -> clear the flag and drop self._size by one
        #   otherwise:
        #       look up the child for word[depth]; missing -> the word is not here
        #       recurse into it, and if that call reports the child is now
        #       disposable, `del` it from this node's children
        #
        #   then report back whether *this* node has become disposable, which is:
        #       no children left, and not itself a word.
        #
        # Both halves of that condition, or you get one of the two bugs named in
        # the header. The root is passed to the helper like any other node but is
        # never deleted by it -- there is no caller above it holding a dict to
        # delete it from.
        #
        # Two different facts want to come back through that one return value
        # ("was it found?" and "is the child disposable?"). Pick the disposable
        # one, and get the other by comparing self._size before and after the
        # call -- one line, here in remove.

        # Iterative rather than the recursive helper sketched above: record each
        # (parent, edge) on the way down, then replay them backwards to prune.
        path: list[tuple[_TrieNode, str]] = []
        node = self._root
        for ch in word:
            child = node.children.get(ch)
            if child is None:
                return False
            path.append((node, ch))
            node = child

        if not node.is_word:
            return False
        node.is_word = False
        self._size -= 1

        # A node is disposable only when it is not a word AND has no children.
        # The first one that fails either test stops the pruning. The root is
        # never in `path` as a child, so it is never deleted.
        for parent, ch in reversed(path):
            child = parent.children[ch]
            if child.is_word or child.children:
                break
            del parent.children[ch]
        return True

    def clear(self) -> None:
        """Drop everything. The old tree is garbage-collected."""
        self._root = _TrieNode()
        self._size = 0
