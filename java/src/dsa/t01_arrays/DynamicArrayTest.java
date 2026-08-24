package dsa.t01_arrays;

import dsa.Check;

// Mirrors cpp/01-arrays/dynamic-array.test.cpp case for case, so this port has the
// same target to hit as the C# and C++ ones.
public class DynamicArrayTest {
    // Flip to false when you start implementing. Until then the suite stays green
    // instead of reporting a screenful of failures for a file you have not written
    // yet.
    private static final boolean SKIP_UNTIL_IMPLEMENTED = false;

    public static void main(String[] args) {
        if (SKIP_UNTIL_IMPLEMENTED) {
            Check.skip("Dynamic Array (resizable) -- not implemented yet");
            System.exit(Check.report());
        }

        freshArrayIsEmpty();
        capacityDoublesAndSizeTracksEveryPush();
        writingThroughSetSticks();
        popBackReturnsTheLastElementAndKeepsCapacity();
        popBackOnEmptyThrows();
        atIsBoundsCheckedAgainstSize();
        atRejectsNegativeIndexes();
        bulkPushesSurviveEveryGrow();

        System.exit(Check.report());
    }

    /** Runs {@code body} and reports whether it threw {@code expected}. */
    private static void throwsInstead(String label, Class<? extends Throwable> expected, Runnable body) {
        try {
            body.run();
            Check.isTrue(label + " throws", false);
        } catch (Throwable t) {
            Check.isTrue(label + " throws " + expected.getSimpleName(), expected.isInstance(t));
        }
    }

    private static void freshArrayIsEmpty() {
        DynamicArray a = new DynamicArray();
        Check.equal("fresh size", a.size(), 0);
        Check.equal("fresh capacity", a.capacity(), 0);
        Check.isTrue("fresh is empty", a.isEmpty());
    }

    private static void capacityDoublesAndSizeTracksEveryPush() {
        // Capacity must follow 0 -> 1 -> 2 -> 4 -> 4 -> 8, and size must track
        // every push exactly.
        DynamicArray a = new DynamicArray();
        int[] expectedCapacity = {1, 2, 4, 4, 8};

        for (int i = 0; i < 5; i++) {
            a.pushBack(i * 10);
            Check.equal("size after push " + i, a.size(), i + 1);
            Check.equal("capacity after push " + i, a.capacity(), expectedCapacity[i]);
        }

        Check.isTrue("not empty after pushes", !a.isEmpty());

        // Everything survived the reallocations.
        for (int i = 0; i < 5; i++) {
            Check.equal("value at " + i, a.get(i), i * 10);
        }
    }

    private static void writingThroughSetSticks() {
        DynamicArray a = new DynamicArray();
        a.pushBack(1);
        a.pushBack(2);

        a.set(0, 99);

        Check.equal("write through set", a.get(0), 99);
        Check.equal("neighbour untouched", a.get(1), 2);
    }

    private static void popBackReturnsTheLastElementAndKeepsCapacity() {
        DynamicArray a = new DynamicArray();
        a.pushBack(7);
        a.pushBack(8);
        a.pushBack(9);
        int capacityBefore = a.capacity();

        Check.equal("pop returns last", a.popBack(), 9);
        Check.equal("size drops", a.size(), 2);
        Check.equal("pop keeps capacity", a.capacity(), capacityBefore);

        Check.equal("pop again", a.popBack(), 8);
        Check.equal("pop last one", a.popBack(), 7);
        Check.isTrue("empty after popping all", a.isEmpty());
    }

    private static void popBackOnEmptyThrows() {
        DynamicArray a = new DynamicArray();
        throwsInstead("pop on empty", IllegalStateException.class, a::popBack);

        // And again after it has been filled and drained.
        a.pushBack(1);
        a.popBack();
        throwsInstead("pop on drained", IllegalStateException.class, a::popBack);
    }

    private static void atIsBoundsCheckedAgainstSize() {
        DynamicArray a = new DynamicArray();
        a.pushBack(5);

        Check.equal("at in range", a.at(0), 5);
        throwsInstead("at past end", IndexOutOfBoundsException.class, () -> a.at(1));
        throwsInstead("at way past end", IndexOutOfBoundsException.class, () -> a.at(99));

        // Slot 3 exists in the buffer after a grow, but is not a live element.
        a.pushBack(6);
        a.pushBack(7); // capacity is now 4, size is 3
        Check.equal("capacity before unused-slot check", a.capacity(), 4);
        throwsInstead("at unused capacity", IndexOutOfBoundsException.class, () -> a.at(3));
    }

    private static void atRejectsNegativeIndexes() {
        // No C++ counterpart: size_t is unsigned, so this cannot arise there.
        DynamicArray a = new DynamicArray();
        a.pushBack(5);
        throwsInstead("at negative index", IndexOutOfBoundsException.class, () -> a.at(-1));
    }

    private static void bulkPushesSurviveEveryGrow() {
        DynamicArray a = new DynamicArray();
        for (int i = 0; i < 1000; i++) {
            a.pushBack(i);
        }

        Check.equal("bulk size", a.size(), 1000);
        Check.equal("bulk capacity", a.capacity(), 1024);

        boolean allMatch = true;
        for (int i = 0; i < 1000; i++) {
            if (a.get(i) != i) allMatch = false;
        }
        Check.isTrue("bulk values intact", allMatch);
    }
}
