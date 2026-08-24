package arrays

import (
	"errors"
	"testing"
)

// Mirrors cpp/01-arrays/dynamic-array.test.cpp case for case, so this port has the
// same target to hit as the C# and C++ ones.

// Flip to false when you start implementing. Until then the suite stays green
// instead of reporting a screenful of failures for a file you have not written yet.
const skipUntilImplemented = false

func skipIfUnimplemented(t *testing.T) {
	t.Helper()
	if skipUntilImplemented {
		t.Skip("dynamic_array.go is not implemented yet")
	}
}

func TestFreshArrayIsEmpty(t *testing.T) {
	skipIfUnimplemented(t)

	// The zero value is usable -- no constructor, unlike every other port here.
	var a DynamicArray
	if got := a.Len(); got != 0 {
		t.Errorf("fresh Len() = %d, want 0", got)
	}
	if got := a.Cap(); got != 0 {
		t.Errorf("fresh Cap() = %d, want 0", got)
	}
	if !a.IsEmpty() {
		t.Error("fresh IsEmpty() = false, want true")
	}
}

func TestCapacityDoublesAndLenTracksEveryPush(t *testing.T) {
	skipIfUnimplemented(t)

	// Capacity must follow 0 -> 1 -> 2 -> 4 -> 4 -> 8, and Len must track every
	// push exactly.
	var a DynamicArray
	expectedCap := []int{1, 2, 4, 4, 8}

	for i := 0; i < 5; i++ {
		a.PushBack(i * 10)
		if got := a.Len(); got != i+1 {
			t.Errorf("after push %d: Len() = %d, want %d", i, got, i+1)
		}
		if got := a.Cap(); got != expectedCap[i] {
			t.Errorf("after push %d: Cap() = %d, want %d", i, got, expectedCap[i])
		}
	}

	if a.IsEmpty() {
		t.Error("IsEmpty() = true after 5 pushes, want false")
	}

	// Everything survived the reallocations.
	for i := 0; i < 5; i++ {
		if got := a.Get(i); got != i*10 {
			t.Errorf("Get(%d) = %d, want %d", i, got, i*10)
		}
	}
}

func TestWritingThroughSetSticks(t *testing.T) {
	skipIfUnimplemented(t)

	var a DynamicArray
	a.PushBack(1)
	a.PushBack(2)

	a.Set(0, 99)

	if got := a.Get(0); got != 99 {
		t.Errorf("Get(0) = %d after Set, want 99", got)
	}
	if got := a.Get(1); got != 2 {
		t.Errorf("Get(1) = %d, want 2 (neighbour should be untouched)", got)
	}
}

func TestPopBackReturnsLastElementAndKeepsCapacity(t *testing.T) {
	skipIfUnimplemented(t)

	var a DynamicArray
	a.PushBack(7)
	a.PushBack(8)
	a.PushBack(9)
	capBefore := a.Cap()

	got, err := a.PopBack()
	if err != nil {
		t.Fatalf("PopBack() returned error %v, want nil", err)
	}
	if got != 9 {
		t.Errorf("PopBack() = %d, want 9", got)
	}
	if a.Len() != 2 {
		t.Errorf("Len() = %d after pop, want 2", a.Len())
	}
	if a.Cap() != capBefore {
		t.Errorf("Cap() = %d after pop, want %d (pop must not shrink the buffer)", a.Cap(), capBefore)
	}

	for _, want := range []int{8, 7} {
		got, err := a.PopBack()
		if err != nil {
			t.Fatalf("PopBack() returned error %v, want nil", err)
		}
		if got != want {
			t.Errorf("PopBack() = %d, want %d", got, want)
		}
	}

	if !a.IsEmpty() {
		t.Error("IsEmpty() = false after popping everything, want true")
	}
}

func TestPopBackOnEmptyReturnsErrEmpty(t *testing.T) {
	skipIfUnimplemented(t)

	var a DynamicArray
	if _, err := a.PopBack(); !errors.Is(err, ErrEmpty) {
		t.Errorf("PopBack() on empty returned %v, want ErrEmpty", err)
	}

	// And again after it has been filled and drained.
	a.PushBack(1)
	if _, err := a.PopBack(); err != nil {
		t.Fatalf("PopBack() returned error %v, want nil", err)
	}
	if _, err := a.PopBack(); !errors.Is(err, ErrEmpty) {
		t.Errorf("PopBack() on drained returned %v, want ErrEmpty", err)
	}
}

func TestAtIsBoundsCheckedAgainstLen(t *testing.T) {
	skipIfUnimplemented(t)

	var a DynamicArray
	a.PushBack(5)

	got, err := a.At(0)
	if err != nil {
		t.Fatalf("At(0) returned error %v, want nil", err)
	}
	if got != 5 {
		t.Errorf("At(0) = %d, want 5", got)
	}

	for _, index := range []int{1, 99} {
		if _, err := a.At(index); !errors.Is(err, ErrOutOfRange) {
			t.Errorf("At(%d) returned %v, want ErrOutOfRange", index, err)
		}
	}

	// Slot 3 exists in the buffer after a grow, but is not a live element.
	a.PushBack(6)
	a.PushBack(7) // capacity is now 4, length is 3
	if a.Cap() != 4 {
		t.Fatalf("Cap() = %d, want 4 before the unused-slot check", a.Cap())
	}
	if _, err := a.At(3); !errors.Is(err, ErrOutOfRange) {
		t.Errorf("At(3) on unused capacity returned %v, want ErrOutOfRange", err)
	}
}

func TestAtRejectsNegativeIndexes(t *testing.T) {
	skipIfUnimplemented(t)

	// No C++ counterpart: size_t is unsigned, so this cannot arise there.
	var a DynamicArray
	a.PushBack(5)
	if _, err := a.At(-1); !errors.Is(err, ErrOutOfRange) {
		t.Errorf("At(-1) returned %v, want ErrOutOfRange", err)
	}
}

func TestBulkPushesSurviveEveryGrow(t *testing.T) {
	skipIfUnimplemented(t)

	var a DynamicArray
	for i := 0; i < 1000; i++ {
		a.PushBack(i)
	}

	if a.Len() != 1000 {
		t.Errorf("Len() = %d, want 1000", a.Len())
	}
	if a.Cap() != 1024 {
		t.Errorf("Cap() = %d, want 1024", a.Cap())
	}

	for i := 0; i < 1000; i++ {
		if got := a.Get(i); got != i {
			t.Fatalf("Get(%d) = %d, want %d", i, got, i)
		}
	}
}
