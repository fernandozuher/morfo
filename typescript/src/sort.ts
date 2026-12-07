/**
 * Sorts `values` in place, ascending by numeric value, and returns it.
 *
 * Exists because Array.prototype.sort() without a comparator sorts
 * *strings* — [2, 10, 1].sort() is [1, 10, 2], silently — so every
 * numeric sort must carry the same (a, b) => a - b ceremony. sort(values)
 * is that call with the comparator built in.
 *
 * The comparator compares with < and > rather than subtracting, so two
 * Infinities of the same sign compare equal instead of producing NaN.
 * A NaN goes after every number, as a typed array's sort puts it: left
 * to < and > alone it equals everything, and the numbers around it stay
 * unsorted.
 *
 *   sort(sticks);
 *   const ordered = sort(read(n, Number));
 *
 * See docs/modules/collections.md.
 */
export function sort(values: number[]): number[] {
  return values.sort(ascending);
}

function ascending(a: number, b: number): number {
  if (a < b) return -1;
  if (a > b) return 1;
  return Number(Number.isNaN(a)) - Number(Number.isNaN(b));
}
