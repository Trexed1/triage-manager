#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <cstddef>
#include <utility>
#include <vector>

// Chapter 3: merge sort. Chapter 2: binary search.
// Both are templates so the desk can sort incidents and the network map can sort device names.

namespace detail {

template <typename T, typename Less>
void mergeSortRange(std::vector<T>& items, std::vector<T>& buffer, std::size_t begin, std::size_t end,
                    Less less) {
    if (end - begin < 2) {
        return;
    }
    const std::size_t middle = begin + (end - begin) / 2;
    mergeSortRange(items, buffer, begin, middle, less);
    mergeSortRange(items, buffer, middle, end, less);

    // Merge the two sorted halves into the buffer, then copy them back.
    std::size_t left = begin;
    std::size_t right = middle;
    std::size_t out = begin;
    while (left < middle && right < end) {
        // Taking from the left half on ties keeps equal items in their original order (stable).
        if (less(items[right], items[left])) {
            buffer[out++] = std::move(items[right++]);
        } else {
            buffer[out++] = std::move(items[left++]);
        }
    }
    while (left < middle) {
        buffer[out++] = std::move(items[left++]);
    }
    while (right < end) {
        buffer[out++] = std::move(items[right++]);
    }
    for (std::size_t index = begin; index < end; ++index) {
        items[index] = std::move(buffer[index]);
    }
}

}  // namespace detail

// Stable merge sort. O(n log n) time in the best, average, and worst case, with O(n) extra space
// for the buffer and O(log n) recursion depth. `less(a, b)` returns true when a belongs before b.
template <typename T, typename Less>
void mergeSort(std::vector<T>& items, Less less) {
    if (items.size() < 2) {
        return;
    }
    std::vector<T> buffer(items.size());
    detail::mergeSortRange(items, buffer, 0, items.size(), less);
}

// Returns the index of `target` in a vector sorted in ascending order, or -1 if it is absent.
// Each step halves the remaining range, so the search takes O(log n) comparisons.
template <typename T>
int binarySearch(const std::vector<T>& sorted, const T& target) {
    int low = 0;
    int high = static_cast<int>(sorted.size()) - 1;
    while (low <= high) {
        const int middle = low + (high - low) / 2;
        if (sorted[middle] == target) {
            return middle;
        }
        if (sorted[middle] < target) {
            low = middle + 1;
        } else {
            high = middle - 1;
        }
    }
    return -1;
}

#endif
