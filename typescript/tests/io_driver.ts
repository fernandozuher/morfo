// Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers.
import { read, readLn, skipInput, skipInputLn } from '../src/index.ts';

const quoted = (s: string): string => {
  let out = '"';
  for (const ch of s) {
    const c = ch.codePointAt(0)!;
    out +=
      '%",[]{}:'.includes(ch) || c < 0x20 || c === 0x7f
        ? '%' + c.toString(16).toUpperCase().padStart(2, '0')
        : ch;
  }
  return out + '"';
};
const list = <T>(values: T[], f: (x: T) => string): string =>
  '[' + values.map(f).join(',') + ']';

function run(op: string): void {
  if (op === 'int' || op === 'long') console.log(read(Number));
  else if (op === 'float') console.log('~' + read(Number));
  else if (op === 'str') console.log(quoted(read(String)));
  else if (op.startsWith('ints:'))
    console.log(list(read(Number(op.slice(5)), Number), String));
  else if (op === 'ln_ints') console.log(list(readLn(Number), String));
  else if (op === 'ln_strs') console.log(list(readLn(String), quoted));
  else if (op === 'skip') skipInput();
  else if (op.startsWith('skip_n:')) skipInput(Number(op.slice(7)));
  else if (op === 'skip_ln') skipInputLn();
}

try {
  process.argv.slice(2).forEach(run);
} catch {
  console.log('!');
}
