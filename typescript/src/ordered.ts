/**
 * What `<` orders: a number, a bigint or a string, or an object whose
 * valueOf() answers one of them, which is what `<` asks an object for (a
 * Date, a class of the caller's own). A plain object has no such answer:
 * `{ a: 1 } < { a: 0 }` is false both ways, and the functions that compare
 * refuse it here rather than answer with its first element.
 */
export type Ordered =
  number | bigint | string | { valueOf(): number | bigint | string };
