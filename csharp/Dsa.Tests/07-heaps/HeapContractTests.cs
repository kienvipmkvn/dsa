using Dsa.Heaps;

namespace Dsa.Tests.Heaps;

/// <summary>
/// Every behaviour both heaps must share, written once. MinHeapTests and MaxHeapTests
/// each close the type parameter, and xunit discovers the inherited [Fact]s
/// separately for each -- so one edit here retests both.
///
/// <para>
/// The hook that makes this pull its weight is Compare. Each subclass supplies the
/// ordering its heap claims to implement, and AssertMatches turns that one method
/// into a full structural audit: after <b>every</b> operation in this file it walks
/// the level-order array and asserts that each parent precedes both of its children.
/// That is the invariant the whole chapter is about, it is invisible from Peek and
/// Count alone, and a broken SiftDown will survive a suite that only checks what
/// comes out of Pop.
/// </para>
///
/// <para>
/// Nothing here ever assumes ToArray is sorted, because a heap does not promise that.
/// Contents are compared as multisets -- both sides sorted first -- so the only
/// ordering claims in the file are the ones the structure actually makes: the root is
/// the extreme, and Pop drains in order.
/// </para>
/// </summary>
public abstract class HeapContractTests<THeap> where THeap : BinaryHeap, new()
{
    /// <summary>
    /// The ordering this heap implements: negative when <paramref name="a"/> comes
    /// out before <paramref name="b"/>, positive when it comes out after, zero when
    /// they are interchangeable. MinHeapTests compares ascending, MaxHeapTests
    /// descending, and everything below is written in terms of this.
    /// </summary>
    protected abstract int Compare(int a, int b);

    /// <summary>
    /// Whether <paramref name="above"/> may legally sit directly above
    /// <paramref name="below"/> in the tree. Non-strict on purpose: equal values are
    /// a legal parent and child, and a suite that insisted otherwise would reject
    /// correct heaps full of duplicates.
    /// </summary>
    protected bool Precedes(int above, int below) => Compare(above, below) <= 0;

    /// <summary>The values in the order Pop will hand them back.</summary>
    protected int[] InPopOrder(params int[] values)
    {
        int[] sorted = (int[])values.Clone();
        Array.Sort(sorted, Compare);
        return sorted;
    }

    protected static THeap HeapOf(params int[] values)
    {
        var heap = new THeap();
        foreach (int value in values)
        {
            heap.Push(value);
        }

        return heap;
    }

    /// <summary>
    /// Asserts the heap holds exactly <paramref name="expected"/> as a multiset -- in
    /// any arrangement -- and that the arrangement it chose is a valid heap. Checked
    /// through every read path there is: Count, IsEmpty, ToArray, Peek, plus the
    /// parent-child walk.
    /// </summary>
    protected virtual void AssertMatches(THeap heap, params int[] expected)
    {
        Assert.Equal(expected.Length, heap.Count);
        Assert.Equal(expected.Length == 0, heap.IsEmpty);

        int[] contents = heap.ToArray();
        Assert.Equal(expected.Length, contents.Length);

        // Multiset equality: same values, same number of each, any order. Sorting
        // both sides is how the suite refuses to depend on an order the heap never
        // promised.
        int[] actualSorted = (int[])contents.Clone();
        int[] expectedSorted = (int[])expected.Clone();
        Array.Sort(actualSorted);
        Array.Sort(expectedSorted);
        Assert.Equal(expectedSorted, actualSorted);

        AssertIsAValidHeap(contents);

        if (expected.Length == 0)
        {
            Assert.Throws<InvalidOperationException>(() => heap.Peek());
        }
        else
        {
            // The root is the extreme -- and this is a claim about the *contents*,
            // computed independently of the heap, not merely "whatever is in slot 0".
            Assert.Equal(InPopOrder(expected)[0], heap.Peek());
        }
    }

    /// <summary>
    /// Walks the level-order array and asserts the one rule the structure has: every
    /// parent precedes both of its children.
    ///
    /// <para>
    /// This is the assertion that makes the difference between testing a heap and
    /// testing a sorted collection with extra steps. Pop can return the right value
    /// from an array that is no longer a heap -- it will keep doing so until the one
    /// element that was left in the wrong place reaches the top, which may be
    /// thousands of operations later and in a completely different test. Checking the
    /// structure after every step is what turns that into a failure at the operation
    /// that caused it.
    /// </para>
    /// </summary>
    protected void AssertIsAValidHeap(int[] levelOrder)
    {
        for (int i = 1; i < levelOrder.Length; i++)
        {
            int parent = (i - 1) / 2;
            Assert.True(
                Precedes(levelOrder[parent], levelOrder[i]),
                $"heap property broken: {levelOrder[parent]} at index {parent} sits above " +
                $"{levelOrder[i]} at index {i} in [{string.Join(", ", levelOrder)}]");
        }
    }

