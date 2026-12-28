#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <functional>
#include <optional>
#include <vector>

// Linear search: O(n) time, O(1) extra space. Works on unsorted input.
std::optional<std::size_t> linear_search(const std::vector<int>& values, int key) {
    for (std::size_t i = 0; i < values.size(); ++i)
        if (values[i] == key) return i;
    return std::nullopt;
}

// Binary search: O(log n) time, O(1) extra space, requires ascending input.
// Half-open range [first, last) prevents unsigned underflow on empty input.
// Finds the first occurrence when duplicates exist.
std::optional<std::size_t> binary_search_first(const std::vector<int>& values, int key) {
    std::size_t first = 0, last = values.size();
    while (first < last) {
        auto mid = first + (last - first) / 2;
        if (values[mid] < key) first = mid + 1;
        else last = mid;
    }
    if (first < values.size() && values[first] == key) return first;
    return std::nullopt;
}

// Insertion sort: O(n^2) worst case, O(n) best case, O(1) extra space.
// Stable: equal values are not moved past each other.
void insertion_sort(std::vector<int>& values) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        int key = values[i];
        std::size_t j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = key;
    }
}

int main() {
    std::vector<int> values{7, -1, 4, 4, 0};
    assert(linear_search(values, -1) == 1);
    assert(!linear_search(values, 99));
    insertion_sort(values);
    assert((values == std::vector<int>{-1, 0, 4, 4, 7}));
    assert(binary_search_first(values, 4) == 2);
    assert(!binary_search_first(values, 99));
    assert(!binary_search_first({}, 1));

    // Standard algorithms are normally preferred in production.
    std::sort(values.begin(), values.end(), std::greater<int>{});
    assert(std::is_sorted(values.begin(), values.end(), std::greater<int>{}));
    std::cout << "Searching and sorting checks passed\n";
}
