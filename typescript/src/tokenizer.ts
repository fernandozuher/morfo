import { readSync } from 'node:fs';

// Shared stdin tokenizer used by every read function in this package.
// Mirrors C++'s operator>> stream semantics: whitespace (spaces, tabs,
// newlines) is just a delimiter, not a line boundary.
//
// Reads incrementally, in chunks, never all of stdin up front: an eager
// read blocks until end of input however many lines have been typed, while
// readSync(0, ...) blocks only until at least one byte is there, which at a
// terminal is the next line entered.
//
// What has been read is decoded in runs, not token by token: every byte up
// to the last whitespace of a chunk becomes one string, and tokens are
// slices of it. A run ends at an ASCII whitespace byte, which is never part
// of a multi-byte UTF-8 sequence, so no character is cut; the bytes after
// it, the start of a token still arriving, wait for the next chunk. A token
// is therefore handed out once the whitespace that ends it has been read,
// or the input has ended.

const CHUNK_SIZE = 1 << 16;

// The bytes read and not yet decoded: `pending` of them, an unfinished token.
let chunk = Buffer.alloc(CHUNK_SIZE);
let pending = 0;
let eof = false;

// The run being handed out, and how far into it the reads have gone.
let text = '';
let pos = 0;

function isWhitespace(code: number): boolean {
  // space, or tab, newline, vertical tab, form feed, carriage return
  return code === 0x20 || (code >= 0x09 && code <= 0x0d);
}

function readChunk(): number {
  // A token longer than the buffer: it grows to hold it.
  if (pending === chunk.length) {
    const larger = Buffer.alloc(2 * chunk.length);
    chunk.copy(larger, 0, 0, pending);
    chunk = larger;
  }

  for (;;) {
    try {
      return readSync(0, chunk, pending, chunk.length - pending, null);
    } catch (err) {
      const code = (err as NodeJS.ErrnoException).code;
      // Windows consoles can report stdin as non-blocking, so a readSync
      // with nothing yet typed throws EAGAIN instead of blocking. Sleep
      // briefly and retry rather than busy-spinning at full CPU.
      if (code === 'EAGAIN') {
        Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 10);
        continue;
      }
      if (code === 'EOF') return 0;
      throw err;
    }
  }
}

// Replaces the run, once all of it has been handed out, with the next one.
// False at end of input.
function fill(): boolean {
  while (!eof) {
    const got = readChunk();
    if (got === 0) {
      eof = true;
      break;
    }

    const length = pending + got;
    let cut = length;
    while (cut > pending && !isWhitespace(chunk[cut - 1])) cut--;
    if (cut === pending) {
      // No whitespace yet: the token goes on.
      pending = length;
      continue;
    }

    text = chunk.toString('utf8', 0, cut);
    pos = 0;
    chunk.copyWithin(0, cut, length);
    pending = length - cut;
    return true;
  }

  // The last token of the input has nothing after it.
  text = chunk.toString('utf8', 0, pending);
  pos = 0;
  pending = 0;
  return text.length > 0;
}

// Leaves `pos` on the first character of the next token. False at end of
// input.
function seekToken(): boolean {
  for (;;) {
    const length = text.length;
    let start = pos;
    while (start < length && isWhitespace(text.charCodeAt(start))) start++;
    pos = start;
    if (start < length) return true;
    if (!fill()) return false;
  }
}

// Reads the next whitespace-delimited token, skipping any leading
// whitespace (including newlines) first.
//
// Throws at end of input rather than returning ''. Number('') is 0, not
// NaN, so an empty token read past EOF would otherwise become a
// legitimate-looking zero.
export function nextToken(): string {
  if (!seekToken())
    throw new Error('morfo: end of input while reading a token');

  // A token never crosses two runs: a run ends at whitespace.
  const length = text.length;
  const start = pos;
  let end = start + 1;
  while (end < length && !isWhitespace(text.charCodeAt(end))) end++;
  pos = end;
  return text.slice(start, end);
}

// Reads the next non-blank line, skipping leading whitespace (including
// newlines) first — mirrors C++'s `std::getline(is >> std::ws, line)`.
//
// Throws at end of input, as nextToken does.
export function nextLine(): string {
  if (!seekToken()) throw new Error('morfo: end of input while reading a line');

  // A line may cross any number of runs.
  let line = '';
  for (;;) {
    const newline = text.indexOf('\n', pos);
    if (newline !== -1) {
      line += text.slice(pos, newline);
      pos = newline + 1;
      break;
    }
    line += text.slice(pos);
    pos = text.length;
    if (!fill()) break;
  }

  return line.endsWith('\r') ? line.slice(0, -1) : line;
}
