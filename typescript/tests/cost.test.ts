// The `cost` Concern rows of docs/modules/*.md that apply to JavaScript, counted:
// comparisons, key and predicate calls, reads, writes, draws and what the heap
// keeps, at n and at 2n. Nothing here reads a clock.
import test, { mock } from 'node:test';
import assert from 'node:assert/strict';
import {
  binarySearch,
  choice,
  chunk,
  chunkBy,
  combinations,
  count,
  countIf,
  countSubstring,
  dropWhile,
  gcd,
  getOr,
  isSorted,
  largest,
  lcm,
  lowerBound,
  max,
  maxBy,
  merge,
  min,
  minBy,
  minMax,
  modPow,
  nextPermutation,
  nthElement,
  partition,
  permutations,
  prevPermutation,
  randomInt,
  reduceMany,
  rotate,
  sample,
  search,
  shuffle,
  smallest,
  splitN,
  sum,
  takeWhile,
  transform,
  uniqueBy,
  upperBound,
  windows,
  zipLongest,
} from '../src/index.ts';
import {
  adversary,
  counted,
  heapGrowthWhileReading,
  seeded,
  Source,
  tracked,
  untyped,
} from './support.ts';

const SIZES = [1024, 2048];
// What a sequence holding on to its elements would add between two checkpoints.
const KEPT = 4_000_000;
const BULKY = 60_000;
const NUMBERS = 3_000_000;
const bulky = (i: any) => new Array(64).fill(i);
const number = (i: any) => i;

const shuffled = (n: any, seed: any) => {
  const next = seeded(seed);
  const values = Array.from({ length: n }, (_, i) => i);
  for (let i = n - 1; i > 0; i--) {
    const j = Math.floor(next() * (i + 1));
    [values[i], values[j]] = [values[j], values[i]];
  }
  return values;
};

const bitLength = (n: any) => n.toString(2).length;

// The heap ----------------------------------------------------------------------

test('the heap check can see a sequence being kept', () => {
  const kept = heapGrowthWhileReading(BULKY, bulky, (s) => [...s]);
  assert.ok(kept > KEPT, `grew ${kept}`);
});

for (const [name, consume] of Object.entries({
  count: (s: any) => count(s, 'x'),
  countIf: (s: any) => countIf(s, () => true),
  reduceMany: (s: any) =>
    reduceMany(
      s,
      (a) => a + 1,
      0,
      (a) => a,
      0,
    ),
  isSorted: (s: any) => isSorted(s, () => -1),
  takeWhile: (s: any) => {
    for (const _ of takeWhile(s, () => true));
  },
  dropWhile: (s: any) => {
    for (const _ of dropWhile(s, () => true));
  },
  chunkBy: (s: any) => {
    for (const _ of chunkBy(s, () => false));
  },
  maxBy: (s: any) => maxBy(s, () => 1),
  minBy: (s: any) => minBy(s, () => 1),
})) {
  test(`${name}: extra space does not grow with the input`, () => {
    const grew = heapGrowthWhileReading(BULKY, bulky, untyped(consume));
    assert.ok(grew < KEPT, `grew ${grew}`);
  });
}

for (const [name, consume] of Object.entries({
  max: (s: any) => max(s),
  min: (s: any) => min(s),
  minMax: (s: any) => minMax(s),
  // Whole numbers: the plain-addition path of sum.
  sum: (s: any) => sum(s),
  gcd: (s: any) => gcd(s),
  lcm: (s: any) => lcm(s),
})) {
  test(`${name}: extra space does not grow with the input`, () => {
    const make =
      name === 'gcd' ? (i: any) => 2 * i : name === 'lcm' ? () => 1 : number;
    const grew = heapGrowthWhileReading(NUMBERS, make, consume);
    assert.ok(grew < KEPT, `grew ${grew}`);
  });
}

// collections.md ----------------------------------------------------------------

test('count and countIf: one read per element, one predicate call per element', () => {
  for (const n of SIZES) {
    const items = Array.from({ length: n }, (_, i) => i);
    const a = new Source(items);
    count(a, 0);
    assert.equal(a.nexts, n + 1);
    let calls = 0;
    countIf(items, () => {
      calls++;
      return true;
    });
    assert.equal(calls, n);
  }
});

