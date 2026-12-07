/**
 * Returns the value `map` stores for `key`, or `fallback` when it stores
 * none — in one probe, and correct when the stored value is itself
 * falsy.
 *
 * `map.get(key) ?? fallback` is the reflex and it is wrong: it hands back
 * the fallback for a key stored with the value null or undefined, a bug
 * that only shows up with the data that has one. `map.has(key) ?
 * map.get(key) : fallback` is correct and hashes the key twice. getOr
 * probes once, and reaches for has() only to tell a stored undefined from
 * a missing key.
 *
 * A stored 0, '' or null comes back untouched. The map is never modified
 * — this is not setdefault.
 *
 *   const seen = getOr(lastSeen, user, 0);
 *
 * See docs/modules/collections.md.
 */
export function getOr<K, V>(map: ReadonlyMap<K, V>, key: K, fallback: V): V {
  const value = map.get(key);
  if (value !== undefined) {
    return value;
  }
  return map.has(key) ? (value as V) : fallback;
}
