/**
 * Applies `f` to every element of `values` in place, and returns
 * `values`.
 *
 * The in-place sibling of map(), which allocates a second array the
 * caller then has to assign back over the first — and which, on a large
 * grid rebuilt every round, is the allocation the profile is made of.
 * The reflex spelling `values = values.map(f)` also silently leaves
 * every other reference to the array holding the old elements.
 *
 * Front to back, so an `f` that reads the array sees the elements it has
 * already written. The element type is not meant to change: this is not
 * map(). Empty input comes back unchanged.
 *
 *   transform(row, (cell) => cell * 2);
 *
 * See docs/modules/collections.md.
 */
export function transform(values, f) {
  for (let i = 0; i < values.length; i++) {
    values[i] = f(values[i]);
  }
  return values;
}