    /// <summary>Drains the heap and returns everything it gave back, in that order.</summary>
    protected int[] Drain(THeap heap)
    {
        var drained = new int[heap.Count];
        for (int i = 0; i < drained.Length; i++)
        {
            drained[i] = heap.Pop();
        }

        return drained;
    }

    // ------------------------------------------------------------------
    // Empty heap
    // ------------------------------------------------------------------

    [Fact]
    public void FreshHeapIsEmpty()
    {
        var heap = new THeap();
        AssertMatches(heap);
        Assert.Empty(heap.ToArray());
        Assert.False(heap.Contains(1));
    }

    [Fact]
    public void PoppingAnEmptyHeapThrows()
    {
        var heap = new THeap();
        Assert.Throws<InvalidOperationException>(() => heap.Pop());
        Assert.Throws<InvalidOperationException>(() => heap.Peek());
    }

    [Fact]
    public void PoppingAfterDrainingThrowsAgain()
    {
        // _size has to come all the way back to a genuinely empty state, not merely
        // to something that looks empty from one accessor.
        var heap = HeapOf(3, 1, 2);
        heap.Pop();
        heap.Pop();
        heap.Pop();
        AssertMatches(heap);

        Assert.Throws<InvalidOperationException>(() => heap.Pop());
        Assert.Throws<InvalidOperationException>(() => heap.Peek());
    }

    // ------------------------------------------------------------------
    // Push
    // ------------------------------------------------------------------

    [Fact]
    public void PushKeepsTheHeapValidAfterEveryStep()
    {
        // Six values chosen so that both a new extreme and a value that belongs at
        // the bottom arrive at least once, and so that SiftUp has to travel more than
        // one level. AssertMatches audits the tree after each one.
        var heap = new THeap();

        heap.Push(5);
        AssertMatches(heap, 5);

        heap.Push(3);
        AssertMatches(heap, 5, 3);

        heap.Push(9);
        AssertMatches(heap, 5, 3, 9);

        heap.Push(1);
        AssertMatches(heap, 5, 3, 9, 1);

        heap.Push(7);
        AssertMatches(heap, 5, 3, 9, 1, 7);

        heap.Push(2);
        AssertMatches(heap, 5, 3, 9, 1, 7, 2);
    }

    [Fact]
    public void PushingAscendingValuesStaysValid()
    {
        // Half of this pair is the worst case for SiftUp -- every arrival is a new
        // extreme and travels the whole height of the tree -- and the other half is
        // the case where SiftUp must do nothing at all. Which half is which depends
        // on the subclass, which is exactly why both belong in the shared suite.
        var heap = new THeap();
        for (int i = 1; i <= 15; i++)
        {
            heap.Push(i);
            Assert.Equal(i, heap.Count);
            AssertIsAValidHeap(heap.ToArray());
        }

        Assert.Equal(InPopOrder(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), Drain(heap));
    }

    [Fact]
    public void PushingDescendingValuesStaysValid()
    {
        var heap = new THeap();
        for (int i = 15; i >= 1; i--)
        {
            heap.Push(i);
            Assert.Equal(16 - i, heap.Count);
            AssertIsAValidHeap(heap.ToArray());
        }

        Assert.Equal(InPopOrder(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), Drain(heap));
    }

    [Fact]
    public void PushingDuplicatesKeepsThemAllSeparate()
    {
        // A heap is not a set. Three 7s are three elements, and popping one leaves two.
        var heap = HeapOf(7, 7, 7);
        AssertMatches(heap, 7, 7, 7);

        Assert.Equal(7, heap.Pop());
        AssertMatches(heap, 7, 7);
        Assert.True(heap.Contains(7));
    }

    [Fact]
    public void AHeapOfIdenticalValuesIsStillAValidHeap()
    {
        // The <= trap, isolated. Every parent equals every child here, so a Precedes
        // written with a strict < declares the whole tree broken: SiftUp swaps at
        // every level on the way in, and SiftUp at index 0 compares slot 0 with
        // itself and swaps that too. The contents survive -- which is why this needs
        // the structural walk to catch it and not just a drain.
        var heap = new THeap();
        for (int i = 0; i < 20; i++)
        {
            heap.Push(4);
            AssertIsAValidHeap(heap.ToArray());
        }

        Assert.Equal(20, heap.Count);
        Assert.Equal(4, heap.Peek());

        for (int i = 20; i > 0; i--)
        {
            Assert.Equal(i, heap.Count);
            Assert.Equal(4, heap.Pop());
        }

        AssertMatches(heap);
    }

