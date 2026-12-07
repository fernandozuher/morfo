// Package morfoio reads whitespace-delimited tokens and whole lines from
// standard input, parsed as the type the caller names, and prints slices
// and sequences to standard output. Every read shares one cursor, so a
// token read, a line read and a skip can follow one another.
//
// The prefix keeps it clear of the stdlib's own io, so both can be
// imported without an alias. See docs/modules/io-input.md and
// docs/modules/io-output.md.
package morfoio

import (
	"bufio"
	"os"
	"strings"
	"unicode"
	"unicode/utf8"
)

// reader is the shared, buffered stdin reader used by every read function
// in this package. Kept unexported so callers can't reach around the API.
// 64 KiB, where bufio's own default is 4: a token is handed out of this
// buffer, and one that crosses its end takes the slower road below.
var reader = bufio.NewReaderSize(os.Stdin, 1<<16)

// spilled holds a token the buffer could not hand out whole: one that
// crosses its end, or has a byte that is not ASCII. Kept between reads.
var spilled []byte

// isASCIISpace is unicode.IsSpace for a byte under utf8.RuneSelf.
func isASCIISpace(b byte) bool {
	return b == ' ' || (b >= '\t' && b <= '\r')
}

// buffered returns what the reader holds, reading more when it holds
// nothing. Empty at end of input.
func buffered() []byte {
	if reader.Buffered() == 0 {
		if _, err := reader.Peek(1); err != nil {
			return nil
		}
	}
	held, _ := reader.Peek(reader.Buffered())
	return held
}

// skipSpace leaves the reader on the next rune that is not whitespace, and
// reports whether there is one. ASCII is told by the byte, a block at a
// time; anything else is decoded, a no-break space being whitespace too.
func skipSpace() bool {
	for {
		held := buffered()
		if len(held) == 0 {
			return false
		}
		i := 0
		for i < len(held) && isASCIISpace(held[i]) {
			i++
		}
		reader.Discard(i)
		if i == len(held) {
			continue
		}
		if held[i] < utf8.RuneSelf {
			return true
		}
		if r, _, _ := reader.ReadRune(); !unicode.IsSpace(r) {
			reader.UnreadRune()
			return true
		}
	}
}

// nextTokenBytes reads the next whitespace-delimited token from stdin,
// skipping any leading whitespace (including newlines) first. Unlike ReadLn,
// this is not bound to a single line — it mirrors C++'s operator>> stream
// semantics, where whitespace (of any kind) is just a delimiter.
// It panics at end of input rather than returning nothing, which a parser
// would turn into a silent zero value.
//
// The whitespace that ends the token is consumed with it. The bytes are the
// reader's own, or spilled's: they hold until the next read, and a caller
// that keeps the token copies it.
func nextTokenBytes() []byte {
	if !skipSpace() {
		panic("morfo: end of input while reading a token")
	}

	// A token of ASCII that ends inside the buffer is handed out of it.
	held := buffered()
	i := 0
	for i < len(held) && held[i] < utf8.RuneSelf && !isASCIISpace(held[i]) {
		i++
	}
	if i < len(held) && held[i] < utf8.RuneSelf {
		reader.Discard(i + 1)
		return held[:i]
	}

	// Any other is copied and finished rune by rune, which is where a byte
	// that is not UTF-8 becomes U+FFFD.
	spilled = append(spilled[:0], held[:i]...)
	reader.Discard(i)
	for {
		r, _, err := reader.ReadRune()
		if err != nil || unicode.IsSpace(r) {
			return spilled
		}
		spilled = utf8.AppendRune(spilled, r)
	}
}

// nextToken is nextTokenBytes as a string of its own.
func nextToken() string {
	return string(nextTokenBytes())
}

// nextLine reads the next non-blank line, skipping leading whitespace
// (including newlines) first — mirroring C++'s
// `std::getline(is >> std::ws, line)`, which is the line-reading contract
// every port shares (docs/modules/io-input.md).
//
// It panics at end of input, as nextToken does. A byte that is not UTF-8
// comes back as U+FFFD, as in a token.
func nextLine() string {
	if !skipSpace() {
		panic("morfo: end of input while reading a line")
	}

	// To the end of the line or of the input, whichever comes first.
	line, _ := reader.ReadString('\n')
	line = strings.TrimSuffix(line, "\n")
	if !utf8.ValidString(line) {
		line = string([]rune(line))
	}

	// Strip a trailing '\r' left by CRLF line endings.
	return strings.TrimSuffix(line, "\r")
}
