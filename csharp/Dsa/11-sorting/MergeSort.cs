// Merge Sort  [algorithm]
//
// Idea: split the array in half, sort each half recursively, then merge the two
// sorted halves back together by repeatedly taking the smaller front element.
// Stable, and the O(n log n) bound is a worst case, not an average.
//
// Time:  O(n log n)   Space: O(n) for the scratch buffer

namespace Dsa.Sorting;

public static class MergeSort
{
    /// <summary>Returns a new sorted array; the input is left untouched.</summary>
    public static int[] Sort(int[] input)
    {
        ArgumentNullException.ThrowIfNull(input);

        int[] result = (int[])input.Clone();
        if (result.Length < 2) return result;

        int[] buffer = new int[result.Length];
        SortRange(result, buffer, 0, result.Length - 1);
        return result;
    }

    private static void SortRange(int[] values, int[] buffer, int low, int high)
    {
        if (low >= high) return;

        int mid = low + (high - low) / 2; // avoids overflow on huge ranges
        SortRange(values, buffer, low, mid);
        SortRange(values, buffer, mid + 1, high);
        Merge(values, buffer, low, mid, high);
    }

    private static void Merge(int[] values, int[] buffer, int low, int mid, int high)
    {
        int left = low;
        int right = mid + 1;

        for (int i = low; i <= high; i++)
        {
            // `<=` keeps equal elements in their original order, which is what
            // makes this sort stable.
            if (right > high || (left <= mid && values[left] <= values[right]))
            {
                buffer[i] = values[left++];
            }
            else
            {
                buffer[i] = values[right++];
            }
        }

        Array.Copy(buffer, low, values, low, high - low + 1);
    }
}
