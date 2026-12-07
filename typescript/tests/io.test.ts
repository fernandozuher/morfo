// io-input.md and io-output.md through a real process, text on a pipe: what the
// shared fixtures cannot reach. Each case gets a process, since the readers keep
// one cursor over stdin.
import test, { mock } from 'node:test';
import assert from 'node:assert/strict';
import { print, println } from '../src/index.ts';
import { once, output, run, thrownBy, untyped } from './support.ts';

const value = (expression: any, stdin: any) =>
  JSON.parse(output(`console.log(JSON.stringify(${expression}))`, stdin));

// read --------------------------------------------------------------------------

test('read: one token, cast with the parser', () => {
  assert.deepEqual(value('[read(Number), read(String)]', '12 ab\n'), [
    12,
    'ab',
  ]);
  assert.equal(value('read(parseInt)', '7\n'), 7);
  assert.equal(value('read(parseFloat)', '1.5\n'), 1.5);
  assert.equal(
    value('String(read(BigInt))', '123456789012345678901234\n'),
    '123456789012345678901234',
  );
});

test('read: the parser sees the token and nothing else', () => {
  assert.deepEqual(value('read((...args) => args)', 'x\n'), ['x']);
});

test('read: several parsers, one token each, left to right, as an array', () => {
  assert.deepEqual(value('read(String, Number)', 'a 1\n'), ['a', 1]);
  assert.deepEqual(
    value(
      'read(Number, Number, Number, Number, Number, Number, Number, Number)',
      '1 2 3 4 5 6 7 8\n',
    ),
    [1, 2, 3, 4, 5, 6, 7, 8],
  );
  assert.deepEqual(value('read(parseInt, parseInt)', '11 22\n'), [11, 22]);
  assert.deepEqual(
    value(
      '(() => { const order = []; const p = (t) => { order.push(t); return t; }; read(p, p, p); return order; })()',
      'a b c\n',
    ),
    ['a', 'b', 'c'],
  );
});

test('read: every token of a multi-read crosses a line break', () => {
  assert.deepEqual(value('read(Number, Number)', '1\n\n2\n'), [1, 2]);
});

test('read: a count reads that many tokens into an array', () => {
  assert.deepEqual(value('read(3, Number)', '1 2\n3\n'), [1, 2, 3]);
  assert.deepEqual(value('read(1, Number)', '5\n'), [5]);
  assert.deepEqual(value('read(2, parseInt)', '10 20\n'), [10, 20]);
});

test('read: a count of 0 is an empty array and consumes nothing', () => {
  assert.deepEqual(value('[read(0, Number), read(Number)]', '9\n'), [[], 9]);
});

test('read: the container form is handed the array and its answer comes back', () => {
  assert.deepEqual(
    value('[...read(3, String, (a) => new Set(a))]', 'x y x\n'),
    ['x', 'y'],
  );
  assert.equal(value('read(2, Number, (a) => a.length)', '1 2\n'), 2);
  assert.equal(
    value('read(2, Number, (a) => Array.isArray(a))', '1 2\n'),
    true,
  );
});

test('read: no parser is an error, with or without a count', () => {
  assert.match(thrownBy('read()', '1\n'), /Error: /);
  assert.match(thrownBy('read(2)', '1 2\n'), /^TypeError: /);
});

test('read: all of the six ASCII whitespace characters delimit tokens', () => {
  assert.deepEqual(
    value('read(6, Number)', '1\t2\n3\v4\f5\r6'),
    [1, 2, 3, 4, 5, 6],
  );
});

test('read: end of input is an Error, every time it is asked', () => {
  assert.equal(
    thrownBy('read(Number)', ''),
    'Error: morfo: end of input while reading a token',
  );
  assert.equal(
    output(
      `for (let i = 0; i < 2; i++) {
         try { read(Number); console.log('read'); }
         catch (e) { console.log(e.constructor.name); }
       }`,
      '',
    ),
    'Error\nError\n',
  );
});

test('read: end of input in the middle of a count or of several parsers', () => {
  assert.match(thrownBy('read(3, Number)', '1 2'), /end of input/);
  assert.match(thrownBy('read(Number, Number)', '1'), /end of input/);
});

