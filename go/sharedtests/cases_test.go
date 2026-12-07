// Package sharedtests runs the shared case files of tests/shared/cases against
// the real functions; the format is in tests/shared/model.py.
package sharedtests

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"reflect"
	"slices"
	"strconv"
	"strings"
	"testing"
)

type row struct {
	fields []string
}

func (r row) field(i int) string { return r.fields[3+i] }

func split(field string) []string {
	inner := field[1 : len(field)-1]
	if inner == "" {
		return nil
	}
	return strings.Split(inner, ",")
}

func mustInt(s string) int {
	n, err := strconv.Atoi(s)
	if err != nil {
		panic(err)
	}
	return n
}

func number(s string) float64 {
	switch s {
	case "nan":
		return math.NaN()
	case "inf":
		return math.Inf(1)
	case "-inf":
		return math.Inf(-1)
	}
	f, err := strconv.ParseFloat(s, 64)
	if err != nil {
		panic(err)
	}
	return f
}

func (r row) integer(i int) int   { return mustInt(r.field(i)) }
func (r row) float(i int) float64 { return number(r.field(i)) }

func (r row) ints(i int) []int {
	out := []int{}
	for _, part := range split(r.field(i)) {
		out = append(out, mustInt(part))
	}
	return out
}

func (r row) floats(i int) []float64 {
	out := []float64{}
	for _, part := range split(r.field(i)) {
		out = append(out, number(part))
	}
	return out
}

func unescape(s string) string {
	var out strings.Builder
	for i := 0; i < len(s); i++ {
		if s[i] == '%' {
			b, _ := strconv.ParseUint(s[i+1:i+3], 16, 8)
			out.WriteByte(byte(b))
			i += 2
		} else {
			out.WriteByte(s[i])
		}
	}
	return out.String()
}

func unquote(field string) string { return unescape(field[1 : len(field)-1]) }

func (r row) str(i int) string { return unquote(r.field(i)) }

func (r row) strs(i int) []string {
	out := []string{}
	for _, part := range split(r.field(i)) {
		out = append(out, unquote(part))
	}
	return out
}

func (r row) nints(i int) []*int {
	out := []*int{}
	for _, part := range split(r.field(i)) {
		if part == "null" {
			out = append(out, nil)
		} else {
			n := mustInt(part)
			out = append(out, &n)
		}
	}
	return out
}

func even(x int) bool    { return x%2 == 0 }
func plus1(x int) int    { return x + 1 }
func same(a, b int) bool { return a%2 == b%2 }

func key3(x int) int {
	if x < 0 {
		x = -x
	}
	return x % 3
}

func mapOf(keys, values []int) map[int]int {
	m := map[int]int{}
	for i, k := range keys {
		m[k] = values[i]
	}
	return m
}

func setOf(values []int) map[int]struct{} {
	s := map[int]struct{}{}
	for _, v := range values {
		s[v] = struct{}{}
	}
	return s
}

func sortedKeys[K int](m map[K]struct{}) []K {
	keys := make([]K, 0, len(m))
	for k := range m {
		keys = append(keys, k)
	}
	slices.Sort(keys)
	return keys
}

func escape(s string) string {
	var out strings.Builder
	out.WriteByte('"')
	for i := 0; i < len(s); i++ {
		c := s[i]
		if strings.IndexByte("%\",[]{}:", c) >= 0 || c < 0x20 || c == 0x7F {
			fmt.Fprintf(&out, "%%%02X", c)
		} else {
			out.WriteByte(c)
		}
	}
	out.WriteByte('"')
	return out.String()
}

func render(v any) string {
	if v == nil {
		return "null"
	}
	value := reflect.ValueOf(v)
	switch value.Kind() {
	case reflect.Bool:
		return strconv.FormatBool(value.Bool())
	case reflect.Int, reflect.Int8, reflect.Int16, reflect.Int32, reflect.Int64:
		return strconv.FormatInt(value.Int(), 10)
	case reflect.Uint, reflect.Uint8, reflect.Uint16, reflect.Uint32, reflect.Uint64:
		return strconv.FormatUint(value.Uint(), 10)
	case reflect.Float32, reflect.Float64:
		return "~" + strconv.FormatFloat(value.Float(), 'g', -1, 64)
	case reflect.String:
		return escape(value.String())
	case reflect.Pointer:
		if value.IsNil() {
			return "null"
		}
		return render(value.Elem().Interface())
	case reflect.Slice, reflect.Array:
		parts := make([]string, value.Len())
		for i := range parts {
			parts[i] = render(value.Index(i).Interface())
		}
		return "[" + strings.Join(parts, ",") + "]"
	case reflect.Map:
		keys := value.MapKeys()
		slices.SortFunc(keys, func(a, b reflect.Value) int { return int(a.Int() - b.Int()) })
		parts := make([]string, len(keys))
		for i, k := range keys {
			parts[i] = render(k.Interface()) + ":" + render(value.MapIndex(k).Interface())
		}
		return "{" + strings.Join(parts, ",") + "}"
	}
	panic(fmt.Sprintf("no canonical text for %T", v))
}

func tokens(s string) []string {
	return strings.FieldsFunc(strings.TrimPrefix(s, "~"), func(r rune) bool { return r == '[' || r == ']' || r == ',' })
}

func equalNumbers(a, b string) bool {
	x, y := number(a), number(b)
	if math.IsNaN(x) || math.IsNaN(y) {
		return math.IsNaN(x) && math.IsNaN(y)
	}
	return x == y && math.Signbit(x) == math.Signbit(y)
}

func matches(actual, expected string) bool {
	if !strings.Contains(actual, "~") && !strings.Contains(expected, "~") {
		return actual == expected
	}
	a, b := tokens(actual), tokens(expected)
	return slices.EqualFunc(a, b, equalNumbers)
}

func casesDir() string {
	dir, _ := os.Getwd()
	for {
		candidate := filepath.Join(dir, "tests", "shared", "cases")
		if info, err := os.Stat(candidate); err == nil && info.IsDir() {
			return candidate
		}
		parent := filepath.Dir(dir)
		if parent == dir {
			panic("tests/shared/cases not found")
		}
		dir = parent
	}
}

func call(fn func(row) string, r row, expected string) (actual string) {
	defer func() {
		if failure := recover(); failure != nil {
			if expected == "!" {
				actual = "!"
			} else {
				actual = fmt.Sprintf("! panic: %v", failure)
			}
		}
	}()
	return fn(r)
}

func runCases(t *testing.T, name string, fn func(row) string) {
	t.Helper()
	content, err := os.ReadFile(filepath.Join(casesDir(), name+".txt"))
	if err != nil {
		t.Fatal(err)
	}
	for _, line := range strings.SplitAfter(string(content), "\n") {
		line = strings.TrimSuffix(line, "\n")
		if line == "" || line[0] == '#' {
			continue
		}
		fields := strings.Split(line, "\t")
		if fields[1] != "*" && !slices.Contains(strings.Split(fields[1], ","), "go") {
			continue
		}
		expected := fields[len(fields)-1]
		if actual := call(fn, row{fields}, expected); !matches(actual, expected) {
			t.Errorf("case %s concern %q: expected %s, got %s", fields[0], fields[2], expected, actual)
		}
	}
}
