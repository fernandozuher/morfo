package morfostrings

import "testing"

func TestWithCharAt(t *testing.T) {
	tests := []struct {
		name string
		s    string
		i    int
		c    rune
		want string
	}{
		{"the first character", "abc", 0, 'x', "xbc"},
		{"the middle character", "abc", 1, 'x', "axc"},
		{"the last character", "abc", 2, 'x', "abx"},
		{"a one-character string", "a", 0, 'x', "x"},
		{"replacing with the same character", "abc", 1, 'b', "abc"},
		{"a multi-byte rune after the index", "aé", 0, 'x', "xé"},
		{"a multi-byte rune before the index", "éab", 1, 'x', "éxb"},
		{"a multi-byte rune at the index", "aéb", 1, 'x', "axb"},
		{"replacing with a multi-byte rune", "abc", 1, 'é', "aéc"},
		{"an astral plane rune at the index", "a🙂b", 1, 'x', "axb"},
		{"an astral plane rune before the index", "🙂ab", 2, 'x', "🙂ax"},
		{"replacing with an astral plane rune", "abc", 0, '🙂', "🙂bc"},
		{"a combining mark counts as its own rune", "éx", 2, 'y', "éy"},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			original := tt.s
			if got := WithCharAt(tt.s, tt.i, tt.c); got != tt.want {
				t.Errorf("WithCharAt(%q, %d, %q) = %q, want %q", tt.s, tt.i, tt.c, got, tt.want)
			}
			if tt.s != original {
				t.Errorf("WithCharAt modified its input: %q", tt.s)
			}
		})
	}
}

// The index is a rune index, which is the whole reason the function
// exists: the byte-indexing fold would corrupt this string.
func TestWithCharAtIndexesRunesNotBytes(t *testing.T) {
	const s = "héllo" // six bytes, five runes
	if got := WithCharAt(s, 4, 'O'); got != "héllO" {
		t.Errorf("WithCharAt(%q, 4, 'O') = %q, want %q", s, got, "héllO")
	}
	if got := WithCharAt(s, 1, 'e'); got != "hello" {
		t.Errorf("WithCharAt(%q, 1, 'e') = %q, want %q", s, got, "hello")
	}
}

func TestWithCharAtOutOfRangePanics(t *testing.T) {
	tests := []struct {
		name string
		s    string
		i    int
	}{
		{"past the end", "abc", 3},
		{"far past the end", "abc", 99},
		{"past the end in runes, inside it in bytes", "é", 1},
		{"the empty string", "", 0},
		{"a negative index is never counted from the end", "abc", -1},
		{"a negative index past the length", "abc", -4},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Errorf("WithCharAt(%q, %d, 'x') did not panic", tt.s, tt.i)
				}
			}()
			WithCharAt(tt.s, tt.i, 'x')
		})
	}
}
