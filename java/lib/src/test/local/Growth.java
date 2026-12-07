// Real-time growth of what CostTest cannot count: operations whose work happens inside a
// final JDK class or on primitives, with nothing to count. Not on the test source set, and
// not in CI, because it reads a clock. A ratio of 2.0 per doubling is linear, 1.0 is flat.
//
// Run from the repository root, after building the port:
//   java -cp java/lib/build/classes/java/main java/lib/src/test/local/Growth.java

import java.util.Arrays;
import java.util.function.IntConsumer;
import morfo.math.Modular;
import morfo.math.Sum;
import morfo.strings.Strings;

public class Growth {

    private static volatile long sink;

    private static double millis(IntConsumer body, int n) {
        long best = Long.MAX_VALUE;
        for (int round = 0; round < 7; round++) {
            long start = System.nanoTime();
            body.accept(n);
            best = Math.min(best, System.nanoTime() - start);
        }
        return best / 1e6;
    }

    private static void measure(String name, IntConsumer body, int... sizes) {
        // Warm up at the largest size, so the first row is not all compilation.
        for (int i = 0; i < 5; i++) {
            body.accept(sizes[sizes.length - 1]);
        }
        StringBuilder line = new StringBuilder(String.format("%-28s", name));
        double previous = 0;
        for (int n : sizes) {
            double ms = millis(body, n);
            line.append(String.format(" n=%-10d %9.3fms", n, ms));
            if (previous > 0) {
                line.append(String.format(" x%.2f", ms / previous));
            }
            previous = ms;
        }
        System.out.println(line);
    }

    public static void main(String[] args) {
        measure("countSubstring no match", n -> sink += Strings.countSubstring("a".repeat(n), "b"), 1 << 22, 1 << 23, 1 << 24);
        measure("countSubstring matches", n -> sink += Strings.countSubstring("ab".repeat(n / 2), "ab"), 1 << 21, 1 << 22, 1 << 23);
        measure("withCharAt", n -> sink += Strings.withCharAt("a".repeat(n), n / 2, 'b').length(), 1 << 21, 1 << 22, 1 << 23);
        measure("Sum.ofDoubles", n -> {
            double[] v = new double[n];
            Arrays.fill(v, 0.1);
            sink += (long) Sum.ofDoubles(v);
        }, 1 << 17, 1 << 18, 1 << 19);
        measure("Modular.pow (exp, flat)", n -> {
            long total = 0;
            for (int i = 0; i < 1000; i++) {
                total += Modular.pow(3L, (long) n + i, 1_000_000_007L);
            }
            sink += total;
        }, 1 << 16, 1 << 24, 1 << 30);
        System.out.println("sink " + sink);
    }
}
