"""
The operations of the shared table: one entry per function, with its per-port call.

A call template is an expression over a0, a1, ... (the typed arguments; in C,
n0, n1, ... are their lengths), or, when it starts with `stmt:`, a body that
returns the rendered text itself. A port whose function is not listed does not
have that function; the parity tables of docs/modules/*.md decide which.

Several templates for a port are several arms of its overload set, and every
case runs against each. C's arms are named in `c_arms`, and @name in a C
template picks the helper for the arm's element type.
"""

from __future__ import annotations

from model import op

GO_C = "morfocollections"
GO_M = "morfomath"
GO_S = "morfosearch"
GO_K = "morfocombinatorics"
GO_T = "morfosets"
GO_R = "morfostrings"
GO_N = "morfonullish"

INTEGER = ("int", "long", "llong")
NUMERIC = ("int", "long", "llong", "double", "float")
WITH_CHAR = ("int", "long", "llong", "double", "float", "char")

# --- collections --------------------------------------------------------------

op("counter", "collections", "ints", "any", c_arms=WITH_CHAR, doc="counter",
   c="stmt:size_t len; @entry *e = morfo_counter(a0, n0, &len); char *out = @counter_text(e, len); free(e); return out;",
   cpp=["morfo::counter(a0)", "morfo::counter<std::map<int, int>>(a0)"],
   cs="Counter.Of(a0)",
   java="Counter.of(list(a0))",
   go=f"{GO_C}.Counter(a0)",
   rs="morfo::counter(a0.iter().copied())",
   jsts="morfo.counter(a0)")

op("count", "collections", "ints int", "int", c_arms=WITH_CHAR, doc="count and count_if",
   c="morfo_count(a0, n0, a1)",
   go=f"{GO_C}.Count(a0, a1)",
   jsts="morfo.count(a0, a1)")

op("count_if", "collections", "ints", "int", c_arms=WITH_CHAR, doc="count and count_if",
   c="morfo_count_if(a0, n0, @even)",
   go=f"{GO_C}.CountFunc(a0, even)",
   jsts="morfo.countIf(a0, even)",
   py="morfo.count_if(a0, even)")

op("sort", "collections", "ints", "any", c_arms=NUMERIC, doc="sort",
   c="stmt:morfo_sort(a0, n0); return @arr(a0, n0);",
   jsts="morfo.sort(a0)")

op("unique", "collections", "ints", "any", c_arms=NUMERIC, doc="unique",
   c="stmt:size_t m = morfo_unique(a0, n0); return @arr(a0, m);",
   cpp="stmt:morfo::unique(a0); return render(a0);")

op("unique_by", "collections", "ints", "any", c_arms=WITH_CHAR, doc="unique, with a key",
   c="stmt:size_t m = morfo_unique_by(a0, n0, @key3); return @arr(a0, m);",
   java="Sequences.uniqueBy(list(a0), Cases::key3)",
   jsts="morfo.uniqueBy(a0, key3)",
   py="morfo.unique_by(a0, key3)")

op("reduce_many", "collections", "ints", "any", c_arms=("int",), doc="reduce_many",
   c="stmt:int s = 0, m = -1000000; morfo_reduce_many(a0, n0, add_int, &s, maxf_int, &m); return list2(fmt_i(s), fmt_i(m));",
   cpp="stmt:auto [s, m] = morfo::reduce_many(a0, std::plus<>{}, 0, maxf, -1000000); return render(std::vector{s, m});",
   cs="stmt:var (s, m) = a0.AggregateMany((a, x) => a + x, 0, (a, x) => Cases.Max(a, x), -1000000); return Cases.Render(new[] { s, m });",
   java="stmt:var p = ReduceMany.of(java.util.Arrays.stream(a0).boxed(), (Integer a, Integer x) -> a + x, 0, (Integer a, Integer x) -> Math.max(a, x), -1000000); return render(List.of(p.a(), p.b()));",
   go=f"stmt:s, m := {GO_C}.ReduceMany2(slices.Values(a0), func(a, x int) int {{ return a + x }}, 0, func(a, x int) int {{ return max(a, x) }}, -1000000); return render([]int{{s, m}})",
   rs="stmt:let (s, m) = morfo::reduce_many!(a0, |a: i64, x: &i64| a + *x, 0i64, |a: i64, x: &i64| a.max(*x), -1000000i64); render(&vec![s, m])",
   jsts="morfo.reduceMany(a0, (a: number, x: number) => a + x, 0, (a: number, x: number) => Math.max(a, x), -1000000)",
   py="list(morfo.reduce_many(a0, lambda a, x: a + x, 0, lambda a, x: max(a, x), -1000000))",
   rb="Morfo.reduce_many(a0, ->(a, x) { a + x }, 0, ->(a, x) { [a, x].max }, -1000000)")