// What was read is decoded in runs, and a token is a slice of one: a call
// into the decoder for every token is what the reading cost.
const COUNT_DECODES = `
let decodes = 0;
const decode = Buffer.prototype.toString;
Buffer.prototype.toString = function (...args) {
  decodes++;
  return decode.apply(this, args);
};`;

test('read, readLn and skipInput: text is decoded by the chunk, not by the token', () => {
  const tokens = 20_000;
  const line = `${new Array(1000).fill('1234567').join(' ')}\n`;
  const stdin = line.repeat(tokens / 1000);
  // A pipe hands over what it holds, which may be far less than the 64 KiB asked for.
  const chunks = Math.ceil(stdin.length / 512);

  for (const reading of [
    `read(${tokens}, Number).length`,
    `Array.from({ length: ${tokens} }, () => read(Number)).length`,
    `(skipInput(${tokens - 1}), read(Number), ${tokens})`,
    `Array.from({ length: ${tokens / 1000} }, () => readLn(Number)).flat().length`,
  ]) {
    const [decodes, got] = output(
      `${COUNT_DECODES}
       const got = ${reading};
       console.log(decodes, got);`,
      stdin,
    )
      .split(' ')
      .map(Number);
    assert.equal(got, tokens, reading);
    assert.ok(decodes <= chunks + 1, `${decodes} decodes: ${reading}`);
  }
});

test('read: a count past the input ends at the end of input, whatever its size', () => {
  for (const count of ['5', '2 ** 32', '2 ** 53', 'Infinity']) {
    assert.match(thrownBy(`read(${count}, Number)`, '1 2\n'), /end of input/);
  }
});

test('read: a parser answering NaN is rejected, the token named', () => {
  for (const parser of ['Number', 'parseInt', 'parseFloat']) {
    assert.equal(
      thrownBy(`read(${parser})`, 'abc\n'),
      'Error: morfo: cannot parse "abc" as a number',
    );
  }
  assert.match(thrownBy('read(() => NaN)', 'abc\n'), /cannot parse "abc"/);
  assert.match(thrownBy('read(2, Number)', '1 x\n'), /cannot parse "x"/);
  assert.match(thrownBy('read(String, Number)', 'a x\n'), /cannot parse "x"/);
});

test('read: the token NaN is the one way to ask for it', () => {
  assert.equal(output('console.log(read(Number))', 'NaN\n'), 'NaN\n');
  assert.equal(output('console.log(read(parseFloat))', 'NaN\n'), 'NaN\n');
});

test('read: a parser that throws surfaces its own error', () => {
  assert.match(thrownBy('read(BigInt)', 'abc\n'), /^SyntaxError: /);
  assert.match(
    thrownBy('read(() => { throw new URIError("mine"); })', 'x\n'),
    /^URIError: mine/,
  );
});

test('read: a parser that cannot fail is untouched', () => {
  assert.equal(value('read(String)', 'NaN\n'), 'NaN');
  assert.equal(value('read((t) => t.length)', 'abcd\n'), 4);
});

test('read: Infinity is a value, not a failure', () => {
  assert.equal(output('console.log(read(Number))', 'Infinity\n'), 'Infinity\n');
});

// readLn ------------------------------------------------------------------------

test('readLn: the whole line, split on whitespace', () => {
  assert.deepEqual(value('readLn(Number)', '1 2  3\t4\n5\n'), [1, 2, 3, 4]);
  assert.deepEqual(value('readLn(String)', 'a bc\n'), ['a', 'bc']);
  assert.deepEqual(value('readLn(parseInt)', '10 20\n'), [10, 20]);
});

test('readLn: the parser sees the token and nothing else', () => {
  assert.deepEqual(value('readLn((...args) => args.length)', 'a b\n'), [1, 1]);
});

test('readLn: the container form', () => {
  assert.deepEqual(
    value('[...readLn(Number, (a) => new Set(a))]', '1 1 2\n'),
    [1, 2],
  );
  assert.equal(value('readLn(Number, (a) => a.length)', '1 2 3\n'), 3);
  assert.equal(value('readLn(String, (a) => a.join("-"))', 'a b\n'), 'a-b');
});