test('reduceMany: n * k operation calls, one traversal', () => {
  for (const n of SIZES) {
    for (const k of [1, 3, 8]) {
      let calls = 0;
      const op = (a: any) => {
        calls++;
        return a;
      };
      const folds = Array.from({ length: k }, () => [op, 0]).flat();
      const source = new Source(Array.from({ length: n }, (_, i) => i));
      untyped(reduceMany)(source, ...folds);
      assert.equal(calls, n * k);
      assert.equal(source.iterators, 1);
    }
  }
});

test('isSorted: n - 1 comparisons on sorted input, stopping at the first fault', () => {
  for (const n of SIZES) {
    const { values, tally } = counted(Array.from({ length: n }, (_, i) => i));
    isSorted(values);
    assert.equal(tally.comparisons(), n - 1);
  }
  const { values, tally } = counted([2, 1, 5, 6, 7]);
  isSorted(values);
  assert.equal(tally.comparisons(), 1);
});

test('transform: n calls, n reads and n writes', () => {
  for (const n of SIZES) {
    const { values, tally } = tracked(new Array(n).fill(1));
    let calls = 0;
    transform(values, (v) => {
      calls++;
      return v;
    });
    assert.equal(calls, n);
    assert.equal(tally.reads, n);
    assert.equal(tally.writes, n);
  }
});

test('partition: n predicate calls', () => {
  for (const n of SIZES) {
    let calls = 0;
    partition(new Array(n).fill(1), () => {
      calls++;
      return false;
    });
    assert.equal(calls, n);
  }
});

test('takeWhile and dropWhile: k + 1 predicate calls for a prefix of k', () => {
  for (const n of SIZES) {
    const k = n >> 1;
    const items = Array.from({ length: n }, (_, i) => i);
    let taken = 0;
    [
      ...takeWhile(items, (v) => {
        taken++;
        return v < k;
      }),
    ];
    assert.equal(taken, k + 1);
    let dropped = 0;
    [
      ...dropWhile(items, (v) => {
        dropped++;
        return v < k;
      }),
    ];
    assert.equal(dropped, k + 1);
  }
});

test('rotate: O(n) moves, and no more when k is out of range', () => {
  const writes: Record<number, number> = {};
  for (const n of SIZES) {
    const { values, tally } = tracked(Array.from({ length: n }, (_, i) => i));
    rotate(values, n + 77);
    assert.ok(tally.writes <= 2 * n + 2, String(tally.writes));
    writes[n] = tally.writes;
  }
  assert.ok(writes[2048] < writes[1024] * 2.6);
});

test('rotate: a whole-turn k writes nothing', () => {
  const { values, tally } = tracked([1, 2, 3]);
  rotate(values, 6);
  assert.equal(tally.writes, 0);
});

test('chunk and windows: read the input once per slice, n elements per item', () => {
  for (const n of SIZES) {
    const size = 8;
    const blocks = tracked(new Array(n).fill(0));
    [...chunk(blocks.values, size)];
    assert.equal(blocks.tally.reads, n);
    const slides = tracked(new Array(n).fill(0));
    [...windows(slides.values, size)];
    assert.equal(slides.tally.reads, (n - size + 1) * size);
  }
});

test('uniqueBy: n key calls and at most n writes', () => {
  for (const n of SIZES) {
    const { values, tally } = tracked(Array.from({ length: n }, (_, i) => i));
    let calls = 0;
    uniqueBy(values, (v) => {
      calls++;
      return v;
    });
    assert.equal(calls, n);
    assert.ok(tally.writes <= n);
  }
});

test('shuffle: n - 1 swaps and n - 1 draws', () => {
  for (const n of SIZES) {
    const { values, tally } = tracked(new Array(n).fill(0));
    const random = mock.method(Math, 'random');
    shuffle(values);
    assert.equal(random.mock.callCount(), n - 1);
    random.mock.restore();
    assert.equal(tally.writes, 2 * (n - 1));
  }
});