op("at", "collections", "ints int", "int", c_arms=("int",), doc="at",
   c="morfo_at(a0, n0, a1)",
   cpp="morfo::at(a0, a1)",
   java=["Elements.at(a0, a1)", "Elements.at(list(a0), a1)", "Elements.at(boxed(a0), a1)", "Elements.at(longs(a0), a1)", "Elements.at(doubles(a0), a1)"],
   go=f"{GO_C}.At(a0, a1)",
   rs="*morfo::at(&a0, a1 as isize)")

op("is_sorted", "collections", "ints", "bool", c_arms=WITH_CHAR, doc="is_sorted",
   c="morfo_is_sorted(a0, n0)",
   cs="a0.IsSorted()",
   java=["Sequences.isSorted(a0)", "Sequences.isSorted(boxed(a0))", "Sequences.isSorted(list(a0))", "Sequences.isSorted(longs(a0))", "Sequences.isSorted(doubles(a0))"],
   jsts="morfo.isSorted(a0)")

op("is_sorted_by", "collections", "ints", "bool", c_arms=WITH_CHAR, doc="is_sorted",
   c="morfo_is_sorted_by(a0, n0, @cmp_desc)",
   cs="a0.IsSorted(Cases.CmpDesc)",
   java=["Sequences.isSorted(list(a0), Cases::cmpDesc)", "Sequences.isSorted(boxed(a0), Cases::cmpDesc)"],
   jsts="morfo.isSorted(a0, cmpDesc)")

op("transform", "collections", "ints", "any", c_arms=WITH_CHAR, doc="transform",
   c="stmt:morfo_transform(a0, n0, @plus1); return @arr(a0, n0);",
   cs="stmt:((IList<int>)a0).Transform(x => x + 1); return Cases.Render(a0);",
   go=f"{GO_C}.Transform(a0, plus1)",
   jsts="morfo.transform(a0, (x: number) => x + 1)")

op("partition", "collections", "ints", "any", c_arms=WITH_CHAR, doc="partition",
   c="stmt:size_t k = morfo_partition(a0, n0, @even); return list2(@arr(a0, k), @arr(a0 + k, n0 - k));",
   go=f"stmt:kept, rest := {GO_C}.Partition(a0, even); return render([]any{{kept, rest}})",
   jsts="morfo.partition(a0, even)")

op("take_while", "collections", "ints", "any", c_arms=WITH_CHAR, doc="take_while and drop_while",
   c="stmt:size_t k = morfo_take_while(a0, n0, @even); return @arr(a0, k);",
   go=f"{GO_C}.TakeWhile(a0, even)",
   jsts="[...morfo.takeWhile(a0, even)]")

op("drop_while", "collections", "ints", "any", c_arms=WITH_CHAR, doc="take_while and drop_while",
   c="stmt:size_t k = morfo_drop_while(a0, n0, @even); return @arr(a0 + k, n0 - k);",
   go=f"{GO_C}.DropWhile(a0, even)",
   jsts="[...morfo.dropWhile(a0, even)]")

op("rotate", "collections", "ints int", "any", c_arms=WITH_CHAR, doc="rotate",
   c="stmt:morfo_rotate(a0, n0, a1); return @arr(a0, n0);",
   jsts="morfo.rotate(a0, a1)")

op("chunk", "collections", "ints int", "any", doc="chunk and windows",
   jsts="[...morfo.chunk(a0, a1)]")

op("windows", "collections", "ints int", "any", doc="chunk and windows",
   cs="a0.Windows(a1)",
   go=f"slices.Collect({GO_C}.Windows(a0, a1))",
   jsts="[...morfo.windows(a0, a1)]")

op("shuffle_sorted", "collections", "ints", "any", c_arms=NUMERIC, doc="shuffle and sample",
   c="stmt:morfo_shuffle(a0, n0); morfo_sort(a0, n0); return @arr(a0, n0);",
   jsts="stmt:morfo.shuffle(a0); return render(a0.sort((x: number, y: number) => x - y));")

