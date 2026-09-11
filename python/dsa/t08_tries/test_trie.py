import random
import unittest

from dsa.t08_tries.trie import Trie


# One item in this chapter, so there is no shared contract to inherit -- everything
# is here. The comments say what bug each case catches, not what the case does.
class TrieTest(unittest.TestCase):
    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------

    def trie_of(self, *words: str) -> Trie:
        t = Trie()
        for word in words:
            t.insert(word)
        return t

    def assert_holds(self, t: Trie, *expected: str) -> None:
        """Checks the contents through every read path there is.

        Everything below goes through this rather than asserting one method at a
        time, so a bug that makes `contains` and `words()` disagree -- a size
        counter that drifts, a flag set on the wrong node -- fails whichever case
        happens to hit it first.
        """
        words = sorted(expected)
        self.assertEqual(len(words), len(t))
        self.assertEqual(words == [], t.is_empty())
        self.assertEqual(words, t.words())

        for word in words:
            self.assertTrue(t.contains(word), f"contains({word!r})")
            self.assertIn(word, t)
            # Every prefix of a stored word, including the word itself and "",
            # must answer starts_with. This is the assertion that catches a
            # walk that stops one node early.
            for i in range(len(word) + 1):
                self.assertTrue(t.starts_with(word[:i]), f"starts_with({word[:i]!r})")

    def node_count(self, t: Trie) -> int:
        """Nodes in the tree, root included -- reaching past the public surface.

        The only way to see the pruning half of remove. Two tries can agree on
        every public method and still differ here, and the one carrying dead
        nodes is the broken one.
        """
        stack = [t._root]
        seen = 0
        while stack:
            node = stack.pop()
            seen += 1
            stack.extend(node.children.values())
        return seen

    # ------------------------------------------------------------------
    # Empty
    # ------------------------------------------------------------------

    def test_fresh_trie_is_empty(self):
        t = Trie()
        self.assert_holds(t)
        self.assertFalse(t.contains(""))
        self.assertFalse(t.contains("anything"))
        # An empty trie still has a root, and "" still reaches it.
        self.assertTrue(t.starts_with(""))
        self.assertFalse(t.starts_with("a"))
        self.assertEqual([], t.words_with_prefix("a"))

    def test_removing_from_an_empty_trie_reports_false(self):
        # Not an error -- remove is idempotent, like set.discard.
        t = Trie()
        self.assertFalse(t.remove("car"))
        self.assertFalse(t.remove(""))
        self.assert_holds(t)

    # ------------------------------------------------------------------
    # Adding
    # ------------------------------------------------------------------

    def test_insert_reports_whether_the_word_was_new(self):
        t = Trie()
        self.assertTrue(t.insert("car"))
        self.assertFalse(t.insert("car"))
        self.assertEqual(1, len(t))

    def test_size_counts_words_not_nodes(self):
        # "cartography" adds eleven nodes and one word. A size that tracks
        # allocations instead of flags fails right here.
        t = self.trie_of("cartography")
        self.assertEqual(1, len(t))

    def test_contents_after_every_insert(self):
        t = Trie()
        for i, word in enumerate(["do", "dog", "car", "cart", "cat"]):
            t.insert(word)
            self.assertEqual(i + 1, len(t))
        self.assert_holds(t, "car", "cart", "cat", "do", "dog")

    def test_a_word_that_is_a_prefix_of_another(self):
        # Inserted long-first, so "do" lands on a node that already exists and
        # already has a child. An insert that only flags freshly created nodes
        # loses this word.
        t = self.trie_of("dog", "do")
        self.assert_holds(t, "do", "dog")

    def test_a_word_that_extends_an_existing_one(self):
        # And the same pair the other way round: "dog" must not clear or move the
        # flag that "do" left behind.
        t = self.trie_of("do", "dog")
        self.assert_holds(t, "do", "dog")

    def test_the_empty_string_is_a_word_like_any_other(self):
        # It marks the root. The temptation is to reject it or special-case it;
        # the walk handles it on its own, and a guard is what breaks it.
        t = self.trie_of("")
        self.assert_holds(t, "")
        self.assertTrue(t.contains(""))
        self.assertFalse(t.contains("a"))

        t.insert("a")
        self.assert_holds(t, "", "a")
        self.assertTrue(t.remove(""))
        self.assert_holds(t, "a")

    def test_single_characters_and_a_deep_word_coexist(self):
        t = self.trie_of("a", "ab", "abc", "abcd")
        self.assert_holds(t, "a", "ab", "abc", "abcd")
        self.assertEqual(["a", "ab", "abc", "abcd"], t.words_with_prefix("a"))
        self.assertEqual(["abc", "abcd"], t.words_with_prefix("abc"))

    # ------------------------------------------------------------------
    # Reading -- contains vs starts_with
    # ------------------------------------------------------------------

    def test_a_prefix_of_a_word_is_not_itself_a_word(self):
        # The one distinction the whole structure turns on. A contains() that
        # only checks the node exists passes every other case in this file.
        t = self.trie_of("cart")
        self.assertFalse(t.contains("car"))
        self.assertFalse(t.contains("c"))
        self.assertTrue(t.starts_with("car"))
        self.assertTrue(t.contains("cart"))

    def test_a_word_is_not_a_prefix_of_a_shorter_query(self):
        # Running off the end of the tree, rather than off the end of the word.
        t = self.trie_of("car")
        self.assertFalse(t.contains("cart"))
        self.assertFalse(t.starts_with("cart"))

    def test_lookups_that_diverge_partway(self):
        t = self.trie_of("cart")
        self.assertFalse(t.contains("cab"))
        self.assertFalse(t.starts_with("cab"))
        self.assertFalse(t.starts_with("x"))

    # ------------------------------------------------------------------
    # words_with_prefix
    # ------------------------------------------------------------------

    def test_words_with_prefix_returns_the_subtree_in_order(self):
        t = self.trie_of("cat", "car", "cart", "dog", "do", "cab")
        self.assertEqual(["cab", "car", "cart", "cat"], t.words_with_prefix("ca"))
        self.assertEqual(["car", "cart"], t.words_with_prefix("car"))
        self.assertEqual(["do", "dog"], t.words_with_prefix("d"))

    def test_words_with_prefix_includes_the_prefix_when_it_is_a_word(self):
        # Off-by-one in the recursion: the flag on the *starting* node is as real
        # as any below it, and a collector that recurses before it checks itself
        # drops exactly this one word.
        t = self.trie_of("car", "cart")
        self.assertEqual(["car", "cart"], t.words_with_prefix("car"))

    def test_words_with_prefix_rebuilds_the_characters_above_the_start(self):
        # The node knows nothing about how it was reached, so a collector that
        # starts its path at "" returns ["", "t"] here instead of the real words.
        t = self.trie_of("car", "cart")
        self.assertEqual(["cart"], t.words_with_prefix("cart"))
        self.assertEqual(["car", "cart"], t.words_with_prefix(""))

    def test_words_with_prefix_of_a_missing_prefix_is_empty(self):
        t = self.trie_of("car")
        self.assertEqual([], t.words_with_prefix("x"))
        self.assertEqual([], t.words_with_prefix("cars"))

    def test_count_with_prefix(self):
        t = self.trie_of("cat", "car", "cart", "dog")
        self.assertEqual(3, t.count_with_prefix("ca"))
        self.assertEqual(2, t.count_with_prefix("car"))
        self.assertEqual(4, t.count_with_prefix(""))
        self.assertEqual(0, t.count_with_prefix("z"))

    # ------------------------------------------------------------------
    # Removing -- the half of the chapter that is actually hard
    # ------------------------------------------------------------------

    def test_remove_reports_whether_the_word_was_there(self):
        t = self.trie_of("car")
        self.assertTrue(t.remove("car"))
        self.assertFalse(t.remove("car"))
        self.assert_holds(t)

    def test_removing_a_prefix_of_a_stored_word(self):
        # Pruning too much, half one: "cart" hangs off the 'r' node that
        # remove("car") is walking back through. Only the flag may come off.
        t = self.trie_of("car", "cart")
        self.assertTrue(t.remove("car"))
        self.assert_holds(t, "cart")
        self.assertTrue(t.starts_with("car"))
        self.assertFalse(t.contains("car"))

    def test_removing_a_word_keeps_its_extensions(self):
        # Pruning too much, half two: several extensions, and a shared branch
        # above them that must survive as well.
        t = self.trie_of("car", "cart", "carting", "cats")
        self.assertTrue(t.remove("car"))
        self.assert_holds(t, "cart", "carting", "cats")

    def test_removing_an_extension_keeps_the_shorter_word(self):
        # The mirror: the walk back up must stop at "car" because it is a word,
        # even though it has no children left.
        t = self.trie_of("car", "cart")
        self.assertTrue(t.remove("cart"))
        self.assert_holds(t, "car")
        self.assertFalse(t.starts_with("cart"))

    def test_remove_prunes_nodes_that_lead_nowhere(self):
        # Pruning too little. Every public method passes without any pruning at
        # all, so this is the only case that fails a remove which just clears the
        # flag -- and a trie that never prunes grows without bound.
        t = Trie()
        empty_nodes = self.node_count(t)

        t.insert("cartography")
        self.assertEqual(empty_nodes + 11, self.node_count(t))

        t.remove("cartography")
        self.assertEqual(empty_nodes, self.node_count(t))
        self.assert_holds(t)

    def test_remove_prunes_back_to_the_nearest_surviving_word(self):
        # Partial pruning: "cart" goes, taking 'i','n','g' with it -- and stopping
        # at the 't', which is still a word.
        t = self.trie_of("cart", "carting")
        before = self.node_count(t)
        self.assertTrue(t.remove("carting"))
        self.assertEqual(before - 3, self.node_count(t))
        self.assert_holds(t, "cart")

    def test_remove_prunes_back_to_the_nearest_branch(self):
        # And stopping at a node that is not a word but still has another child.
        t = self.trie_of("cat", "cab")
        before = self.node_count(t)
        self.assertTrue(t.remove("cab"))
        self.assertEqual(before - 1, self.node_count(t))
        self.assert_holds(t, "cat")

    def test_removing_a_word_that_was_never_there_changes_nothing(self):
        # Including a "word" that is a live prefix, and one that runs off the end
        # of the tree -- neither may prune, and neither may touch the size.
        t = self.trie_of("cart")
        before = self.node_count(t)

        self.assertFalse(t.remove("car"))
        self.assertFalse(t.remove("carting"))
        self.assertFalse(t.remove("dog"))

        self.assertEqual(before, self.node_count(t))
        self.assert_holds(t, "cart")

    def test_drain_then_refill(self):
        # A plain drain leaves a trie that looks fine; refilling is what catches a
        # size counter that went negative or a root that got replaced by a prune.
        words = ["car", "cart", "cat", "do", "dog"]
        t = self.trie_of(*words)

        for word in words:
            self.assertTrue(t.remove(word))
        self.assert_holds(t)
        self.assertEqual(self.node_count(Trie()), self.node_count(t))

        for word in words:
            self.assertTrue(t.insert(word))
        self.assert_holds(t, *words)

    # ------------------------------------------------------------------
    # Clearing
    # ------------------------------------------------------------------

    def test_clear_empties_the_trie_and_it_is_reusable(self):
        t = self.trie_of("car", "cart", "dog")
        t.clear()
        self.assert_holds(t)
        self.assertFalse(t.starts_with("c"))

        t.insert("cat")
        self.assert_holds(t, "cat")

    # ------------------------------------------------------------------
    # Volume
    # ------------------------------------------------------------------

    def test_ten_thousand_words(self):
        # Proves nothing here is accidentally O(n) per lookup: these are all
        # distinct keys sharing long prefixes, which is the shape a trie is for.
        t = Trie()
        words = [f"word{i:05d}" for i in range(10_000)]
        for word in words:
            self.assertTrue(t.insert(word))

        self.assertEqual(10_000, len(t))
        self.assertTrue(all(t.contains(w) for w in words))
        self.assertEqual(10_000, t.count_with_prefix("word"))
        self.assertEqual(1_000, t.count_with_prefix("word00"))
        self.assertEqual(10, t.count_with_prefix("word0000"))
        self.assertEqual(sorted(words), t.words())

    def test_a_very_long_word(self):
        # 400 characters, which is one node per character and -- if remove and the
        # collector are written recursively, as the guidance suggests -- 400 stack
        # frames deep.
        #
        # Deliberately under Python's default recursion limit of 1000, because
        # that limit is a genuine constraint on this design rather than something
        # a test should be proving. A trie over long keys (URLs, file paths, DNA)
        # is one of the few structures where it bites in practice, and the fix is
        # an explicit stack instead of the call stack -- the same swap the
        # recursion drawing in DRAFT/segment-tree.txt is about.
        long_word = "ab" * 200
        t = self.trie_of(long_word)
        self.assertTrue(t.contains(long_word))
        self.assertTrue(t.starts_with(long_word[:300]))
        self.assertEqual([long_word], t.words_with_prefix(long_word[:300]))
        self.assertTrue(t.remove(long_word))
        self.assert_holds(t)

    # ------------------------------------------------------------------
    # Mixed traffic
    # ------------------------------------------------------------------

    def test_mixed_traffic_matches_a_set(self):
        # The most useful test in the file: 4000 pseudo-random operations against
        # a plain `set` in lockstep. The alphabet is three letters and the words
        # are short, so prefixes collide constantly and the interesting cases --
        # inserting a word that is a prefix of a stored one, removing a word with
        # live extensions -- come up hundreds of times. The seed is fixed, so a
        # failure reproduces exactly.
        rng = random.Random(20260910)
        t = Trie()
        model: set[str] = set()
        alphabet = "abc"

        def random_word() -> str:
            return "".join(rng.choice(alphabet) for _ in range(rng.randint(0, 4)))

        for _ in range(4000):
            word = random_word()
            roll = rng.randint(0, 5)

            if roll <= 2:
                self.assertEqual(word not in model, t.insert(word))
                model.add(word)
            elif roll == 3:
                self.assertEqual(word in model, t.remove(word))
                model.discard(word)
            elif roll == 4:
                self.assertEqual(word in model, t.contains(word))
            else:
                expected = sorted(w for w in model if w.startswith(word))
                self.assertEqual(expected, t.words_with_prefix(word))
                self.assertEqual(expected != [], t.starts_with(word))

            self.assertEqual(len(model), len(t))

        self.assert_holds(t, *model)


if __name__ == "__main__":
    unittest.main()
