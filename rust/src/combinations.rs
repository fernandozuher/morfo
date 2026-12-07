use std::iter::FusedIterator;

/// Yields every unordered selection of `r` elements of `values`, lazily,
/// in lexicographic order of the positions chosen.
///
/// ```
/// let pairs: Vec<Vec<i32>> = morfo::combinations(&[1, 2, 3], 2).collect();
/// assert_eq!(pairs, [[1, 2], [1, 3], [2, 3]]);
/// ```
///
/// std ships nothing here under any name — the usual route is the
/// external `itertools` crate, which a stdlib companion exists to make
/// unnecessary. Eight of the ten ports are in the same position; Python
/// and Ruby are the exceptions and are omitted there.
///
/// Selections are by **position, not by value**, exactly as
/// `itertools.combinations` does: a repeated element yields repeated
/// selections, and the input is never sorted, so the input's own order is
/// what the output follows.
///
/// ```
/// let pairs: Vec<Vec<char>> = morfo::combinations(&['a', 'a'], 1).collect();
/// assert_eq!(pairs, [['a'], ['a']]);
/// ```
///
/// `r == 0` yields exactly one empty selection; `r` past the end yields
/// nothing at all, which is an empty sequence and not a failure.
///
/// ```
/// assert_eq!(morfo::combinations(&[1, 2, 3], 0).count(), 1);
/// assert_eq!(morfo::combinations(&[1, 2, 3], 4).count(), 0);
/// ```
///
/// Each item is a **fresh `Vec`**, never a scratch buffer handed out
/// again: reusing one is faster and is what a hand-written enumerator
/// usually does, but it is also what makes `collect()` return C(n, r)
/// copies of the last selection. Costs O(r) per item and holds O(r)
/// beyond the input, so the C(n, r) items are never all live at once.
///
/// See docs/modules/combinatorics.md.
pub fn combinations<T: Clone>(values: &[T], r: usize) -> Combinations<'_, T> {
    // Past the end there is nothing to select: do not build `r` positions for it,
    // since `r` may well have come from input and be enormous.
    let done = r > values.len();
    Combinations {
        values,
        indices: if done { Vec::new() } else { (0..r).collect() },
        done,
    }
}

/// The iterator [`combinations`] returns. Once it has answered `None` it
/// answers `None` for good.
#[derive(Clone, Debug)]
#[must_use = "iterators are lazy and do nothing unless consumed"]
pub struct Combinations<'a, T> {
    values: &'a [T],
    /// The positions of the selection about to be yielded, ascending.
    indices: Vec<usize>,
    done: bool,
}

impl<T: Clone> Iterator for Combinations<'_, T> {
    type Item = Vec<T>;

    fn next(&mut self) -> Option<Vec<T>> {
        if self.done {
            return None;
        }

        let selection: Vec<T> = self
            .indices
            .iter()
            .map(|&i| self.values[i].clone())
            .collect();

        // Advance the rightmost position that is not already against its
        // ceiling, then repack everything after it as tightly as it goes.
        let (n, r) = (self.values.len(), self.indices.len());
        match (0..r).rev().find(|&i| self.indices[i] != i + n - r) {
            Some(i) => {
                self.indices[i] += 1;
                for j in i + 1..r {
                    self.indices[j] = self.indices[j - 1] + 1;
                }
            }
            None => self.done = true,
        }

        Some(selection)
    }
}

impl<T: Clone> FusedIterator for Combinations<'_, T> {}