op("sample_sorted", "collections", "ints int", "any", c_arms=NUMERIC, doc="shuffle and sample",
   c="stmt:@type *out = shared_alloc(sizeof(@type) * (size_t)a1 + 1); morfo_sample(a0, n0, out, (size_t)a1); morfo_sort(out, (size_t)a1); return @arr(out, (size_t)a1);",
   cs="stmt:var s = ((IReadOnlyList<int>)a0).Sample(a1); Array.Sort(s); return Cases.Render(s);",
   java="stmt:var s = new ArrayList<Integer>(Sequences.sample(list(a0), a1)); java.util.Collections.sort(s); return render(s);",
   jsts="stmt:const s = morfo.sample(a0, a1); return render(s.sort((x: number, y: number) => x - y));")

op("get_or", "collections", "ints ints int int", "int", doc="get_or",
   go=f"{GO_C}.GetOr(mapOf(a0, a1), a2, a3)",
   rs="morfo::get_or(&map_of(&a0, &a1), &a2, a3)",
   jsts="morfo.getOr(mapOf(a0, a1), a2, a3)")

op("distinct", "collections", "ints", "any", c_arms=NUMERIC, doc="distinct",
   c="stmt:size_t m = morfo_distinct(a0, n0); return @arr(a0, m);",
   cpp="morfo::distinct(a0)",
   go=f"{GO_C}.Distinct(a0)",
   rs="morfo::distinct(a0.iter().copied())",
   py="morfo.distinct(a0)")

op("group_by", "collections", "ints", "any", doc="group_by",
   cpp=["morfo::group_by(a0, key3)", "morfo::group_by<std::map<int, std::vector<int>>>(a0, key3)"],
   go=f"{GO_C}.GroupBy(a0, key3)",
   rs="morfo::group_by(a0.iter().copied(), |x: &i64| key3(*x))",
   py="morfo.group_by(a0, key3)")

op("nth_element", "collections", "ints int", "int", c_arms=NUMERIC, doc="nth_element",
   c="morfo_nth_element(a0, n0, (size_t)a1)",
   go=f"{GO_C}.NthElement(a0, a1)",
   java=["Sequences.nthElement(a0, a1)", "Sequences.nthElement(new ArrayList<>(list(a0)), a1)", "Sequences.nthElement(longs(a0), a1)", "Sequences.nthElement(doubles(a0), a1)"],
   jsts="morfo.nthElement(a0, a1)",
   py="morfo.nth_element(a0, a1)",
   rb="Morfo.nth_element(a0, a1)")

op("merge", "collections", "ints ints", "any", c_arms=NUMERIC, doc="merge",
   c="stmt:@type *out = shared_alloc(sizeof(@type) * (n0 + n1) + 1); size_t m = morfo_merge(a0, n0, a1, n1, out); return @arr(out, m);",
   go=f"{GO_C}.Merge(a0, a1)",
   rs="morfo::merge(a0, a1)",
   java=["Sequences.merge(a0, a1)", "Sequences.merge(list(a0), list(a1))", "Sequences.merge(longs(a0), longs(a1))", "Sequences.merge(doubles(a0), doubles(a1))"],
   cs="a0.Merge(a1)",
   jsts="morfo.merge(a0, a1)",
   rb="Morfo.merge(a0, a1)")

op("smallest", "collections", "ints int", "any", c_arms=NUMERIC, doc="smallest and largest",
   c="stmt:@type *out = shared_alloc(sizeof(@type) * (size_t)a1 + 1); size_t m = morfo_smallest(a0, n0, (size_t)a1, out); return @arr(out, m);",
   go=f"{GO_C}.Smallest(a0, a1)",
   rs="morfo::smallest(&a0, a1 as usize)",
   java=["Sequences.smallest(a0, a1)", "Sequences.smallest(list(a0), a1)", "Sequences.smallest(longs(a0), a1)", "Sequences.smallest(doubles(a0), a1)"],
   jsts="morfo.smallest(a0, a1)")

op("largest", "collections", "ints int", "any", c_arms=NUMERIC, doc="smallest and largest",
   c="stmt:@type *out = shared_alloc(sizeof(@type) * (size_t)a1 + 1); size_t m = morfo_largest(a0, n0, (size_t)a1, out); return @arr(out, m);",
   go=f"{GO_C}.Largest(a0, a1)",
   rs="morfo::largest(&a0, a1 as usize)",
   java=["Sequences.largest(a0, a1)", "Sequences.largest(list(a0), a1)", "Sequences.largest(longs(a0), a1)", "Sequences.largest(doubles(a0), a1)"],
   jsts="morfo.largest(a0, a1)")