test('sample: k draws and k reads, whatever the length', () => {
  for (const k of [1, 10, 100]) {
    let reads = 0;
    const enormous = new Proxy(
      {},
      {
        get(_, key) {
          if (key === 'length') return Number.MAX_SAFE_INTEGER;
          reads++;
          return 0;
        },
      },
    );
    const random = mock.method(Math, 'random');
    assert.equal(untyped(sample)(enormous, k).length, k);
    assert.equal(random.mock.callCount(), k);
    random.mock.restore();
    assert.equal(reads, k);
  }
});

class ProbingMap<K, V> extends Map<K, V> {
  probes = 0;

  override get(key: K) {
    this.probes++;
    return super.get(key);
  }

  override has(key: K) {
    this.probes++;
    return super.has(key);
  }
}

test('getOr: one probe for a stored value, a second only for what get cannot tell apart', () => {
  const map = new ProbingMap<string, number | null | undefined>([
    ['a', 1],
    ['zero', 0],
    ['none', null],
    ['undefined', undefined],
  ]);
  for (const [key, expected] of [
    ['a', 1],
    ['zero', 1],
    ['none', 1],
    ['undefined', 2],
  ] as const) {
    map.probes = 0;
    getOr(map, key, untyped(0));
    assert.equal(map.probes, expected, key);
  }
  map.probes = 0;
  getOr(map, 'missing', untyped(0));
  assert.ok(map.probes <= 2);
});

test('nthElement: O(n) comparisons on random input', () => {
  const totals: Record<number, number> = {};
  for (const n of SIZES) {
    let worst = 0;
    for (let seed = 1; seed <= 20; seed++) {
      const { values, tally } = counted(shuffled(n, seed * 1707));
      nthElement(values, n >> 1);
      worst = Math.max(worst, tally.comparisons());
    }
    totals[n] = worst;
    assert.ok(worst <= 8 * n, String(worst));
  }
  assert.ok(totals[2048] < totals[1024] * 2.8);
});

test('nthElement: a sorted, a reversed and a constant array cost no more', () => {
  const n = 4096;
  for (const items of [
    Array.from({ length: n }, (_, i) => i),
    Array.from({ length: n }, (_, i) => n - i),
    new Array(n).fill(1),
  ]) {
    const { values, tally } = counted(items);
    nthElement(values, n >> 1);
    assert.ok(tally.comparisons() <= 4 * n, String(tally.comparisons()));
  }
});

test('nthElement: O(n log n) at worst, against an adversary', () => {
  const totals: Record<number, number> = {};
  for (const n of [2048, 4096]) {
    const { elements, state } = adversary(n);
    const k = n >> 1;
    const got = nthElement(elements, k);
    totals[n] = state.comparisons;
    assert.ok(
      state.comparisons <= 8 * n * Math.log2(n),
      String(state.comparisons),
    );
    // Far above the average case: the adversary is doing its job.
    assert.ok(state.comparisons > 2 * n, String(state.comparisons));
    // The answer is right for the order the adversary settled on.
    const ranked = [...state.value].sort((a, b) => a - b);
    assert.equal(state.value[got.index], ranked[k]);
  }
  // A quadratic would quadruple; n log n grows just over twice.
  assert.ok(totals[4096] / totals[2048] < 2.6, JSON.stringify(totals));
});

test('merge: at most n + m - 1 comparisons', () => {
  for (const n of SIZES) {
    const a = counted(Array.from({ length: n }, (_, i) => 2 * i));
    const b = counted(Array.from({ length: n }, (_, i) => 2 * i + 1));
    const tally = {
      total: () => a.tally.valueOf + b.tally.valueOf,
    };
    merge(a.values, b.values);
    assert.ok(tally.total() / 2 <= 2 * n - 1, String(tally.total()));
  }
});

test('smallest and largest: O(n + k log k) comparisons', () => {
  const k = 16;
  for (const f of [smallest, largest]) {
    const totals: Record<number, number> = {};
    for (const n of [4096, 8192]) {
      const { values, tally } = counted(shuffled(n, 99));
      f(values, k);
      const comparisons = tally.comparisons();
      totals[n] = comparisons;
      assert.ok(
        comparisons <= 8 * n + 4 * k * Math.log2(k),
        String(comparisons),
      );
    }
    assert.ok(totals[8192] / totals[4096] < 2.8);
  }
});

