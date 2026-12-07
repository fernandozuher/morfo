export module morfo.math;

// `export import`, not plain `import`: :common is declared `export module
// ...:common`, making it an interface partition, and every interface
// partition must be exported by the primary module interface unit
// ([module.unit]/). GCC rejects the plain import; Clang and MSVC accept it.
// Nothing inside :common is itself `export`-declared, so this exports the
// partition without publishing any name from it.
export import :common;

export import :gcd;
export import :lcm;
export import :mod_pow;
export import :sign;
export import :sum;