op("chunk_by", "collections", "ints", "any", c_arms=WITH_CHAR, doc="chunk_by",
   c="stmt:size_t *s = shared_alloc(sizeof(size_t) * (n0 + 1)); size_t m = morfo_chunk_by(a0, n0, @same, s); return @runs(a0, n0, s, m);",
   go=f"slices.Collect({GO_C}.ChunkBy(a0, same))",
   java="Sequences.chunkBy(list(a0), Cases::same)",
   cs="a0.ChunkBy(Cases.Same)",
   jsts="[...morfo.chunkBy(a0, same)]")

op("zip_longest", "collections", "ints ints int", "any", doc="zip_longest",
   go=f"{GO_C}.ZipLongest(a0, a1, a2)",
   rs="morfo::zip_longest(a0, a1, a2)",
   cpp="morfo::zip_longest(a0, a1, a2)",
   java="stmt:var out = new ArrayList<List<Integer>>(); for (var p : Sequences.zipLongest(list(a0), list(a1), a2)) out.add(List.of(p.first(), p.second())); return render(out);",
   cs="a0.ZipLongest(a1, a2).Select(p => new[] { p.First, p.Second })",
   jsts="morfo.zipLongest(a0, a1, a2)",
   rb="Morfo.zip_longest(a0, a1, a2)")

op("choice_single", "collections", "ints", "int", c_arms=NUMERIC, doc="choice",
   c="morfo_choice(a0, n0)",
   jsts="morfo.choice(a0)")

# --- search -------------------------------------------------------------------

op("lower_bound", "search", "ints int", "int", c_arms=WITH_CHAR, doc="lower_bound and upper_bound",
   c="morfo_lower_bound(a0, n0, a1)",
   cs=["((IList<int>)a0).LowerBound(a1)", "((ReadOnlySpan<int>)a0).LowerBound(a1)"],
   java=["Search.lowerBound(a0, a1)", "Search.lowerBound(list(a0), a1)", "Search.lowerBound(boxed(a0), (Integer) a1)", "Search.lowerBound(longs(a0), (long) a1)", "Search.lowerBound(doubles(a0), (double) a1)"],
   jsts="morfo.lowerBound(a0, a1)")

op("upper_bound", "search", "ints int", "int", c_arms=WITH_CHAR, doc="lower_bound and upper_bound",
   c="morfo_upper_bound(a0, n0, a1)",
   cs=["((IList<int>)a0).UpperBound(a1)", "((ReadOnlySpan<int>)a0).UpperBound(a1)"],
   java=["Search.upperBound(a0, a1)", "Search.upperBound(list(a0), a1)", "Search.upperBound(boxed(a0), (Integer) a1)", "Search.upperBound(longs(a0), (long) a1)", "Search.upperBound(doubles(a0), (double) a1)"],
   jsts="morfo.upperBound(a0, a1)")

op("binary_search", "search", "ints int", "bool", c_arms=WITH_CHAR, doc="binary_search",
   c="morfo_binary_search(a0, n0, a1)",
   jsts="morfo.binarySearch(a0, a1)",
   py="morfo.binary_search(a0, a1)")

op("search", "search", "ints ints", "int", c_arms=WITH_CHAR, doc="search",
   c="stmt:size_t i = morfo_search(a0, n0, a1, n1); return fmt_i(i == n0 && n1 > 0 ? -1 : (long long)i);",
   go=f"{GO_S}.Search(a0, a1)",
   jsts="morfo.search(a0, a1)",
   py="morfo.search(a0, a1)")

op("mismatch", "search", "ints ints", "int", c_arms=WITH_CHAR, doc="mismatch",
   c="morfo_mismatch(a0, n0, a1, n1)",
   go=f"{GO_S}.Mismatch(a0, a1)",
   py="morfo.mismatch(a0, a1)")

# --- combinatorics ------------------------------------------------------------

