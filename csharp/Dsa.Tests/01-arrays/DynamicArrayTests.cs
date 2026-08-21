using Dsa.Arrays;

namespace Dsa.Tests.Arrays;

// Mirrors cpp/01-arrays/dynamic-array.test.cpp case for case, so once these pass the
// C++ port has the same target to hit.
public class DynamicArrayTests
{
    [Fact]
    public void FreshArrayIsEmpty()
    {
        var a = new DynamicArray();
        Assert.Equal(0, a.Count);
        Assert.Equal(0, a.Capacity);
        Assert.True(a.IsEmpty);
    }

    [Fact]
    public void CapacityDoublesAndCountTracksEveryPush()
    {
        // Capacity must follow 0 -> 1 -> 2 -> 4 -> 4 -> 8, and Count must track every
        // push exactly.
        var a = new DynamicArray();
        int[] expectedCapacity = [1, 2, 4, 4, 8];

        for (int i = 0; i < 5; i++)
        {
            a.PushBack(i * 10);
            Assert.Equal(i + 1, a.Count);
            Assert.Equal(expectedCapacity[i], a.Capacity);
        }

        Assert.False(a.IsEmpty);

        // Everything survived the reallocations.
        for (int i = 0; i < 5; i++)
        {
            Assert.Equal(i * 10, a[i]);
        }
    }

    [Fact]
    public void WritingThroughTheIndexerSticks()
    {
        var a = new DynamicArray();
        a.PushBack(1);
        a.PushBack(2);

        a[0] = 99;

        Assert.Equal(99, a[0]);
        Assert.Equal(2, a[1]);
    }

    [Fact]
    public void PopBackReturnsTheLastElementAndKeepsCapacity()
    {
        var a = new DynamicArray();
        a.PushBack(7);
        a.PushBack(8);
        a.PushBack(9);
        int capacityBefore = a.Capacity;

        Assert.Equal(9, a.PopBack());
        Assert.Equal(2, a.Count);
        Assert.Equal(capacityBefore, a.Capacity);

        Assert.Equal(8, a.PopBack());
        Assert.Equal(7, a.PopBack());
        Assert.True(a.IsEmpty);
    }

    [Fact]
    public void PopBackOnEmptyThrows()
    {
        var a = new DynamicArray();
        Assert.Throws<InvalidOperationException>(() => a.PopBack());

        // And again after it has been filled and drained.
        a.PushBack(1);
        a.PopBack();
        Assert.Throws<InvalidOperationException>(() => a.PopBack());
    }

    [Fact]
    public void AtIsBoundsCheckedAgainstCount()
    {
        var a = new DynamicArray();
        a.PushBack(5);

        Assert.Equal(5, a.At(0));
        Assert.Throws<ArgumentOutOfRangeException>(() => a.At(1));
        Assert.Throws<ArgumentOutOfRangeException>(() => a.At(99));

        // Slot 3 exists in the buffer after a grow, but is not a live element.
        a.PushBack(6);
        a.PushBack(7); // Capacity is now 4, Count is 3
        Assert.Equal(4, a.Capacity);
        Assert.Throws<ArgumentOutOfRangeException>(() => a.At(3));
    }

    [Fact]
    public void AtRejectsNegativeIndexes()
    {
        // No C++ counterpart: size_t is unsigned, so this case cannot arise there.
        var a = new DynamicArray();
        a.PushBack(5);
        Assert.Throws<ArgumentOutOfRangeException>(() => a.At(-1));
    }

    [Fact]
    public void BulkPushesSurviveEveryGrow()
    {
        var a = new DynamicArray();
        for (int i = 0; i < 1000; i++)
        {
            a.PushBack(i);
        }

        Assert.Equal(1000, a.Count);
        Assert.Equal(1024, a.Capacity);

        for (int i = 0; i < 1000; i++)
        {
            Assert.Equal(i, a[i]);
        }
    }
}
