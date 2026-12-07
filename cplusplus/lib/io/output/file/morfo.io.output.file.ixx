export module morfo.io.output.file;

// `export import`, not plain `import`: :common is declared `export module
// ...:common`, making it an interface partition, and every interface
// partition must be exported by the primary module interface unit
// ([module.unit]/). GCC rejects the plain import; Clang and MSVC accept it.
export import :common;

export import :print;
export import :println;
