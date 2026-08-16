const { test } = require('node:test');
const assert = require('node:assert');

const { sort, merge } = require('./merge-sort');

test('sorts correctly', () => {
  const cases = [
    [[], []],
    [[1], [1]],
    [[2, 1], [1, 2]],
    [[5, 4, 3, 2, 1], [1, 2, 3, 4, 5]],
    [[1, 2, 3], [1, 2, 3]],
    [[3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5], [1, 1, 2, 3, 3, 4, 5, 5, 5, 6, 9]],
    [[-3, 0, -7, 2], [-7, -3, 0, 2]],
    [[4, 4, 4, 4], [4, 4, 4, 4]],
  ];

  for (const [input, expected] of cases) {
    assert.deepStrictEqual(sort(input), expected, `sorting ${JSON.stringify(input)}`);
  }
});

test('does not mutate the input', () => {
  const input = [3, 1, 2];
  sort(input);
  assert.deepStrictEqual(input, [3, 1, 2]);
});

test('merge joins two sorted arrays', () => {
  assert.deepStrictEqual(merge([1, 4, 7], [2, 3, 8]), [1, 2, 3, 4, 7, 8]);
  assert.deepStrictEqual(merge([], [1, 2]), [1, 2]);
  assert.deepStrictEqual(merge([1, 2], []), [1, 2]);
});

test('matches the built-in sort on random input', () => {
  // Deterministic LCG so a failure is always reproducible.
  let seed = 20260817;
  const next = () => (seed = (seed * 1103515245 + 12345) % 2147483648);

  for (let trial = 0; trial < 200; trial++) {
    const length = next() % 60;
    const input = Array.from({ length }, () => (next() % 200) - 100);
    const expected = [...input].sort((a, b) => a - b);
    assert.deepStrictEqual(sort(input), expected);
  }
});