op("combinations", "combinatorics", "ints int", "any", doc="combinations and permutations",
   cpp="morfo::combinations(a0, a1)",
   cs="a0.Combinations(a1)",
   java="Combinatorics.combinations(list(a0), a1).toList()",
   go=f"slices.Collect({GO_K}.Combinations(a0, a1))",
   rs="morfo::combinations(&a0, a1 as usize).collect::<Vec<_>>()",
   jsts="[...morfo.combinations(a0, a1)]")

op("permutations", "combinatorics", "ints int", "any", doc="combinations and permutations",
   cpp="morfo::permutations(a0, a1)",
   cs="a0.Permutations(a1)",
   java="Combinatorics.permutations(list(a0), a1).toList()",
   go=f"slices.Collect({GO_K}.Permutations(a0, a1))",
   rs="morfo::permutations(&a0, a1 as usize).collect::<Vec<_>>()",
   jsts="[...morfo.permutations(a0, a1)]")

op("next_permutation", "combinatorics", "ints", "any", c_arms=WITH_CHAR, doc="next_permutation and prev_permutation",
   c="stmt:bool f = morfo_next_permutation(a0, n0); return list2(fmt_b(f), @arr(a0, n0));",
   cs="stmt:var l = a0.ToList(); var f = l.NextPermutation(); return Cases.Render(new object[] { f, l });",
   java="stmt:var l = new ArrayList<>(list(a0)); boolean f = Combinatorics.nextPermutation(l); return render(List.of(f, l));",
   go=f"stmt:f := {GO_K}.NextPermutation(a0); return render([]any{{f, a0}})",
   rs="stmt:let f = morfo::next_permutation(&mut a0); render(&(f, a0))",
   jsts="stmt:const f = morfo.nextPermutation(a0); return render([f, a0]);")

op("prev_permutation", "combinatorics", "ints", "any", c_arms=WITH_CHAR, doc="next_permutation and prev_permutation",
   c="stmt:bool f = morfo_prev_permutation(a0, n0); return list2(fmt_b(f), @arr(a0, n0));",
   cs="stmt:var l = a0.ToList(); var f = l.PrevPermutation(); return Cases.Render(new object[] { f, l });",
   java="stmt:var l = new ArrayList<>(list(a0)); boolean f = Combinatorics.prevPermutation(l); return render(List.of(f, l));",
   go=f"stmt:f := {GO_K}.PrevPermutation(a0); return render([]any{{f, a0}})",
   rs="stmt:let f = morfo::prev_permutation(&mut a0); render(&(f, a0))",
   jsts="stmt:const f = morfo.prevPermutation(a0); return render([f, a0]);")

# --- sets ---------------------------------------------------------------------

op("is_subset", "sets", "ints ints", "bool", doc="is_subset, is_superset, is_disjoint",
   go=f"{GO_T}.IsSubset(setOf(a0), setOf(a1))",
   cpp=["morfo::is_subset(std::set<int>(a0.begin(), a0.end()), std::set<int>(a1.begin(), a1.end()))",
        "morfo::is_subset(std::unordered_set<int>(a0.begin(), a0.end()), std::unordered_set<int>(a1.begin(), a1.end()))"])

op("is_superset", "sets", "ints ints", "bool", doc="is_subset, is_superset, is_disjoint",
   go=f"{GO_T}.IsSuperset(setOf(a0), setOf(a1))",
   cpp=["morfo::is_superset(std::set<int>(a0.begin(), a0.end()), std::set<int>(a1.begin(), a1.end()))",
        "morfo::is_superset(std::unordered_set<int>(a0.begin(), a0.end()), std::unordered_set<int>(a1.begin(), a1.end()))"])

op("is_disjoint", "sets", "ints ints", "bool", doc="is_subset, is_superset, is_disjoint",
   go=f"{GO_T}.IsDisjoint(setOf(a0), setOf(a1))",
   cpp=["morfo::is_disjoint(std::set<int>(a0.begin(), a0.end()), std::set<int>(a1.begin(), a1.end()))",
        "morfo::is_disjoint(std::unordered_set<int>(a0.begin(), a0.end()), std::unordered_set<int>(a1.begin(), a1.end()))"])

op("symmetric_difference", "sets", "ints ints", "any", doc="symmetric_difference",
   go=f"sortedKeys({GO_T}.SymmetricDifference(setOf(a0), setOf(a1)))",
   java="sorted(Sets.symmetricDifference(setOf(a0), setOf(a1)))")

# --- strings ------------------------------------------------------------------

