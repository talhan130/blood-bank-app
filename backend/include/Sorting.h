#pragma once
// Sorting.h - DSA #5: Merge Sort (stable, O(n log n)) used to sort donor lists
#include <vector>
#include <cstddef>

template <typename T, typename Cmp>
void mergeSortRange(std::vector<T>& v, std::vector<T>& tmp, size_t lo, size_t hi, Cmp less) {
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    mergeSortRange(v, tmp, lo, mid, less);
    mergeSortRange(v, tmp, mid, hi, less);

    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (less(v[j], v[i])) tmp[k++] = v[j++];   // take right only if strictly smaller (keeps it stable)
        else tmp[k++] = v[i++];
    }
    while (i < mid) tmp[k++] = v[i++];
    while (j < hi)  tmp[k++] = v[j++];
    for (size_t x = lo; x < hi; x++) v[x] = tmp[x];
}

template <typename T, typename Cmp>
void mergeSort(std::vector<T>& v, Cmp less) {
    std::vector<T> tmp(v.size());
    mergeSortRange(v, tmp, 0, v.size(), less);
}