test('readLn: blank lines before the line are skipped, as the docs say', () => {
  assert.deepEqual(value('readLn(Number)', '\n  \n1 2\n'), [1, 2]);
});

test('readLn: the end of input without a final newline, and a CR', () => {
  assert.deepEqual(value('readLn(Number)', '1 2'), [1, 2]);
  assert.deepEqual(value('readLn(Number)', '1 2\r\n'), [1, 2]);
});

test('readLn: after read it takes the rest of that line', () => {
  assert.deepEqual(
    value('[read(Number), readLn(Number), read(Number)]', '1 2 3\n4\n'),
    [1, [2, 3], 4],
  );
});

test('readLn: no parser is an error', () => {
  assert.match(thrownBy('readLn()', '1\n'), /Error: /);
});

test('readLn: end of input and a NaN answer are Errors', () => {
  assert.equal(
    thrownBy('readLn(Number)', ''),
    'Error: morfo: end of input while reading a line',
  );
  assert.equal(
    thrownBy('readLn(Number)', '1 x\n'),
    'Error: morfo: cannot parse "x" as a number',
  );
  assert.match(thrownBy('readLn(Number)', '   \n\n'), /end of input/);
});

test('readLn: the token NaN passes, as for read', () => {
  assert.equal(output('console.log(readLn(Number)[0])', 'NaN\n'), 'NaN\n');
});

// skipInput, skipInputLn --------------------------------------------------------

test('skipInput: one token by default', () => {
  assert.equal(value('(skipInput(), read(Number))', '1 2\n'), 2);
});

test('skipInput: n tokens, across lines', () => {
  assert.equal(value('(skipInput(3), read(Number))', '1\n2 3\n4\n'), 4);
});

test('skipInput: 0 consumes nothing', () => {
  assert.equal(value('(skipInput(0), read(Number))', '1\n'), 1);
});

test('skipInput: past the end is an Error', () => {
  assert.match(thrownBy('skipInput()', ''), /^Error: .*end of input/);
  assert.match(thrownBy('skipInput(2)', '1'), /^Error: .*end of input/);
});

test('skipInputLn: the whole line, blank lines before it included', () => {
  assert.equal(value('(skipInputLn(), read(Number))', '1 2\n3\n'), 3);
  assert.equal(value('(skipInputLn(), read(Number))', '\n\n1 2\n3\n'), 3);
});

test('skipInputLn: past the end is an Error', () => {
  assert.match(thrownBy('skipInputLn()', ''), /^Error: .*end of input/);
});

test('skipInput and skipInputLn answer undefined', () => {
  assert.equal(
    output('console.log(skipInput(), skipInputLn())', '1 2\n3\n'),
    'undefined undefined\n',
  );
});

// print -------------------------------------------------------------------------

test('print: one line, joined by a space or by sep', () => {
  assert.equal(output('print([1, 2, 3])'), '1 2 3\n');
  assert.equal(output('print([1, 2, 3], ", ")'), '1, 2, 3\n');
  assert.equal(output('print([1, 2], "")'), '12\n');
});

test('print: an empty array is one empty line', () => {
  assert.equal(output('print([])'), '\n');
});

test('print: strings, one element, and a % that is not a format', () => {
  assert.equal(output('print(["a b", "c"])'), 'a b c\n');
  assert.equal(output('print([1])'), '1\n');
  assert.equal(output('print(["%d", "%s"])'), '%d %s\n');
});

test('print: an object goes through Array.prototype.join, as the doc says', () => {
  assert.equal(output('print([{ a: 1 }])'), '[object Object]\n');
  assert.equal(output('print([[1, 2], 3])'), '1,2 3\n');
});

test('print: an iterable that is not an array is a TypeError, the doc keeping it narrower', () => {
  assert.throws(() => untyped(print)(new Set([1])), TypeError);
  assert.throws(() => untyped(print)(once([1])), TypeError);
});

// println -----------------------------------------------------------------------

test('println: one element per line', () => {
  assert.equal(output('println([1, 2, 3])'), '1\n2\n3\n');
});

test('println: an empty sequence prints nothing', () => {
  assert.equal(output('println([])'), '');
  assert.equal(output('println((function* () {})())'), '');
});

