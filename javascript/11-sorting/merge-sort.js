// Merge Sort  [algorithm]
//
// Idea: split the array in half, sort each half recursively, then merge the two
// sorted halves by repeatedly taking the smaller front element. Stable, and the
// O(n log n) bound is a worst case, not an average.
//
// Time:  O(n log n)   Space: O(n)

/**
 * Returns a new sorted array; the input is left untouched.
 * @param {number[]} values
 * @returns {number[]}
 */
function sort(values) {
  if (values.length < 2) return [...values];

  const mid = Math.floor(values.length / 2);
  const left = sort(values.slice(0, mid));
  const right = sort(values.slice(mid));
  return merge(left, right);
}

/**
 * Merges two already-sorted arrays into one.
 * @param {number[]} left
 * @param {number[]} right
 * @returns {number[]}
 */
function merge(left, right) {
  const merged = [];
  let i = 0;
  let j = 0;

  while (i < left.length && j < right.length) {
    // `<=` keeps equal elements in their original order -> stable.
    if (left[i] <= right[j]) {
      merged.push(left[i++]);
    } else {
      merged.push(right[j++]);
    }
  }

  while (i < left.length) merged.push(left[i++]);
  while (j < right.length) merged.push(right[j++]);
  return merged;
}

module.exports = { sort, merge };
