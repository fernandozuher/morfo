use std::iter::FusedIterator;

/// Yields every ordered selection of `r` elements of `values`, lazily, in
/// lexicographic order of the positions chosen.
///
/// ```
/// let ordered: Vec<Vec<char>> = morfo::permutations(&['a', 'b', 'c'], 2).collect();
/// assert_eq!(
///     ordered,
///     [
///         ['a', 'b'],
///         ['a', 'c'],
///         ['b', 'a'],
///         ['b', 'c'],
///         ['c', 'a'],
///         ['c', 'b'],
///     ]
/// );
/// ```
///
/// std ships nothing here under any name, same as [`combinations`], and
/// the two share every rule: selections are by **position, not by
/// value**, so a repeated element yields repeated selections and the
/// input is never sorted; `r == 0` yields one empty selection and `r`
/// past the end yields nothing; each item is a **fresh `Vec`** rather
/// than a scratch buffer handed out again.
///
/// ```
/// assert_eq!(morfo::permutations(&[1, 2, 3], 3).count(), 6);
/// assert_eq!(morfo::permutations(&[1, 2, 3], 0).count(), 1);
/// assert_eq!(morfo::permutations(&[1, 2, 3], 4).count(), 0);
/// ```
///
/// Rust has no default arguments, so every full ordering is
/// `permutations(values, values.len())` and `r` is always written. When
/// the caller has a loop rather than a sequence, [`next_permutation`]
/// steps one arrangement at a time and allocates nothing.
///
/// [`combinations`]: crate::combinations
/// [`next_permutation`]: crate::next_permutation
///
/// See docs/modules/combinatorics.md.
pub fn permutations<T: Clone>(values: &[T], r: usize) -> Permutations<'_, T> {
    let n = values.len();
    let done = r > n;
    Permutations {
        values,
        indices: (0..n).collect(),
        // How many choices are left at each of the r slots — and none at
        // all when there is no selection to make, where `n - i` would
        // underflow before `done` was ever consulted.
        cycles: if done {
            Vec::new()
        } else {
            (0..r).map(|i| n - i).collect()
        },
        r,
        pending: true,
        done,
    }
}

/// The iterator [`permutations`] returns. Once it has answered `None` it
/// answers `None` for good.
#[derive(Clone, Debug)]
#[must_use = "iterators are lazy and do nothing unless consumed"]
pub struct Permutations<'a, T> {
    values: &'a [T],
    /// A working order of every position; the first `r` are the selection.
    indices: Vec<usize>,
    cycles: Vec<usize>,
    r: usize,
    /// The current `indices` have not been yielded yet.
    pending: bool,
    done: bool,
}

impl<T: Clone> Permutations<'_, T> {
    fn selection(&self) -> Vec<T> {
        self.indices[..self.r]
            .iter()
            .map(|&i| self.values[i].clone())
            .collect()
    }
}

impl<T: Clone> Iterator for Permutations<'_, T> {
    type Item = Vec<T>;

    fn next(&mut self) -> Option<Vec<T>> {
        if self.done {
            return None;
        }
        if self.pending {
            self.pending = false;
            return Some(self.selection());
        }

        // Odometer over the r slots, rightmost first: spend one of a
        // slot's remaining choices and rotate the exhausted ones away.
        let n = self.values.len();
        for i in (0..self.r).rev() {
            self.cycles[i] -= 1;
            if self.cycles[i] == 0 {
                self.indices[i..].rotate_left(1);
                self.cycles[i] = n - i;
            } else {
                let j = self.cycles[i];
                self.indices.swap(i, n - j);
                return Some(self.selection());
            }
        }

        self.done = true;
        None
    }
}

impl<T: Clone> FusedIterator for Permutations<'_, T> {}