test('println: every iterable shape, unmaterialized', () => {
  assert.equal(output('println(new Set([1, 2]))'), '1\n2\n');
  assert.equal(output('println(new Map([[1, 2]]).values())'), '2\n');
  assert.equal(
    output('println((function* () { yield 1; yield 2; })())'),
    '1\n2\n',
  );
  assert.equal(output('println([1, 2].values().map((v) => v * 2))'), '2\n4\n');
  assert.equal(output('println("ab")'), 'a\nb\n');
});

test('println: an object prints inspected, as console.log has it', () => {
  assert.equal(output('println([{ a: 1 }])'), '{ a: 1 }\n');
  assert.equal(output('println([[1, 2]])'), '[ 1, 2 ]\n');
  assert.equal(output('println([new Map([[1, 2]])])'), 'Map(1) { 1 => 2 }\n');
  assert.equal(
    output('println([Object.create(null)])'),
    '[Object: null prototype] {}\n',
  );
});

test('println: formats as console.log does for a single argument', () => {
  assert.equal(
    output('println([null, undefined, true])'),
    'null\nundefined\ntrue\n',
  );
  assert.equal(output('println([1.5, -0, NaN, 5n])'), '1.5\n-0\nNaN\n5n\n');
  assert.equal(output('println(["%d %s"])'), '%d %s\n');
});

test('println: a large lazy sequence, whole and in order, through a pipe', () => {
  const n = 300_000;
  const printed = output(
    `println((function* () { for (let i = 0; i < ${n}; i++) yield i; })())`,
  );
  const lines = printed.split('\n');
  assert.equal(lines.length, n + 1);
  assert.equal(lines[n], '');
  assert.equal(lines[0], '0');
  assert.equal(lines[123_456], '123456');
  assert.equal(lines[n - 1], String(n - 1));
});

test('println: nothing is left buffered past the call', () => {
  assert.equal(
    output('println([1, 2]); console.log("x"); println([3]);'),
    '1\n2\nx\n3\n',
  );
});

test('println: one element past the buffer size, and multi-byte text whole', () => {
  // Built in the child: Linux refuses a single argument over 128 KiB.
  const big = 'é'.repeat(70_000);
  assert.equal(output('println(["é".repeat(70000), 1])'), `${big}\n1\n`);
});

test('println: flushes as it goes, so a lazy sequence is not materialized', () => {
  const writes: any[] = [];
  const write = mock.method(process.stdout, 'write', (chunk: any) => {
    writes.push(chunk.length);
    return true;
  });
  let writesWhenDone = 0;
  try {
    println(
      (function* () {
        for (let i = 0; i < 100_000; i++) yield i;
        writesWhenDone = writes.length;
      })(),
    );
  } finally {
    write.mock.restore();
  }
  assert.ok(writesWhenDone >= 7, 'written before the sequence ended');
  assert.equal(writes.length, writesWhenDone + 1, 'the rest in one write');
  for (const length of writes.slice(0, -1)) {
    assert.ok(length >= 2 ** 16, 'a full buffer each time');
    assert.ok(length < 2 ** 16 + 10, 'and not much more');
  }
});

test('println: a throwing sequence loses only what was not yet flushed', () => {
  const done = run(
    `println((function* () { yield 1; throw new URIError('mine'); })())`,
  );
  assert.notEqual(done.status, 0);
  assert.match(done.stderr, /URIError: mine/);
});

// a number, in print and println --------------------------------------------------

// "A floating-point element reads back": the shortest decimal text that reads
// back as the same value, with no exponent. String(1e21) is "1e+21" and
// String(1e-7) is "1e-7"; and join wrote -0 as "0", which is another value.

const LARGEST = `17976931348623157${'0'.repeat(292)}`;
const SMALLEST = `0.${'0'.repeat(323)}5`;

test('print: a number is written with no exponent', () => {
  assert.equal(
    output('print([1234567, 123456789.125, 0.1, 0.1 + 0.2, 1 / 3, 2, -3])'),
    '1234567 123456789.125 0.1 0.30000000000000004 0.3333333333333333 2 -3\n',
  );
  assert.equal(
    output('print([1e21, 1e-7, 1e22, 1.2e-10, -2.5e21], ", ")'),
    '1000000000000000000000, 0.0000001, 10000000000000000000000, 0.00000000012, -2500000000000000000000\n',
  );
  assert.equal(output('print([Number.MIN_VALUE])'), `${SMALLEST}\n`);
});

