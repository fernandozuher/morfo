export module morfo.nullish;

// `export import`, not plain `import`: :common is declared `export module
// ...:common`, making it an interface partition, and every interface
// partition must be exported by the primary module interface unit
// ([module.unit]/). Nothing inside :common is itself `export`-declared, so
// this exports the partition without publishing any name from it.
export import :common;

export import :or_if_nullptr;
export import :or_if_falsy;
