export module morfo.combinatorics;

// `export import`, not plain `import`, for the same reason morfo.math
// exports its :common — an interface partition must be exported by the
// primary module interface unit ([module.unit]), and GCC rejects the plain
// import. Nothing inside :common is `export`-declared, so this publishes no
// name from it.
export import :common;

export import :combinations;
export import :permutations;