test('chunkBy: n - 1 predicate calls', () => {
  for (const n of SIZES) {
    let calls = 0;
    [
      ...chunkBy(new Array(n).fill(0), () => {
        calls++;
        return calls % 3 === 0;
      }),
    ];
    assert.equal(calls, n - 1);
  }
});

test('zipLongest: reads each source once and no further than its end', () => {
  for (const n of SIZES) {
    const a = new Source(new Array(n).fill(0));
    const b = new Source(new Array(n >> 1).fill(0));
    assert.equal(zipLongest(a, b, 0).length, n);
    assert.equal(a.nexts, n + 1);
    assert.equal(b.nexts, (n >> 1) + 1);
  }
});

test('choice: one draw and one read, whatever the length', () => {
  for (const n of SIZES) {
    const { values, tally } = tracked(new Array(n).fill(0));
    const random = mock.method(Math, 'random');
    choice(values);
    assert.equal(random.mock.callCount(), 1);
    random.mock.restore();
    assert.equal(tally.reads, 1);
  }
});

// math.md -----------------------------------------------------------------------

test('max and min: one read per element', () => {
  for (const n of SIZES) {
    for (const f of [max, min]) {
      const source = new Source(new Array(n).fill(1));
      f(source);
      assert.equal(source.nexts, n + 1);
    }
  }
});

test('maxBy and minBy: one key per element, n - 1 comparisons of keys', () => {
  for (const n of SIZES) {
    for (const f of [maxBy, minBy]) {
      let calls = 0;
      const { values, tally } = counted(new Array(n).fill(1));
      f(values, (v) => {
        calls++;
        return v;
      });
      assert.equal(calls, n);
      assert.equal(tally.comparisons(), n - 1);
    }
  }
});

test('minMax: at most two comparisons per element after the first', () => {
  for (const n of SIZES) {
    const { values, tally } = counted(
      Array.from({ length: n }, (_, i) => n - i),
    );
    minMax(values);
    assert.ok(tally.comparisons() <= 2 * (n - 1), String(tally.comparisons()));
  }
});

test('randomInt: fewer than two draws on average, however bad the range', () => {
  const generator = seeded(3030);
  for (const range of [1, 3, 2 ** 31 + 1, 2 ** 32 - 1, 2 ** 40, 2 ** 52 + 1]) {
    const random = mock.method(Math, 'random', generator);
    const rounds = 20_000;
    for (let i = 0; i < rounds; i++) randomInt(range);
    const draws = random.mock.callCount();
    random.mock.restore();
    // A range past 2^32 spends two calls of Math.random on one 53-bit draw.
    const calls = range > 2 ** 32 ? 2 : 1;
    assert.ok(draws / rounds <= 2.1 * calls, `${range}: ${draws / rounds}`);
  }
});

test('modPow: one halving of the exponent per bit, for a number', () => {
  for (const exp of [0, 1, 5, 1000, 2 ** 31, Number.MAX_SAFE_INTEGER]) {
    const floor = mock.method(Math, 'floor');
    modPow(3, exp, 1000);
    const halvings = floor.mock.callCount();
    floor.mock.restore();
    assert.equal(halvings, exp === 0 ? 0 : bitLength(exp));
  }
});

// search.md ---------------------------------------------------------------------

test('lowerBound and upperBound: at most ceil(log2(n + 1)) reads', () => {
  for (const f of [lowerBound, upperBound]) {
    for (const n of [1, 7, 8, 1024, 2048, 1 << 20]) {
      for (const x of [-1, n >> 1, n]) {
        const { values, tally } = tracked(
          Array.from({ length: n }, (_, i) => i),
        );
        f(values, x);
        assert.ok(tally.reads <= Math.ceil(Math.log2(n + 1)), `${n} ${x}`);
      }
    }
  }
});