op("count_substring", "strings", "str str", "int", c_arms=("str",), doc="count_substring",
   c="morfo_count_substring(a0, a1)",
   cpp="morfo::count_substring(a0, a1)",
   java="Strings.countSubstring(a0, a1)",
   jsts="morfo.countSubstring(a0, a1)")

op("reverse", "strings", "str", "str", c_arms=("str",), doc="reverse",
   c="stmt:morfo_reverse(a0); return fmt_s(a0);",
   cpp="morfo::reverse(a0)",
   cs="ReverseExtensions.Reverse(a0)",
   go=f"{GO_R}.Reverse(a0)",
   jsts="morfo.reverse(a0)")

op("with_char_at", "strings", "str int str", "str", doc="with_char_at",
   go=f"{GO_R}.WithCharAt(a0, a1, []rune(a2)[0])",
   java="Strings.withCharAt(a0, a1, a2.charAt(0))",
   cs="a0.WithCharAt(a1, a2[0])",
   jsts="morfo.withCharAt(a0, a1, a2)",
   py="morfo.with_char_at(a0, a1, a2)")

op("split_n", "strings", "str str int", "any", c_arms=("str",), doc="split_n",
   c="stmt:char **parts = shared_alloc(sizeof(char *) * (size_t)(a2 + 1)); size_t m = morfo_split_n(a0, a1, (size_t)a2, parts); return strs_text(parts, m);",
   cpp="morfo::split_n(a0, a1, static_cast<std::size_t>(a2))",
   jsts="morfo.splitN(a0, a1, a2)")

op("trim", "strings", "str", "str", doc="trim, trim_start and trim_end — C++ only", cpp="morfo::trim(a0)")
op("trim_start", "strings", "str", "str", doc="trim, trim_start and trim_end — C++ only", cpp="morfo::trim_start(a0)")
op("trim_end", "strings", "str", "str", doc="trim, trim_start and trim_end — C++ only", cpp="morfo::trim_end(a0)")

op("replace_all", "strings", "str str str", "str", doc="replace_all and replace_first",
   cpp="morfo::replace_all(a0, a1, a2)")

op("replace_first", "strings", "str str str", "str", doc="replace_all and replace_first",
   cpp="morfo::replace_first(a0, a1, a2)",
   cs="a0.ReplaceFirst(a1, a2)")

op("repeat", "strings", "str int", "str", doc="repeat",
   cpp="morfo::repeat(a0, static_cast<std::size_t>(a1))",
   cs="a0.Repeat(a1)")

# --- math ---------------------------------------------------------------------

op("sum", "math", "ints", "int", c_arms=NUMERIC, doc="sum",
   c="morfo_sum(a0, n0)",
   cpp="morfo::sum(a0)",
   java=["Sum.ofInts(a0)", "Sum.ofInts(list(a0))", "Sum.ofLongs(longs(a0))", "Sum.ofLongs(longList(a0))"],
   go=[f"{GO_M}.Sum(a0)", f"{GO_M}.SumSeq(slices.Values(a0))"],
   jsts="morfo.sum(a0)")

op("sum_float", "math", "floats", "float", c_arms=("double",), doc="sum",
   c="morfo_sum(a0, n0)",
   cpp="morfo::sum(a0)",
   java=["Sum.ofDoubles(a0)", "Sum.ofDoubles(doubleList(a0))"],
   go=[f"{GO_M}.Sum(a0)", f"{GO_M}.SumSeq(slices.Values(a0))"],
   jsts="morfo.sum(a0)")

op("max", "math", "ints", "int", c_arms=NUMERIC, doc="max and min",
   c="morfo_max(a0, n0)",
   jsts="morfo.max(a0)",
   go=f"{GO_M}.MaxSeq(slices.Values(a0))")

op("min", "math", "ints", "int", c_arms=NUMERIC, doc="max and min",
   c="morfo_min(a0, n0)",
   jsts="morfo.min(a0)",
   go=f"{GO_M}.MinSeq(slices.Values(a0))")

op("max_float", "math", "floats", "float", c_arms=("double",), doc="max and min",
   c="morfo_max(a0, n0)",
   jsts="morfo.max(a0)")

op("min_float", "math", "floats", "float", c_arms=("double",), doc="max and min",
   c="morfo_min(a0, n0)",
   jsts="morfo.min(a0)")

