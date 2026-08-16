"""Merge Sort  [algorithm]

Idea: split the list in half, sort each half recursively, then merge the two
sorted halves by repeatedly taking the smaller front element. Stable, and the
O(n log n) bound is a worst case, not an average.

Time:  O(n log n)   Space: O(n)
"""

from typing import List


def sort(values: List[int]) -> List[int]:
    """Returns a new sorted list; the input is left untouched."""
    if len(values) < 2:
        return list(values)

    mid = len(values) // 2
    left = sort(values[:mid])
    right = sort(values[mid:])
    return merge(left, right)


def merge(left: List[int], right: List[int]) -> List[int]:
    """Merges two already-sorted lists into one."""
    merged: List[int] = []
    i = j = 0

    while i < len(left) and j < len(right):
        # `<=` keeps equal elements in their original order -> stable.
        if left[i] <= right[j]:
            merged.append(left[i])
            i += 1
        else:
            merged.append(right[j])
            j += 1

    merged.extend(left[i:])
    merged.extend(right[j:])
    return merged
