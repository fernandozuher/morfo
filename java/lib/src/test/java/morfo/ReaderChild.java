package morfo;

import com.sun.management.ThreadMXBean;
import java.io.ByteArrayInputStream;
import java.io.FileDescriptor;
import java.io.FileOutputStream;
import java.io.PrintStream;
import java.lang.management.ManagementFactory;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.LinkedList;
import java.util.List;
import java.util.TreeSet;
import java.util.function.Function;
import morfo.io.Reader;

/**
 * The child process of ReaderTest: runs each operation named on the command line over one stdin,
 * printing {@code op=answer} or, for a failure, {@code op=!Exception[:Cause]}. Reader has no seam,
 * so a real process with a real pipe is the only way in.
 */
public final class ReaderChild {

    private ReaderChild() {
    }

    private static String escaped(String s) {
        StringBuilder out = new StringBuilder();
        for (char c : s.toCharArray()) {
            if (c < 0x20 || c >= 0x7F || c == '\\') {
                out.append(String.format("\\u%04x", (int) c));
            } else {
                out.append(c);
            }
        }
        return out.toString();
    }

    private static String render(Object value) {
        return escaped(String.valueOf(value));
    }

    private static String renderList(Collection<?> values) {
        return values.getClass().getSimpleName() + render(values);
    }

    private static int count(String op) {
        return Integer.parseInt(op.substring(op.indexOf(':') + 1));
    }

    private static String run(String op) {
        String name = op.contains(":") ? op.substring(0, op.indexOf(':')) : op;
        switch (name) {
            case "int":
                return render(Reader.read(Integer::parseInt));
            case "long":
                return render(Reader.read(Long::parseLong));
            case "double":
                return render(Reader.read(Double::parseDouble));
            case "str":
                return render(Reader.read(Function.identity()));
            case "strlen":
                return render(Reader.read(Function.identity()).length());
            case "n":
                return renderList(Reader.read(count(op), Integer::parseInt));
            case "nset":
                return renderList(Reader.read(count(op), Integer::parseInt, TreeSet::new));
            case "nlist":
                return renderList(Reader.read(count(op), Integer::parseInt, LinkedList::new));
            case "booleans":
                return render(Arrays.toString(Reader.readLnBooleans()));
            case "bytes":
                return render(Arrays.toString(Reader.readLnBytes()));
            case "shorts":
                return render(Arrays.toString(Reader.readLnShorts()));
            case "chars":
                return render(Arrays.toString(Reader.readLnChars()));
            case "ints":
                return render(Arrays.toString(Reader.readLnInts()));
            case "intsum": {
                int[] v = Reader.readLnInts();
                return v.length + "," + Arrays.stream(v).asLongStream().sum();
            }
            case "longs":
                return render(Arrays.toString(Reader.readLnLongs()));
            case "floats":
                return render(Arrays.toString(Reader.readLnFloats()));
            case "doubles":
                return render(Arrays.toString(Reader.readLnDoubles()));
            case "strings":
                return render(Arrays.toString(Reader.readLnStrings()));
            case "ln":
                return renderList(Reader.readLn(Integer::parseInt, ArrayList::new));
            case "lnset":
                return renderList(Reader.readLn(Integer::parseInt, TreeSet::new));
            case "lnstr":
                return renderList(Reader.readLn(Function.identity(), ArrayDeque::new));
            case "skip":
                Reader.skipInput();
                return "ok";
            case "skipn":
                Reader.skipInput(count(op));
                return "ok";
            case "skipln":
                Reader.skipInputLn();
                return "ok";
            case "bytes.skipn": {
                long before = allocatedBytes();
                Reader.skipInput(count(op));
                return render(allocatedBytes() - before);
            }
            case "bytes.str": {
                int n = count(op);
                long before = allocatedBytes();
                for (int i = 0; i < n; i++) {
                    Reader.read(Function.identity());
                }
                return render(allocatedBytes() - before);
            }
            case "setin":
                System.setIn(new ByteArrayInputStream(op.substring(6).getBytes(StandardCharsets.UTF_8)));
                return "ok";
            case "calls":
                return calls();
            default:
                throw new IllegalArgumentException("unknown op " + op);
        }
    }

    /** The bytes this thread has allocated so far. */
    private static long allocatedBytes() {
        ThreadMXBean threads = (ThreadMXBean) ManagementFactory.getThreadMXBean();
        return threads.getThreadAllocatedBytes(Thread.currentThread().threadId());
    }

    /** read(n, parser, factory) calls the factory once, and the parser once per token, in order. */
    private static String calls() {
        List<String> parsed = new ArrayList<>();
        int[] factoryCalls = {0};
        List<Integer> out = Reader.read(3, s -> {
            parsed.add(s);
            return Integer.parseInt(s);
        }, () -> {
            factoryCalls[0]++;
            return new LinkedList<>();
        });
        return factoryCalls[0] + "," + parsed + "," + renderList(out);
    }

    public static void main(String[] args) {
        PrintStream out = new PrintStream(new FileOutputStream(FileDescriptor.out), true, StandardCharsets.UTF_8);
        for (String op : args) {
            String answer;
            try {
                answer = run(op);
            } catch (Throwable t) {
                answer = "!" + t.getClass().getName();
                if (t.getCause() != null) {
                    answer += ":" + t.getCause().getClass().getName();
                }
            }
            out.println(op + "=" + answer);
        }
    }
}
