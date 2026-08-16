package dsa.t11_sorting;

import dsa.Check;

import java.util.Arrays;
import java.util.Random;

public class MergeSortTest {
    public static void main(String[] args) {
        Check.equal("empty", MergeSort.sort(new int[] {}), new int[] {});
        Check.equal("single", MergeSort.sort(new int[] {1}), new int[] {1});
        Check.equal("pair", MergeSort.sort(new int[] {2, 1}), new int[] {1, 2});
        Check.equal("reversed", MergeSort.sort(new int[] {5, 4, 3, 2, 1}), new int[] {1, 2, 3, 4, 5});
        Check.equal("already sorted", MergeSort.sort(new int[] {1, 2, 3}), new int[] {1, 2, 3});
        Check.equal(
                "duplicates",
                MergeSort.sort(new int[] {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5}),
                new int[] {1, 1, 2, 3, 3, 4, 5, 5, 5, 6, 9});
        Check.equal("negatives", MergeSort.sort(new int[] {-3, 0, -7, 2}), new int[] {-7, -3, 0, 2});
        Check.equal("all equal", MergeSort.sort(new int[] {4, 4, 4, 4}), new int[] {4, 4, 4, 4});

        int[] input = {3, 1, 2};
        MergeSort.sort(input);
        Check.equal("does not mutate the input", input, new int[] {3, 1, 2});

        Random random = new Random(20260817L);
        boolean allMatch = true;
        for (int trial = 0; trial < 200; trial++) {
            int[] values = new int[random.nextInt(60)];
            for (int i = 0; i < values.length; i++) {
                values[i] = random.nextInt(200) - 100;
            }
            int[] expected = values.clone();
            Arrays.sort(expected);
            if (!Arrays.equals(MergeSort.sort(values), expected)) {
                allMatch = false;
                System.out.println("        mismatch on: " + Arrays.toString(values));
                break;
            }
        }
        Check.isTrue("matches Arrays.sort on random input", allMatch);

        System.exit(Check.report());
    }
}
