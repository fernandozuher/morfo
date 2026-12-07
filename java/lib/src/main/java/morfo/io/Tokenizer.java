package morfo.io;

import java.io.EOFException;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.nio.charset.StandardCharsets;

/**
 * Shared stdin tokenizer used by every read method in this package. Mirrors
 * C++'s operator>> stream semantics: whitespace (spaces, tabs, newlines) is
 * just a delimiter, not a line boundary.
 *
 * <p>The characters are read a block at a time into a buffer of the
 * tokenizer's own, and a token is cut out of it: a reader asked for one
 * character at a time takes its lock for each. A block is whatever the
 * stream has ready, so a read waits for no more input than it needs.
 * Whitespace is what {@link Character#isWhitespace(char)} says it is.
 */
final class Tokenizer {
    private Tokenizer() {
    }

    private static final InputStreamReader IN =
            new InputStreamReader(System.in, StandardCharsets.UTF_8);

    // What was read and not yet handed out: BUFFER[position .. length).
    private static final char[] BUFFER = new char[1 << 13];
    private static int length;
    private static int position;

    /** Reads the next block. False at end of input. */
    private static boolean fill() throws IOException {
        int got = IN.read(BUFFER, 0, BUFFER.length);
        position = 0;
        length = Math.max(got, 0);
        return got > 0;
    }

    /** Leaves the cursor on the first character of the next token. */
    private static void seekToken(String what) throws IOException {
        while (true) {
            while (position < length && Character.isWhitespace(BUFFER[position])) {
                position++;
            }
            if (position < length) {
                return;
            }
            if (!fill()) {
                throw new UncheckedIOException(
                        new EOFException("morfo: end of input while reading " + what));
            }
        }
    }

    /** Where the run of characters from {@code from} that are not whitespace ends. */
    private static int tokenEnd(int from) {
        int end = from;
        while (end < length && !Character.isWhitespace(BUFFER[end])) {
            end++;
        }
        return end;
    }

    /**
     * Reads the next whitespace-delimited token, skipping any leading
     * whitespace (including newlines) first.
     */
    static synchronized String nextToken() {
        try {
            seekToken("a token");
            int start = position;
            int end = tokenEnd(start);
            position = end;
            if (end < length) {
                return new String(BUFFER, start, end - start);
            }

            // It runs to the end of the block, and may go on in the next.
            StringBuilder token = new StringBuilder(2 * (end - start)).append(BUFFER, start, end - start);
            while (fill()) {
                end = tokenEnd(0);
                token.append(BUFFER, 0, end);
                position = end;
                if (end < length) {
                    break;
                }
            }
            return token.toString();
        } catch (IOException e) {
            throw new UncheckedIOException(e);
        }
    }

    /** Reads the next token and keeps none of it. */
    static synchronized void skipToken() {
        try {
            seekToken("a token");
            position = tokenEnd(position);
            while (position == length && fill()) {
                position = tokenEnd(0);
            }
        } catch (IOException e) {
            throw new UncheckedIOException(e);
        }
    }

    /**
     * Reads a full line, skipping any leading blank lines first, a line of
     * only whitespace included (mirrors C++'s {@code is >> std::ws} before
     * getline). What is left of a line after a token is a line too.
     */
    static synchronized String nextLine() {
        try {
            String line;
            do {
                line = readLine();
            } while (line != null && line.isBlank());

            if (line == null) {
                throw new UncheckedIOException(
                        new EOFException("morfo: end of input while reading a line"));
            }
            return line;
        } catch (IOException e) {
            throw new UncheckedIOException(e);
        }
    }

    /**
     * The characters up to the next line terminator, which is consumed, or
     * to the end of input; null when there are none. A line ends at a
     * {@code \n} or at a {@code \r}, as {@link java.io.BufferedReader}'s
     * does: the {@code \n} of a {@code \r\n} then reads as an empty line,
     * and the caller skips it.
     */
    private static String readLine() throws IOException {
        StringBuilder line = null;
        while (true) {
            if (position == length && !fill()) {
                return line == null || line.isEmpty() ? null : line.toString();
            }
            int start = position;
            int end = start;
            while (end < length && BUFFER[end] != '\n' && BUFFER[end] != '\r') {
                end++;
            }
            position = end;
            if (end < length) {
                position = end + 1;
                return line == null
                        ? new String(BUFFER, start, end - start)
                        : line.append(BUFFER, start, end - start).toString();
            }
            if (line == null) {
                line = new StringBuilder(2 * (end - start));
            }
            line.append(BUFFER, start, end - start);
        }
    }
}
