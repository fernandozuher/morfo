/**
 * Integer division: the quotient of `a / b` with the fraction discarded.
 *
 * TypeScript has no integer division operator, so every halving in
 * contest code spells out Math.trunc(a / b). idiv is that expression
 * under one name.
 *
 * Truncates toward zero, matching what / already does to integers in C,
 * Go, Rust, Java and C# — not Python/Ruby floor division, which differs
 * for a negative operand: idiv(-7, 2) is -3, Python's -7 // 2 is -4.
 *
 *   const fromFront = idiv(page, 2);
 *
 * See docs/modules/math.md.
 */
export function idiv(a: number, b: number): number {
  return Math.trunc(a / b);
}