    // ------------------------------------------------------------------
    // Peek
    // ------------------------------------------------------------------

    [Fact]
    public void PeekDoesNotRemove()
    {
        var heap = HeapOf(4, 8, 2);
        int expected = InPopOrder(4, 8, 2)[0];

        Assert.Equal(expected, heap.Peek());
        Assert.Equal(expected, heap.Peek());
        Assert.Equal(expected, heap.Peek());

        AssertMatches(heap, 4, 8, 2);
    }

    [Fact]
    public void PeekTracksTheExtremeAsElementsArrive()
    {
        // Push a run of values one at a time and re-derive the answer from scratch
        // after each. A heap that only fixes the root when the root is popped passes
        // the drain tests and fails here on the push that should have displaced it.
        int[] values = [50, 20, 80, 10, 90, 30, 5, 95, 40];
        var heap = new THeap();

        for (int i = 0; i < values.Length; i++)
        {
            heap.Push(values[i]);
            Assert.Equal(InPopOrder(values[..(i + 1)])[0], heap.Peek());
        }
    }

    // ------------------------------------------------------------------
    // Pop -- the point of the structure
    // ------------------------------------------------------------------

    [Fact]
    public void PopReturnsEverythingInOrder()
    {
        int[] values = [5, 3, 9, 1, 7, 2, 8, 6, 4];
        var heap = HeapOf(values);

        int[] expected = InPopOrder(values);
        for (int i = 0; i < expected.Length; i++)
        {
            Assert.Equal(expected[i], heap.Pop());
            AssertMatches(heap, expected[(i + 1)..]);
        }

        AssertMatches(heap);
    }

    [Fact]
    public void PopFromOneAndTwoElementHeaps()
    {
        // The two sizes where the "move the last element to the root" step degenerates
        // -- with one element it copies slot 0 onto itself, with two the sift has a
        // left child and no right child. Both are where an off-by-one in the bounds
        // tests of SiftDown shows up first.
        var one = HeapOf(42);
        Assert.Equal(42, one.Pop());
        AssertMatches(one);

        var two = HeapOf(10, 20);
        int[] order = InPopOrder(10, 20);
        Assert.Equal(order[0], two.Pop());
        AssertMatches(two, order[1]);
        Assert.Equal(order[1], two.Pop());
        AssertMatches(two);
    }

    [Fact]
    public void PoppingToEmptyThenRefillingRebuildsTheHeap()
    {
        // The case that catches sifting before shrinking. If SiftDown runs while
        // _size still counts the element that was just moved out of the last slot,
        // the popped value is compared against, swapped with, and quietly reinstated
        // -- so the heap ends up with the value it just handed back still inside it,
        // and the count and the contents stop agreeing.
        var heap = HeapOf(3, 1, 2);
        heap.Pop();
        heap.Pop();
        heap.Pop();
        AssertMatches(heap);
        Assert.False(heap.Contains(1));
        Assert.False(heap.Contains(2));
        Assert.False(heap.Contains(3));

        heap.Push(9);
        AssertMatches(heap, 9);
        Assert.Equal(9, heap.Peek());

        heap.Push(8);
        AssertMatches(heap, 9, 8);
        Assert.Equal(InPopOrder(9, 8), Drain(heap));
    }

    [Fact]
    public void DrainingAndRefillingRepeatedlyStaysCorrect()
    {
        // The same idea at eight increasing depths, because a stale size or a
        // mis-reset index sometimes survives one round trip and not the next.
        var heap = new THeap();

        for (int round = 1; round <= 8; round++)
        {
            var pushed = new int[round];
            for (int i = 0; i < round; i++)
            {
                pushed[i] = (round * 7 + i * 13) % 20;
                heap.Push(pushed[i]);
            }

            Assert.Equal(round, heap.Count);
            AssertMatches(heap, pushed);
            Assert.Equal(InPopOrder(pushed), Drain(heap));
            AssertMatches(heap);
        }
    }

    // ------------------------------------------------------------------
    // ToArray
    // ------------------------------------------------------------------