op("max_by", "math", "ints", "int", c_arms=("int", "long", "double"), doc="max_by and min_by",
   c="morfo_max_by(a0, n0, @cmp_abs)",
   jsts="morfo.maxBy(a0, Math.abs)")

op("min_by", "math", "ints", "int", c_arms=("int", "long", "double"), doc="max_by and min_by",
   c="morfo_min_by(a0, n0, @cmp_abs)",
   jsts="morfo.minBy(a0, Math.abs)")

op("gcd", "math", "ints", "int", c_arms=INTEGER, doc="gcd and lcm",
   c="morfo_gcd(a0, n0)",
   cpp="morfo::gcd(a0)",
   cs=["a0.Gcd()", "Cases.Longs(a0).Gcd()"],
   java=["Gcd.ofInts(a0)", "Gcd.ofInts(list(a0))", "Gcd.ofLongs(longs(a0))", "Gcd.ofLongs(longList(a0))"],
   go=f"{GO_M}.Gcd(a0)",
   rs="morfo::gcd(a0.iter().copied())",
   jsts="morfo.gcd(a0)")

op("lcm", "math", "ints", "int", c_arms=INTEGER, doc="gcd and lcm",
   c="morfo_lcm(a0, n0)",
   cpp="morfo::lcm(a0)",
   cs=["a0.Lcm()", "Cases.Longs(a0).Lcm()"],
   java=["Lcm.ofInts(a0)", "Lcm.ofInts(list(a0))", "Lcm.ofLongs(longs(a0))", "Lcm.ofLongs(longList(a0))"],
   go=f"{GO_M}.Lcm(a0)",
   rs="morfo::lcm(a0.iter().copied())",
   jsts="morfo.lcm(a0)")

op("abs", "math", "int", "int", doc="abs — Go only", go=f"{GO_M}.Abs(a0)")

op("abs_float", "math", "float", "float", doc="abs — Go only", go=f"{GO_M}.Abs(a0)")

op("idiv", "math", "int int", "int", doc="idiv — JavaScript and TypeScript only", jsts="morfo.idiv(a0, a1)")

op("sign", "math", "int", "int", c_arms=NUMERIC, doc="sign",
   c="morfo_sign(a0)",
   cpp="morfo::sign(a0)",
   go=f"{GO_M}.Sign(a0)",
   py="morfo.sign(a0)")

op("sign_float", "math", "float", "int", c_arms=("double",), doc="sign",
   c="morfo_sign(a0)",
   go=f"{GO_M}.Sign(a0)")

op("saturating_add", "math", "int int", "int", c_arms=("int",), doc="saturating_add and saturating_sub",
   c="morfo_saturating_add(a0, a1)",
   cs="Saturating.SaturatingAdd(a0, a1)",
   java="Saturating.add(a0, a1)",
   go=f"{GO_M}.SaturatingAdd(int32(a0), int32(a1))")

op("saturating_sub", "math", "int int", "int", c_arms=("int",), doc="saturating_add and saturating_sub",
   c="morfo_saturating_sub(a0, a1)",
   cs="Saturating.SaturatingSub(a0, a1)",
   java="Saturating.sub(a0, a1)",
   go=f"{GO_M}.SaturatingSub(int32(a0), int32(a1))")

op("popcount", "math", "int", "int", doc="popcount and trailing_zeros", jsts="morfo.popcount(a0)")

op("trailing_zeros", "math", "int", "int", doc="popcount and trailing_zeros",
   jsts="morfo.trailingZeros(a0)",
   py="morfo.trailing_zeros(a0)",
   rb="Morfo.trailing_zeros(a0)")

op("bit_width", "math", "int", "int", doc="bit_width",
   java="Bits.width(a0)",
   cs="a0.BitWidth()",
   jsts="morfo.bitWidth(a0)")

op("minmax", "math", "ints", "any", c_arms=NUMERIC, doc="minmax",
   c="stmt:auto p = morfo_minmax(a0, n0); return list2(@one(p.min), @one(p.max));",
   go=f"stmt:lo, hi := {GO_M}.MinMax(a0); return render([]int{{lo, hi}})",
   rs="stmt:match morfo::minmax(a0.iter().copied()) { Some((lo, hi)) => render(&vec![lo, hi]), None => \"null\".to_string() }",
   java=["stmt:var p = MinMax.of(a0); return render(List.of(p.min(), p.max()));",
         "stmt:var p = MinMax.of(list(a0)); return render(List.of(p.min(), p.max()));",
         "stmt:var p = MinMax.of(longs(a0)); return render(List.of(p.min(), p.max()));",
         "stmt:var p = MinMax.of(doubles(a0)); return render(List.of(p.min(), p.max()));"],
   cs="stmt:var p = a0.MinMax(); return Cases.Render(new[] { p.Min, p.Max });",
   jsts="morfo.minMax(a0)",
   py="morfo.minmax(a0)")

