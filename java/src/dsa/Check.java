// Minimal assertion helper so the Java side needs no build tool and no JUnit jar.
// Each XxxTest class has a `main` that calls these and ends with System.exit(Check.report()).
package dsa;

import java.util.Arrays;
import java.util.Objects;

public final class Check {
    private Check() {}

    private static int passed = 0;
    private static int failed = 0;
    private static int skipped = 0;

    public static void isTrue(String label, boolean condition) {
        if (condition) {
            passed++;
        } else {
            failed++;
            System.out.println("  FAIL  " + label + " -- expected true");
        }
    }

    public static void equal(String label, Object actual, Object expected) {
        boolean ok;
        if (actual instanceof int[] && expected instanceof int[]) {
            ok = Arrays.equals((int[]) actual, (int[]) expected);
        } else if (actual instanceof Object[] && expected instanceof Object[]) {
            ok = Arrays.deepEquals((Object[]) actual, (Object[]) expected);
        } else {
            ok = Objects.equals(actual, expected);
        }

        if (ok) {
            passed++;
        } else {
            failed++;
            System.out.println("  FAIL  " + label);
            System.out.println("        expected: " + show(expected));
            System.out.println("        actual:   " + show(actual));
        }
    }

    public static void skip(String label) {
        skipped++;
        System.out.println("  SKIP  " + label);
    }

    /** Prints the tally and returns the exit code to hand to System.exit. */
    public static int report() {
        System.out.println(passed + " passed, " + failed + " failed, " + skipped + " skipped");
        return failed == 0 ? 0 : 1;
    }

    private static String show(Object value) {
        if (value instanceof int[]) return Arrays.toString((int[]) value);
        if (value instanceof Object[]) return Arrays.deepToString((Object[]) value);
        return String.valueOf(value);
    }
}
