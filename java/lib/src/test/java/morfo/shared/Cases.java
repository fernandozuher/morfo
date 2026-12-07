package morfo.shared;

import static org.junit.jupiter.api.Assertions.fail;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.function.Function;
import java.util.stream.Collectors;

/** Runs a shared case file against a call; the format is in tests/shared/model.py. */
final class Cases {

    private Cases() {
    }

    record Row(String[] fields) {
        private String field(int i) {
            return fields[3 + i];
        }

        int integer(int i) {
            return Integer.parseInt(field(i));
        }

        double number(int i) {
            return Cases.number(field(i));
        }

        int[] ints(int i) {
            return split(field(i)).stream().mapToInt(Integer::parseInt).toArray();
        }

        double[] doubles(int i) {
            return split(field(i)).stream().mapToDouble(Cases::number).toArray();
        }

        String str(int i) {
            return unquote(field(i));
        }

        String[] strs(int i) {
            return split(field(i)).stream().map(Cases::unquote).toArray(String[]::new);
        }

        Integer[] nints(int i) {
            return split(field(i)).stream().map(s -> s.equals("null") ? null : Integer.valueOf(s)).toArray(Integer[]::new);
        }
    }

    static List<String> split(String field) {
        var inner = field.substring(1, field.length() - 1);
        return inner.isEmpty() ? List.of() : Arrays.asList(inner.split(",", -1));
    }

    static String unquote(String quoted) {
        var s = quoted.substring(1, quoted.length() - 1);
        var bytes = new java.io.ByteArrayOutputStream();
        for (int i = 0; i < s.length();) {
            if (s.charAt(i) == '%') {
                bytes.write(Integer.parseInt(s.substring(i + 1, i + 3), 16));
                i += 3;
            } else {
                int cp = s.codePointAt(i);
                bytes.writeBytes(new String(Character.toChars(cp)).getBytes(StandardCharsets.UTF_8));
                i += Character.charCount(cp);
            }
        }
        return bytes.toString(StandardCharsets.UTF_8);
    }

    static double number(String t) {
        return switch (t) {
            case "nan" -> Double.NaN;
            case "inf" -> Double.POSITIVE_INFINITY;
            case "-inf" -> Double.NEGATIVE_INFINITY;
            default -> Double.parseDouble(t);
        };
    }

    static int key3(int x) {
        return Math.abs(x) % 3;
    }

    static boolean same(int a, int b) {
        return a % 2 == b % 2;
    }

    static int cmpDesc(int a, int b) {
        return Integer.compare(b, a);
    }

    static List<Integer> list(int[] a) {
        return Arrays.stream(a).boxed().toList();
    }

    static Integer[] boxed(int[] a) {
        return Arrays.stream(a).boxed().toArray(Integer[]::new);
    }

    static long[] longs(int[] a) {
        return Arrays.stream(a).asLongStream().toArray();
    }

    static List<Long> longList(int[] a) {
        return Arrays.stream(a).asLongStream().boxed().toList();
    }

    static double[] doubles(int[] a) {
        return Arrays.stream(a).asDoubleStream().toArray();
    }

    static List<Double> doubleList(double[] a) {
        return Arrays.stream(a).boxed().toList();
    }

    static Set<Integer> setOf(int[] a) {
        return new HashSet<>(list(a));
    }

    static <T extends Comparable<? super T>> List<T> sorted(Collection<T> items) {
        return items.stream().sorted().toList();
    }

    private static String escape(String s) {
        var out = new StringBuilder("\"");
        for (char c : s.toCharArray()) {
            if ("%\",[]{}:".indexOf(c) >= 0 || c < 0x20 || c == 0x7F) {
                out.append(String.format("%%%02X", (int) c));
            } else {
                out.append(c);
            }
        }
        return out.append('"').toString();
    }

    private static String join(Iterator<?> items) {
        var parts = new ArrayList<String>();
        while (items.hasNext()) {
            parts.add(render(items.next()));
        }
        return "[" + String.join(",", parts) + "]";
    }

    @SuppressWarnings({"unchecked", "rawtypes"})
    static String render(Object v) {
        return switch (v) {
            case null -> "null";
            case Boolean b -> b ? "true" : "false";
            case Double d -> "~" + d;
            case Float f -> "~" + f;
            case Number n -> n.toString();
            case String s -> escape(s);
            case int[] a -> join(Arrays.stream(a).boxed().iterator());
            case long[] a -> join(Arrays.stream(a).boxed().iterator());
            case double[] a -> join(Arrays.stream(a).boxed().iterator());
            case Object[] a -> join(Arrays.asList(a).iterator());
            case Map m -> "{" + new TreeMap<>((Map<Object, Object>) m).entrySet().stream()
                    .map(e -> render(e.getKey()) + ":" + render(e.getValue())).collect(Collectors.joining(",")) + "}";
            case Iterable i -> join(i.iterator());
            default -> throw new IllegalArgumentException("no canonical text for " + v.getClass());
        };
    }

    private static boolean equal(String a, String b) {
        double x = number(a);
        double y = number(b);
        if (Double.isNaN(x) || Double.isNaN(y)) {
            return Double.isNaN(x) && Double.isNaN(y);
        }
        return Double.compare(x, y) == 0;
    }

    private static List<String> tokens(String s) {
        var parts = s.replace("~", "").split("[\\[\\],]");
        return Arrays.stream(parts).filter(p -> !p.isEmpty()).toList();
    }

    private static boolean matches(String actual, String expected) {
        if (!actual.contains("~") && !expected.contains("~")) {
            return actual.equals(expected);
        }
        var a = tokens(actual);
        var b = tokens(expected);
        if (a.size() != b.size()) {
            return false;
        }
        for (int i = 0; i < a.size(); i++) {
            if (!equal(a.get(i), b.get(i))) {
                return false;
            }
        }
        return true;
    }

    private static Path casesDir() {
        for (var dir = Path.of("").toAbsolutePath(); dir != null; dir = dir.getParent()) {
            var candidate = dir.resolve("tests/shared/cases");
            if (Files.isDirectory(candidate)) {
                return candidate;
            }
        }
        throw new IllegalStateException("tests/shared/cases not found");
    }

    static void run(String name, Function<Row, String> call) {
        List<String> lines;
        try {
            lines = Files.readAllLines(casesDir().resolve(name + ".txt"));
        } catch (IOException e) {
            throw new java.io.UncheckedIOException(e);
        }
        var failures = new ArrayList<String>();
        for (var line : lines) {
            if (line.isEmpty() || line.startsWith("#")) {
                continue;
            }
            var fields = line.split("\t", -1);
            if (!fields[1].equals("*") && !Arrays.asList(fields[1].split(",")).contains("java")) {
                continue;
            }
            var expected = fields[fields.length - 1];
            String actual;
            try {
                actual = call.apply(new Row(fields));
            } catch (RuntimeException e) {
                actual = expected.equals("!") ? "!" : "! " + e;
            }
            if (!matches(actual, expected)) {
                failures.add("case " + fields[0] + " concern \"" + fields[2] + "\": expected " + expected + ", got " + actual);
            }
        }
        if (!failures.isEmpty()) {
            fail(String.join("\n", failures.subList(0, Math.min(20, failures.size()))));
        }
    }
}