test('lowerBound and upperBound: one comparison per step', () => {
  for (const f of [lowerBound, upperBound]) {
    const items = counted(Array.from({ length: 1024 }, (_, i) => i));
    const x = counted([512]);
    const { values, tally } = tracked(items.values);
    f(values, x.values[0]);
    assert.equal(x.tally.valueOf, tally.reads);
  }
});

test('binarySearch: the log n reads of lowerBound and one more', () => {
  for (const n of [1, 1024, 2048]) {
    const { values, tally } = tracked(Array.from({ length: n }, (_, i) => i));
    binarySearch(values, n >> 1);
    assert.ok(tally.reads <= Math.ceil(Math.log2(n + 1)) + 1);
  }
});

test('search: O(n * m) comparisons at worst', () => {
  const totals: Record<number, number> = {};
  for (const n of SIZES) {
    const m = 16;
    const { values, tally } = tracked(new Array(n).fill(0));
    const sub = tracked([...new Array(m - 1).fill(0), 1]);
    assert.equal(search(values, sub.values), -1);
    totals[n] = tally.reads;
    assert.ok(tally.reads <= (n - m + 1) * m, String(tally.reads));
  }
  assert.ok(totals[2048] < totals[1024] * 2.6);
});

test('search: stops at the first mismatch of each attempt', () => {
  const { values, tally } = tracked([1, 1, 1, 1]);
  search(values, [2, 2]);
  assert.equal(tally.reads, 3);
});

// strings.md --------------------------------------------------------------------

test('countSubstring: one search per occurrence and one more', () => {
  let searches = 0;
  const text = {
    indexOf(sub: any, from = 0) {
      searches++;
      return 'aXbXc'.indexOf(sub, from);
    },
  };
  assert.equal(untyped(countSubstring)(text, 'X'), 2);
  assert.equal(searches, 3);
});

test('splitN: stops searching after n - 1 separators', () => {
  let searches = 0;
  const content = 'a,'.repeat(1000);
  const text = {
    indexOf(sub: any, from: any) {
      searches++;
      return content.indexOf(sub, from);
    },
    slice: (from: any, to: any) => content.slice(from, to),
  };
  assert.equal(untyped(splitN)(text, ',', 3).length, 3);
  assert.equal(searches, 2);
});

// combinatorics.md --------------------------------------------------------------

test('combinations and permutations: r reads of the input per item', () => {
  for (const r of [1, 4, 8]) {
    const items = new Array(256).fill(0);
    const a = tracked(items);
    const steps = combinations(a.values, r);
    steps.next();
    assert.equal(a.tally.reads, r);
    for (let i = 0; i < 100; i++) steps.next();
    assert.equal(a.tally.reads, 101 * r);
    steps.return(undefined);

    const b = tracked(items);
    const orders = permutations(b.values, r);
    orders.next();
    assert.equal(b.tally.reads, r);
    for (let i = 0; i < 100; i++) orders.next();
    assert.equal(b.tally.reads, 101 * r);
    orders.return(undefined);
  }
});

test('combinations: live space is O(r), selections dropped as they are read', () => {
  const values = new Array(2048).fill(0);
  const grew = heapGrowthWhileReading(
    200_000,
    (i) => i,
    (source) => {
      const steps = combinations(values, 8);
      for (const _ of source) steps.next();
    },
  );
  assert.ok(grew < KEPT, `grew ${grew}`);
});

for (const [name, step, setup] of [
  ['nextPermutation', nextPermutation, (a: number[]) => a],
  ['prevPermutation', prevPermutation, (a: number[]) => a.reverse()],
] as const) {
  test(`${name}: amortized O(1) swaps across every arrangement, no write past n + 2 in one call`, () => {
    const n = 8;
    const { values, tally } = tracked(
      setup(Array.from({ length: n }, (_, i) => i)),
    );
    let calls = 0;
    let worst = 0;
    let previous = 0;
    let more = true;
    while (more) {
      more = step(values);
      calls++;
      worst = Math.max(worst, tally.writes - previous);
      previous = tally.writes;
    }
    assert.equal(calls, 40320);
    assert.ok(tally.writes / calls < 4, String(tally.writes / calls));
    assert.ok(worst <= n + 2, String(worst));
  });
}
