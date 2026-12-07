// Measures what math.md's `sum` cost row says about speed: about seven times a
// plain loop on a million fractions, and about a plain loop's speed on safe whole
// numbers. A real-time measurement, so it is run by hand and in no suite:
//     node typescript/tests/local/sum_speed.ts
import { sum } from '../../src/index.ts';

const N = 1_000_000;
const fractions = Array.from({ length: N }, () => Math.random());
const whole = Array.from({ length: N }, (_, i) => i);

function plain(values: number[]) {
  let total = 0;
  for (const v of values) total += v;
  return total;
}

function ms(f: (values: number[]) => number, values: number[]) {
  let best = Infinity;
  for (let round = 0; round < 5; round++) {
    const t = performance.now();
    f(values);
    best = Math.min(best, performance.now() - t);
  }
  return best;
}

const line = (name: string, values: number[]) => {
  const a = ms(sum, values);
  const b = ms(plain, values);
  console.log(
    `${name}: sum ${a.toFixed(1)} ms, loop ${b.toFixed(1)} ms, ${(a / b).toFixed(1)}x`,
  );
};
line('fractions', fractions);
line('safe whole numbers', whole);
