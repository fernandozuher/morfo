// Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers.
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.List;
import java.util.stream.Collectors;
import morfo.io.Reader;

public class IoDriver {
    static String quoted(String s) {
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

    public static void main(String[] args) {
        var out = new PrintStream(System.out, true, StandardCharsets.UTF_8);
        for (var op : args) {
            try {
                if (op.equals("int")) {
                    int v = Reader.read(Integer::parseInt);
                    out.println(v);
                } else if (op.equals("long")) {
                    long v = Reader.read(Long::parseLong);
                    out.println(v);
                } else if (op.equals("float")) {
                    double v = Reader.read(Double::parseDouble);
                    out.println("~" + v);
                } else if (op.equals("str")) {
                    String v = Reader.read(s -> s);
                    out.println(quoted(v));
                } else if (op.startsWith("ints:")) {
                    List<Integer> values = Reader.read(Integer.parseInt(op.substring(5)), Integer::parseInt);
                    out.println(values.stream().map(String::valueOf).collect(Collectors.joining(",", "[", "]")));
                } else if (op.equals("ln_ints")) {
                    out.println(Arrays.stream(Reader.readLnInts()).mapToObj(String::valueOf).collect(Collectors.joining(",", "[", "]")));
                } else if (op.equals("ln_strs")) {
                    out.println(Arrays.stream(Reader.readLnStrings()).map(IoDriver::quoted).collect(Collectors.joining(",", "[", "]")));
                } else if (op.equals("skip")) {
                    Reader.skipInput();
                } else if (op.startsWith("skip_n:")) {
                    Reader.skipInput(Integer.parseInt(op.substring(7)));
                } else if (op.equals("skip_ln")) {
                    Reader.skipInputLn();
                }
            } catch (RuntimeException e) {
                out.println("!");
                return;
            }
        }
    }
}
