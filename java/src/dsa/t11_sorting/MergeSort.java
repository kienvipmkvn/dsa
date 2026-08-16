// Merge Sort  [algorithm]
//
// Idea: split the array in half, sort each half recursively, then merge the two
// sorted halves by repeatedly taking the smaller front element. Stable, and the
// O(n log n) bound is a worst case, not an average.
//
// Time:  O(n log n)   Space: O(n)

package dsa.t11_sorting;

public final class MergeSort {
    private MergeSort() {}

    /** Returns a new sorted array; the input is left untouched. */
    public static int[] sort(int[] input) {
        int[] result = input.clone();
        if (result.length < 2) {
            return result;
        }
        sortRange(result, new int[result.length], 0, result.length - 1);
        return result;
    }

    private static void sortRange(int[] values, int[] buffer, int low, int high) {
        if (low >= high) {
            return;
        }
        int mid = low + (high - low) / 2; // avoids overflow on huge ranges
        sortRange(values, buffer, low, mid);
        sortRange(values, buffer, mid + 1, high);
        merge(values, buffer, low, mid, high);
    }

    private static void merge(int[] values, int[] buffer, int low, int mid, int high) {
        int left = low;
        int right = mid + 1;

        for (int i = low; i <= high; i++) {
            // `<=` keeps equal elements in their original order -> stable.
            if (right > high || (left <= mid && values[left] <= values[right])) {
                buffer[i] = values[left++];
            } else {
                buffer[i] = values[right++];
            }
        }

        System.arraycopy(buffer, low, values, low, high - low + 1);
    }
}