test('println: a number is written with no exponent', () => {
  assert.equal(
    output('println([1234567, 0.1 + 0.2, 1e21, 1e-7, -2.5e21, 2])'),
    '1234567\n0.30000000000000004\n1000000000000000000000\n0.0000001\n-2500000000000000000000\n2\n',
  );
  assert.equal(output('println([Number.MIN_VALUE])'), `${SMALLEST}\n`);
});

test('print and println: past 2^53 a number is padded with zeros', () => {
  // The digits that tell the value from its neighbours, then zeros: what Rust
  // and Go write. C and C++ write the value's own digits there.
  const padded = ['100000000000000000000000', '123456789012345680000', LARGEST];
  const values = '[1e23, 123456789012345680000, Number.MAX_VALUE]';
  assert.equal(output(`print(${values})`), `${padded.join(' ')}\n`);
  assert.equal(output(`println(${values})`), `${padded.join('\n')}\n`);
});

test('print and println: negative zero, NaN and the infinities', () => {
  const values = '[-0, 0, NaN, Infinity, -Infinity]';
  assert.equal(output(`print(${values})`), '-0 0 NaN Infinity -Infinity\n');
  assert.equal(
    output(`println(${values})`),
    '-0\n0\nNaN\nInfinity\n-Infinity\n',
  );
});

test('print and println: a typed array of numbers', () => {
  assert.equal(
    output('print(new Float64Array([1e21, -0, 1.5]), ",")'),
    '1000000000000000000000,-0,1.5\n',
  );
  assert.equal(
    output('println(new Float32Array([0.5, 2 ** 70]))'),
    '0.5\n1180591620717411300000\n',
  );
});

test('print and println: only an element that is a number is respelled', () => {
  // A string, a BigInt and what join or util.format make of an array.
  assert.equal(
    output('print(["1e21", 10n ** 21n, [1e21], null])'),
    '1e21 1000000000000000000000 1e+21 \n',
  );
  assert.equal(
    output('println(["1e21", 10n ** 21n, [1e21]])'),
    '1e21\n1000000000000000000000n\n[ 1e+21 ]\n',
  );
});

test('print and println: every number reads back, with no exponent', () => {
  // Every power of two first: there the gap below is half the gap above.
  const n = 20_000;
  const values = new Float64Array(n);
  const bits = new BigUint64Array(values.buffer);
  let state = 20261205n;
  for (let i = 0; i < n; i++) {
    do {
      state ^= (state << 13n) & 0xffff_ffff_ffff_ffffn;
      state ^= state >> 7n;
      state ^= (state << 17n) & 0xffff_ffff_ffff_ffffn;
      bits[i] = state;
      if (i < 2098) values[i] = 2 ** (i - 1074);
    } while (!Number.isFinite(values[i]));
  }
  const stdin = Array.from(bits, (b) => `0x${b.toString(16)}`).join(' ');
  const program = (call: string) =>
    `const bits = new BigUint64Array(read(${n}, BigInt));
     const values = new Float64Array(bits.buffer);
     ${call}`;

  const lines = output(program('println(values)'), stdin).split('\n');
  assert.equal(lines.pop(), '');
  const joined = output(program('print(values)'), stdin);
  assert.equal(joined, `${lines.join(' ')}\n`);
  assert.equal(lines.length, n);
  for (let i = 0; i < n; i++) {
    assert.match(lines[i], /^-?[0-9]+(\.[0-9]+)?$/);
    assert.ok(Object.is(Number(lines[i]), values[i]), lines[i]);
  }
});

// The two together --------------------------------------------------------------

test('a program reading and printing, in the order written', () => {
  assert.equal(
    output(
      `const n = read(Number);
       const a = read(n, Number);
       print(sort(a));
       println(a.map((v) => v * 2));`,
      '3\n3 1 2\n',
    ),
    '1 2 3\n2\n4\n6\n',
  );
});