    [Fact]
    public void ToArrayIsLevelOrderWithTheRootFirst()
    {
        // Documented on BinaryHeap and worth one dedicated case: index 0 is the root,
        // which is what Peek returns and what Pop will hand back next. Nothing is
        // claimed about index 1 onwards beyond the heap property, and this test
        // deliberately does not claim any.
        var heap = HeapOf(5, 3, 9, 1, 7);
        int[] contents = heap.ToArray();

        Assert.Equal(5, contents.Length);
        Assert.Equal(heap.Peek(), contents[0]);
        AssertIsAValidHeap(contents);
    }

    [Fact]
    public void ToArrayCopiesRatherThanAliasing()
    {
        // Mutating the returned array must not reach back into the heap. The obvious
        // wrong answer -- handing out the internal buffer -- is doubly wrong here,
        // because that buffer is longer than Count and holds stale values above it.
        var heap = HeapOf(1, 2, 3);
        int[] contents = heap.ToArray();
        contents[0] = 99;

        AssertMatches(heap, 1, 2, 3);
        Assert.False(heap.Contains(99));
    }

    [Fact]
    public void ToArrayIgnoresTheSlackAboveCount()
    {
        // Push ten, pop six. Four elements are live and six stale values are still
        // lying in the buffer above them. A ToArray that copies Capacity instead of
        // Count reports ten.
        var heap = HeapOf(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
        for (int i = 0; i < 6; i++)
        {
            heap.Pop();
        }

        Assert.Equal(4, heap.ToArray().Length);
        Assert.Equal(4, heap.Count);
    }

    // ------------------------------------------------------------------
    // Contains and Clear
    // ------------------------------------------------------------------

    [Fact]
    public void ContainsFindsElementsAnywhereNotJustTheRoot()
    {
        var heap = HeapOf(50, 20, 80, 10, 90, 30);

        Assert.True(heap.Contains(50));
        Assert.True(heap.Contains(20));
        Assert.True(heap.Contains(80));
        Assert.True(heap.Contains(10));
        Assert.True(heap.Contains(90));
        Assert.True(heap.Contains(30));
        Assert.False(heap.Contains(60));
        Assert.False(new THeap().Contains(0));
    }

    [Fact]
    public void ContainsFindsAValueThatIsNotOnTheRootPath()
    {
        // A search that descends like a binary search tree -- comparing and then
        // taking one branch -- finds the root and misses most of the rest. Siblings
        // are unordered in a heap, so there is no branch to skip. This pushes enough
        // values that at least one lands in a subtree such a search would never
        // enter, and then asks for it.
        var heap = new THeap();
        for (int i = 0; i < 64; i++)
        {
            heap.Push(i * 3);
        }

        for (int i = 0; i < 64; i++)
        {
            Assert.True(heap.Contains(i * 3));
        }

        Assert.False(heap.Contains(1));
        Assert.False(heap.Contains(64 * 3));
    }

    [Fact]
    public void PoppedValuesAreGone()
    {
        // The popped element is still physically in the buffer, above Count. Contains
        // has to scan the live range only, or it reports elements removed long ago.
        int[] values = [1, 2, 3];
        var heap = HeapOf(values);
        int first = heap.Pop();

        Assert.False(heap.Contains(first));
        AssertMatches(heap, InPopOrder(values)[1..]);
    }

    [Fact]
    public void ClearEmptiesAndTheHeapIsReusable()
    {
        var heap = HeapOf(5, 3, 9, 1);

        heap.Clear();
        AssertMatches(heap);
        Assert.False(heap.Contains(3));
        Assert.Throws<InvalidOperationException>(() => heap.Pop());

        heap.Push(4);
        heap.Push(2);
        AssertMatches(heap, 4, 2);
        Assert.Equal(InPopOrder(4, 2), Drain(heap));
    }

    [Fact]
    public void ClearOnAnEmptyHeapIsHarmless()
    {
        var heap = new THeap();
        heap.Clear();
        AssertMatches(heap);
    }

    // ------------------------------------------------------------------
    // BuildFrom -- the O(n) heapify
    // ------------------------------------------------------------------

    [Fact]
    public void BuildFromProducesAValidHeapAndDrainsInOrder()
    {
        // Deliberately hostile input: reverse of the order a min-heap wants, so every
        // internal node has to move. A BuildFrom that loops upwards from 0 instead of
        // downwards from the last parent leaves an array that is not a heap, and the
        // structural walk in AssertMatches is what says so -- the drain alone would
        // very nearly pass.
        int[] values = [9, 8, 7, 6, 5, 4, 3, 2, 1];
        var heap = new THeap();
        heap.BuildFrom(values);

        AssertMatches(heap, values);
        Assert.Equal(InPopOrder(values), Drain(heap));
    }

    [Fact]
    public void BuildFromAgreesWithPushingOneAtATime()
    {
        // Two different algorithms -- n sift-downs from the middle versus n sift-ups
        // from the end -- and they may legitimately produce different arrangements.
        // What they may not differ on is the multiset, the root, or the drain order.
        int[] values = [15, 3, 42, 8, 23, 4, 16, 15, 0, 99, 7];

        var built = new THeap();
        built.BuildFrom(values);

        var pushed = HeapOf(values);

        AssertMatches(built, values);
        Assert.Equal(pushed.Peek(), built.Peek());
        Assert.Equal(Drain(pushed), Drain(built));
    }

    [Fact]
    public void BuildFromReplacesTheExistingContents()
    {
        // "Discards the current contents" means discards, not merges. A BuildFrom
        // that appends leaves a heap of eight.
        var heap = HeapOf(100, 200, 300, 400, 500);
        heap.BuildFrom([1, 2, 3]);

        AssertMatches(heap, 1, 2, 3);
        Assert.False(heap.Contains(100));
        Assert.Equal(3, heap.Count);
    }

    [Fact]
    public void BuildFromHandlesEmptyAndTinyInputs()
    {
        // (_size / 2) - 1 is -1 for zero and one element and 0 for two, so the loop
        // must simply not run in the first two cases. Written with the bound as the
        // start of a downward loop this needs no special case; written as a while
        // loop with the wrong comparison it underflows into the array.
        var heap = HeapOf(1, 2, 3);

        heap.BuildFrom([]);
        AssertMatches(heap);
        Assert.Throws<InvalidOperationException>(() => heap.Pop());

        heap.BuildFrom([42]);
        AssertMatches(heap, 42);
        Assert.Equal(42, heap.Peek());

        heap.BuildFrom([2, 1]);
        AssertMatches(heap, 2, 1);
        Assert.Equal(InPopOrder(2, 1), Drain(heap));
    }

    [Fact]
    public void BuildFromDoesNotAliasTheInputArray()
    {
        // Keeping the caller's array would make every later Push write through into
        // it -- and would make the caller able to corrupt the heap by assignment.
        int[] values = [5, 4, 3, 2, 1];
        var heap = new THeap();
        heap.BuildFrom(values);

        values[0] = 999;

        Assert.False(heap.Contains(999));
        AssertMatches(heap, 5, 4, 3, 2, 1);
    }

    [Fact]
    public void BuildFromKeepsDuplicates()
    {
        int[] values = [4, 4, 4, 1, 4, 4, 4];
        var heap = new THeap();
        heap.BuildFrom(values);

        AssertMatches(heap, values);
        Assert.Equal(InPopOrder(values), Drain(heap));
    }

    // ------------------------------------------------------------------
    // Capacity
    // ------------------------------------------------------------------

    [Fact]
    public void CapacityDoublesOnDemand()
    {
        // The same sequence DynamicArray, ArrayStack and CircularQueue assert:
        // 0 -> 1 -> 2 -> 4 -> 8. Pinning it down is what makes "amortised O(1)
        // pushes" a claim about this code rather than about heaps in general --
        // growing by one instead would pass every other case in the suite.
        var heap = new THeap();
        Assert.Equal(0, heap.Capacity);

        heap.Push(1);
        Assert.Equal(1, heap.Capacity);

        heap.Push(2);
        Assert.Equal(2, heap.Capacity);

        heap.Push(3);
        Assert.Equal(4, heap.Capacity);

        heap.Push(4);
        Assert.Equal(4, heap.Capacity);

        heap.Push(5);
        Assert.Equal(8, heap.Capacity);

        AssertMatches(heap, 1, 2, 3, 4, 5);
    }

    [Fact]
    public void PopAndClearDoNotShrinkTheBuffer()
    {
        // Deliberate: freeing on Pop would make a heap sitting at the capacity
        // boundary allocate and copy on every operation, and a Clear is usually
        // followed by a refill.
        var heap = new THeap();
        for (int i = 0; i < 10; i++)
        {
            heap.Push(i);
        }

        int grown = heap.Capacity;
        Assert.Equal(16, grown);

        heap.Pop();
        heap.Pop();
        Assert.Equal(grown, heap.Capacity);

        heap.Clear();
        Assert.Equal(grown, heap.Capacity);
        AssertMatches(heap);
    }

    // ------------------------------------------------------------------
    // Volume
    // ------------------------------------------------------------------

    [Fact]
    public void BulkPushThenDrainComesOutInOrder()
    {
        // Ten thousand pseudo-shuffled values in, ten thousand ordered values out --
        // which is heap sort, and is chapter 11 arriving early. Also a check that
        // nothing here is accidentally quadratic: 10_000 pushes at O(log n) is about
        // 130_000 comparisons, and at O(n) it is fifty million.
        const int n = 10_000;
        var heap = new THeap();
        var expected = new int[n];

        for (int i = 0; i < n; i++)
        {
            int value = (i * 7919) % n;
            expected[i] = value;
            heap.Push(value);
        }

        Assert.Equal(n, heap.Count);
        AssertIsAValidHeap(heap.ToArray());
        Assert.Equal(InPopOrder(expected), Drain(heap));
    }

    [Fact]
    public void AlreadyOrderedInputAtVolume()
    {
        // Ascending and descending are the two worst cases for the two sift
        // directions, and one of them is the worst case for this heap whichever way
        // round it is. Nothing here is quadratic in either direction if SiftUp stops
        // as soon as the parent precedes -- and if it does not, this is where the
        // suite starts taking noticeable time.
        const int n = 10_000;

        var ascending = new THeap();
        for (int i = 0; i < n; i++)
        {
            ascending.Push(i);
        }

        AssertIsAValidHeap(ascending.ToArray());

        var descending = new THeap();
        for (int i = n - 1; i >= 0; i--)
        {
            descending.Push(i);
        }

        AssertIsAValidHeap(descending.ToArray());
        Assert.Equal(Drain(ascending), Drain(descending));
    }

    [Fact]
    public void BuildFromAtVolume()
    {
        const int n = 10_000;
        var values = new int[n];
        for (int i = 0; i < n; i++)
        {
            values[i] = (i * 6151) % n;
        }

        var heap = new THeap();
        heap.BuildFrom(values);

        Assert.Equal(n, heap.Count);
        AssertIsAValidHeap(heap.ToArray());
        Assert.Equal(InPopOrder(values), Drain(heap));
    }

    // ------------------------------------------------------------------
    // Mixed traffic
    // ------------------------------------------------------------------

    [Fact]
    public void MixedTrafficMatchesAReferenceModel()
    {
        // The most useful test in the file: 2000 pseudo-random operations run against
        // a plain List<int> in lockstep, with the structural walk firing after every
        // one of them. Any disagreement about which element is next, any duplicate
        // mishandled, any sift that leaves the tree subtly wrong, surfaces here in a
        // case nobody thought to write by hand. The seed is fixed, so a failure is
        // reproducible.
        //
        // The value range is deliberately narrow (0..19) so duplicates and repeated
        // extremes come up constantly, and Push is weighted above Pop so the heap
        // spends its time at a real depth rather than hovering around empty.
        //
        // The model finds its own extreme by sorting, which is the O(n log n) work
        // this whole chapter exists to avoid doing per query. That is fine: a model
        // only has to be obviously correct.
        var random = new Random(20260828);
        var heap = new THeap();
        var model = new List<int>();

        for (int step = 0; step < 2000; step++)
        {
            switch (random.Next(7))
            {
                case 0:
                case 1:
                case 2:
                    int value = random.Next(20);
                    heap.Push(value);
                    model.Add(value);
                    break;

                case 3 when model.Count > 0:
                    int expected = InPopOrder(model.ToArray())[0];
                    Assert.Equal(expected, heap.Pop());
                    model.Remove(expected);
                    break;

                case 4 when model.Count > 0:
                    Assert.Equal(InPopOrder(model.ToArray())[0], heap.Peek());
                    break;

                case 5 when model.Count > 40:
                    heap.Clear();
                    model.Clear();
                    break;

                case 6 when model.Count > 8:
                    // Rebuild from what is already there. Legal at any moment, and it
                    // drops BuildFrom into the middle of a live sequence rather than
                    // only ever exercising it on a fresh object.
                    int[] snapshot = model.ToArray();
                    heap.BuildFrom(snapshot);
                    break;
            }

            Assert.Equal(model.Count, heap.Count);
            AssertIsAValidHeap(heap.ToArray());
        }

        AssertMatches(heap, model.ToArray());
        Assert.Equal(InPopOrder(model.ToArray()), Drain(heap));
    }
}
