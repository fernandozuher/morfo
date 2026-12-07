// Compile-checked usage reference for the morfo C++ API.
//
// This file is built as part of the basic example but is never called — its
// only job is to fail the build if a signature documented in
// ../README.md or ../../docs/modules/io-input.md stops compiling.
// basic.cpp holds the actual runnable example (main()).

import std;
import morfo;

using namespace std;

void morfo_usage_examples()
{
	using namespace morfo;

	// ---- read ----

	// read() -> T=void -> read_proxy -> converts to whatever the target type is
	int n = read();
	double d = read();
	int m = read(cin);          // explicit stream, still cin here

	// read<T>() -> explicit T, read at once
	int x = read<int>();
	string s = read<string>();

	// read(n) -> T=void -> read_n_proxy -> converts to any readable_range_container
	vector<int> vec = read(n);
	vector<double> dvec = read(5);

	// read<T>(n) -> stream_readable T, explicit -> lazy view
	auto view = read<int>(5);         // a transform_view of int, not materialized
	for (int v : view) { (void)v; }

	// read<C>(n) -> readable_range_container C, explicit -> eager container
	auto vec2 = read<vector<int>>(5);
	auto set2 = read<set<int>>(5);

	// read<T, C>(n) -> T + template-template C, explicit -> eager C<T>
	auto vec3 = read<int, vector>(5);
	auto deq3 = read<double, deque>(3);

	// ---- readln ----

	// readln() -> T=void -> readln_proxy -> converts to any readable_range_container
	vector<int> line_vec = readln();
	set<string> line_set = readln();

	// readln<T>() -> stream_readable T, explicit -> lazy line_view<T>
	auto lview = readln<int>();
	for (int v : lview) { (void)v; }

	// readln<C>() -> readable_range_container C, explicit -> eager container
	auto tokens = readln<vector<string>>();

	// readln<T, C>() -> T + template-template C, explicit -> eager C<T>
	auto tokens2 = readln<int, vector>();

	// ---- skip_input ----

	skip_input();               // discard one token
	skip_input(3);              // discard n tokens
	skip_input_ln();            // discard the rest of the current line

	// ---- print / println ----

	print(vec);                 // space-separated, one line
	print(vec, ", ");           // custom separator
	print(vec, " ", cout);      // explicit stream, still cout here
	println(vec);               // one element per line

	// ---- counter ----

	// counter(range) -> Map deduced default: unordered_map<range_value_t<R>, size_t>
	auto counts = counter(vec);                      // unordered_map<int, size_t>
	auto counts2 = counter(readln<string>());   // count word frequencies on one line
	auto counts3 = counter(read<int>(10));           // count frequencies from a lazy view

	// counter<Map>(range) -> explicit Map, e.g. ordered map instead of unordered
	auto ordered_counts = counter<map<int, size_t>>(vec);

	// ---- sum ----

	// sum(range) -> element type, not widened; empty input is 0
	int total = sum(vec);
	double dtotal = sum(dvec);

	(void)d; (void)m; (void)x; (void)s; (void)dvec; (void)vec2; (void)set2;
	(void)vec3; (void)deq3; (void)line_vec; (void)line_set; (void)tokens;
	(void)tokens2; (void)counts; (void)counts2; (void)counts3; (void)ordered_counts;
	(void)total; (void)dtotal;
}
