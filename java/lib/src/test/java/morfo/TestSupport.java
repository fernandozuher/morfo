package morfo;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Iterator;
import java.util.List;
import java.util.NoSuchElementException;
import java.util.RandomAccess;
import java.util.function.Consumer;

/** Counting elements, once-only sources and small domains, shared by the test classes. */
final class TestSupport {

    private TestSupport() {
    }

    /** Counts what the code under test asks of the elements and sources handed to it. */
    static final class Tally {
        long comparisons;
    }

    /** An int that counts every comparison it takes part in; identity tells equals apart. */
    static final class Counted implements Comparable<Counted> {
        final int value;
        final Tally tally;

        Counted(int value, Tally tally) {
            this.value = value;
            this.tally = tally;
        }

        @Override
        public int compareTo(Counted other) {
            tally.comparisons++;
            return Integer.compare(value, other.value);
        }

        @Override
        public String toString() {
            return Integer.toString(value);
        }
    }

    static List<Counted> counted(Tally tally, int... values) {
        List<Counted> items = new ArrayList<>(values.length);
        for (int v : values) {
            items.add(new Counted(v, tally));
        }
        return items;
    }

    /** An Iterable that may be walked once, and says how far it was walked. */
    static final class Once<T> implements Iterable<T> {
        private final List<T> items;
        int iterations;
        int consumed;

        Once(List<T> items) {
            this.items = items;
        }

        @Override
        public Iterator<T> iterator() {
            if (++iterations > 1) {
                throw new AssertionError("walked twice");
            }
            return new Iterator<>() {
                private int i;

                @Override
                public boolean hasNext() {
                    return i < items.size();
                }

                @Override
                public T next() {
                    if (i >= items.size()) {
                        throw new NoSuchElementException();
                    }
                    consumed++;
                    return items.get(i++);
                }
            };
        }
    }

    @SafeVarargs
    static <T> Once<T> once(T... items) {
        return new Once<>(Arrays.asList(items));
    }

    /** A random-access list counting gets and sets. */
    static final class CountingList<T> extends AbstractList<T> implements RandomAccess {
        private final List<T> items;
        long gets;
        long sets;

        CountingList(List<T> items) {
            this.items = items;
        }

        @Override
        public T get(int index) {
            gets++;
            return items.get(index);
        }

        @Override
        public T set(int index, T value) {
            sets++;
            return items.set(index, value);
        }

        @Override
        public int size() {
            return items.size();
        }
    }

    /** The list 0, 1, .. size - 1 without storing it, counting gets. */
    static final class Virtual extends AbstractList<Integer> implements RandomAccess {
        private final int size;
        long gets;

        Virtual(int size) {
            this.size = size;
        }

        @Override
        public Integer get(int index) {
            if (index < 0 || index >= size) {
                throw new IndexOutOfBoundsException("index " + index);
            }
            gets++;
            return index;
        }

        @Override
        public int size() {
            return size;
        }
    }

    static List<Integer> boxed(int... values) {
        List<Integer> out = new ArrayList<>(values.length);
        for (int v : values) {
            out.add(v);
        }
        return out;
    }

    static long[] toLongs(int[] values) {
        return Arrays.stream(values).asLongStream().toArray();
    }

    static double[] toDoubles(int[] values) {
        return Arrays.stream(values).asDoubleStream().toArray();
    }

    /** Calls body with every array of up to maxLength elements over 0, 1, .. base - 1. */
    static void everyArray(int maxLength, int base, Consumer<int[]> body) {
        for (int length = 0; length <= maxLength; length++) {
            int total = (int) Math.pow(base, length);
            for (int code = 0; code < total; code++) {
                int[] values = new int[length];
                int rest = code;
                for (int i = 0; i < length; i++) {
                    values[i] = rest % base;
                    rest /= base;
                }
                body.accept(values);
            }
        }
    }

    /** The bytes body allocates on this thread, the smallest of several runs, the meter's own cost removed. */
    static long allocated(Runnable body) {
        ThreadMXBean threads = (ThreadMXBean) ManagementFactory.getThreadMXBean();
        long id = Thread.currentThread().threadId();
        long baseline = Long.MAX_VALUE;
        for (int i = 0; i < 16; i++) {
            long before = threads.getThreadAllocatedBytes(id);
            long after = threads.getThreadAllocatedBytes(id);
            baseline = Math.min(baseline, after - before);
        }
        long least = Long.MAX_VALUE;
        for (int i = 0; i < 16; i++) {
            long before = threads.getThreadAllocatedBytes(id);
            body.run();
            long after = threads.getThreadAllocatedBytes(id);
            least = Math.min(least, after - before);
        }
        return Math.max(0, least - baseline);
    }
}
