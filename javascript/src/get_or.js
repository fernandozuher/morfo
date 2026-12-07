/**
 * Returns the value `map` holds for `key`, or `fallback` when it holds
 * none.
 *
 * The reflex `map.get(key) ?? fallback` is wrong for a key stored with
 * the value `null` or `undefined`: it hands back the fallback for a key
 * that is present, which is a bug that shows up only once the data has
 * one such entry. `||` is worse again, replacing a stored 0, '' or
 * false. getOr() distinguishes absent from falsy, and returns anything
 * the map actually holds.
 *
 * One probe in every case but the one that needs a second — a stored
 * `undefined`, told from a missing key by a has() — where the
 * has()-then-get() spelling pays for two lookups always. The map is
 * never modified: this is not setdefault.
 *
 *   const seen = getOr(counts, word, 0);
 *
 * See docs/modules/collections.md.
 */
export function getOr(map, key, fallback) {
  const value = map.get(key);
  if (value === undefined && !map.has(key)) {
    return fallback;
  }
  return value;
}
