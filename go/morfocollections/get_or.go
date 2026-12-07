package morfocollections

// GetOr returns the value m holds for key, or fallback when it holds
// none. A stored value is always returned, never replaced — GetOr(m, k,
// 7) on a key stored with 0, "" or nil gives that value back — and m is
// never modified, this being no setdefault.
//
// The shape Map.getOrDefault has in Java and dict.get(key, fallback) in
// Python. Go's own answer is the two-line comma-ok dance, which is not
// an expression and so cannot be passed anywhere; this is one probe,
// where a contains followed by a lookup is two hashes.
//
// fallback is an ordinary argument, so the caller evaluates it whether
// or not the key is missing.
//
// Usage:
//
//	seen := morfocollections.GetOr(morfocollections.Counter(arr), 7, 0)
func GetOr[M ~map[K]V, K comparable, V any](m M, key K, fallback V) V {
	if v, ok := m[key]; ok {
		return v
	}
	return fallback
}