op("pow", "math", "int int", "int", doc="pow", go=f"{GO_M}.Pow(a0, a1)")

op("mod_pow", "math", "int int int", "int", c_arms=("int", "long", "llong"), doc="mod_pow",
   c="morfo_mod_pow(a0, a1, a2)",
   cpp="morfo::mod_pow(a0, a1, a2)",
   go=f"{GO_M}.ModPow(a0, a1, a2)",
   rs="morfo::mod_pow(a0, a1, a2)",
   java=["Modular.pow(a0, a1, a2)", "Modular.pow((long) a0, (long) a1, (long) a2)"],
   jsts=["morfo.modPow(a0, a1, a2)", "Number(morfo.modPow(BigInt(a0), BigInt(a1), BigInt(a2)))"])

# --- nullish ------------------------------------------------------------------

op("or_if_null", "nullish", "nints", "any", doc="or_if_null — null-only",
   c="stmt:void *p = morfo_or_if_nullptr((void **)a0, n0); return p ? fmt_i(*(int *)p) : \"null\";",
   cpp="stmt:switch (a0.size()) { case 2: return render(morfo::or_if_nullptr(a0[0], a0[1])); case 3: return render(morfo::or_if_nullptr(a0[0], a0[1], a0[2])); default: return render(morfo::or_if_nullptr(a0[0], a0[1], a0[2], a0[3])); }",
   cs="Coalesce.OrIfNull<int?>(a0)",
   java="OrIfNull.orIfNull(a0)",
   go=f"{GO_N}.OrIfNil(a0...)",
   rs="morfo::or_if_none(&a0)",
   jsts="morfo.orIfNullish(...a0)",
   py="morfo.or_if_none(*a0)",
   rb="Morfo.or_if_nil(*a0)")

op("or_if_falsy", "nullish", "ints", "int", c_arms=("int",), doc="or_if_falsy — falsy-aware",
   c="stmt:if (n0 == 2) return fmt_i(morfo_or_if_falsy(a0[0], a0[1])); if (n0 == 3) return fmt_i(morfo_or_if_falsy(a0[0], a0[1], a0[2])); return fmt_i(morfo_or_if_falsy(a0[0], a0[1], a0[2], a0[3]));",
   cpp="stmt:switch (a0.size()) { case 2: return render(morfo::or_if_falsy(a0[0], a0[1])); case 3: return render(morfo::or_if_falsy(a0[0], a0[1], a0[2])); default: return render(morfo::or_if_falsy(a0[0], a0[1], a0[2], a0[3])); }",
   cs="Coalesce.OrIfFalsy(a0)",
   java="OrIfFalsy.orIfFalsy(boxed(a0))",
   go=f"{GO_N}.OrIfFalsy(a0...)",
   rs="morfo::or_if_falsy(&a0)",
   jsts="morfo.orIfFalsy(...a0)",
   py="morfo.or_if_falsy(*a0)",
   rb="Morfo.or_if_falsy(*a0)")

op("or_if_falsy_str", "nullish", "strs", "str", c_arms=("str",), doc="or_if_falsy — falsy-aware",
   c="stmt:if (n0 == 2) return fmt_s(morfo_or_if_falsy(a0[0], a0[1])); return fmt_s(morfo_or_if_falsy(a0[0], a0[1], a0[2]));",
   cpp="stmt:if (a0.size() == 2) return render(morfo::or_if_falsy(a0[0], a0[1])); return render(morfo::or_if_falsy(a0[0], a0[1], a0[2]));",
   cs="Coalesce.OrIfFalsy(a0)",
   java="OrIfFalsy.orIfFalsy(a0)",
   go=f"{GO_N}.OrIfFalsy(a0...)",
   rs="morfo::or_if_falsy(&a0)",
   jsts="morfo.orIfFalsy(...a0)",
   py="morfo.or_if_falsy(*a0)",
   rb="Morfo.or_if_falsy(*a0)")
