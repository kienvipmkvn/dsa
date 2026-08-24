const { describe, it: baseIt } = require('node:test');
const assert = require('node:assert');

const { DynamicArray } = require('./dynamic-array');

// Flip to false when you start implementing. Until then the suite stays green
// instead of reporting a screenful of failures for a file you have not written yet.
const SKIP_UNTIL_IMPLEMENTED = false;
const it = SKIP_UNTIL_IMPLEMENTED ? baseIt.skip : baseIt;

// Mirrors cpp/01-arrays/dynamic-array.test.cpp case for case, so this port has the
// same target to hit as the C# and C++ ones.
describe('DynamicArray', () => {
  it('is empty when fresh', () => {
    const a = new DynamicArray();
    assert.strictEqual(a.count, 0);
    assert.strictEqual(a.capacity, 0);
    assert.strictEqual(a.isEmpty, true);
  });

  it('doubles capacity and tracks count on every push', () => {
    // Capacity must follow 0 -> 1 -> 2 -> 4 -> 4 -> 8, and count must track every
    // push exactly.
    const a = new DynamicArray();
    const expectedCapacity = [1, 2, 4, 4, 8];

    for (let i = 0; i < 5; i++) {
      a.pushBack(i * 10);
      assert.strictEqual(a.count, i + 1);
      assert.strictEqual(a.capacity, expectedCapacity[i]);
    }

    assert.strictEqual(a.isEmpty, false);

    // Everything survived the reallocations.
    for (let i = 0; i < 5; i++) {
      assert.strictEqual(a.get(i), i * 10);
    }
  });

  it('keeps a value written through set()', () => {
    const a = new DynamicArray();
    a.pushBack(1);
    a.pushBack(2);

    a.set(0, 99);

    assert.strictEqual(a.get(0), 99);
    assert.strictEqual(a.get(1), 2);
  });

  it('pops the last element and keeps capacity', () => {
    const a = new DynamicArray();
    a.pushBack(7);
    a.pushBack(8);
    a.pushBack(9);
    const capacityBefore = a.capacity;

    assert.strictEqual(a.popBack(), 9);
    assert.strictEqual(a.count, 2);
    assert.strictEqual(a.capacity, capacityBefore);

    assert.strictEqual(a.popBack(), 8);
    assert.strictEqual(a.popBack(), 7);
    assert.strictEqual(a.isEmpty, true);
  });

  it('throws when popping an empty array', () => {
    const a = new DynamicArray();
    assert.throws(() => a.popBack(), RangeError);

    // And again after it has been filled and drained.
    a.pushBack(1);
    a.popBack();
    assert.throws(() => a.popBack(), RangeError);
  });

  it('bounds-checks at() against count', () => {
    const a = new DynamicArray();
    a.pushBack(5);

    assert.strictEqual(a.at(0), 5);
    assert.throws(() => a.at(1), RangeError);
    assert.throws(() => a.at(99), RangeError);

    // Slot 3 exists in the buffer after a grow, but is not a live element.
    a.pushBack(6);
    a.pushBack(7); // capacity is now 4, count is 3
    assert.strictEqual(a.capacity, 4);
    assert.throws(() => a.at(3), RangeError);
  });

  it('rejects negative indexes in at()', () => {
    // No C++ counterpart: size_t is unsigned, so this cannot arise there. And
    // unlike C#, the underlying array would not object to -1 -- it would just
    // hand back undefined -- so at() has to catch it.
    const a = new DynamicArray();
    a.pushBack(5);
    assert.throws(() => a.at(-1), RangeError);
  });

  it('survives every grow across a bulk fill', () => {
    const a = new DynamicArray();
    for (let i = 0; i < 1000; i++) {
      a.pushBack(i);
    }

    assert.strictEqual(a.count, 1000);
    assert.strictEqual(a.capacity, 1024);

    for (let i = 0; i < 1000; i++) {
      assert.strictEqual(a.get(i), i);
    }
  });
});
