/**
 * Applies `f` to every element of `values` in place, front to back, and
 * returns the same array.
 *
 * The in-place sibling of map(), which returns a new array: this is the
 * index loop `for (let i = 0; i < values.length; i++) values[i] =
 * f(values[i])` that TypeScript makes the caller write, for an operation
 * Java, Ruby and Python all have under a name. The reflex is
 * `values = values.map(f)`, which allocates a second array and leaves
 * every other reference to the first one stale.
 *
 * The element type is unchanged — this is not map(), which may change
 * it. Empty input comes back unchanged.
 *
 *   transform(prices, (p) => p * 2);
 *
 * See docs/modules/collections.md.
 */
export function transform<T>(values: T[], f: (value: T) => T): T[] {
  for (let i = 0; i < values.length; i++) {
    values[i] = f(values[i]);
  }
  return values;
}
