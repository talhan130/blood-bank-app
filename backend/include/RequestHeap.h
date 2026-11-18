#pragma once
// RequestHeap.h - DSA #3: Max-Heap (Priority Queue)
// The most urgent blood request is always at the top.
// Higher urgency first; if equal, the older request first (fair waiting).
#include <vector>
#include <utility>
#include "Models.h"

class RequestHeap {
private:
    std::vector<BloodRequest> heap;

    static bool higher(const BloodRequest& a, const BloodRequest& b) {
        if (a.urgency != b.urgency) return a.urgency > b.urgency;
        if (a.createdAt != b.createdAt) return a.createdAt < b.createdAt;
        return a.id < b.id;
    }

    void siftUp(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (higher(heap[i], heap[parent])) {
                std::swap(heap[i], heap[parent]);
                i = parent;
            } else break;
        }
    }

    void siftDown(size_t i) {
        size_t n = heap.size();
        while (true) {
            size_t l = 2 * i + 1, r = 2 * i + 2, best = i;
            if (l < n && higher(heap[l], heap[best])) best = l;
            if (r < n && higher(heap[r], heap[best])) best = r;
            if (best == i) break;
            std::swap(heap[i], heap[best]);
            i = best;
        }
    }

public:
    void push(const BloodRequest& r) {
        heap.push_back(r);
        siftUp(heap.size() - 1);
    }

    const BloodRequest* peek() const {
        return heap.empty() ? nullptr : &heap[0];
    }

    bool pop(BloodRequest& out) {
        if (heap.empty()) return false;
        out = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) siftDown(0);
        return true;
    }

    // Remove any request by id (used for cancel). O(n) search, then rebuild heap.
    bool removeById(int id, BloodRequest* removedOut = nullptr) {
        for (size_t i = 0; i < heap.size(); i++) {
            if (heap[i].id == id) {
                if (removedOut) *removedOut = heap[i];
                heap.erase(heap.begin() + i);
                for (int k = static_cast<int>(heap.size()) / 2 - 1; k >= 0; k--)
                    siftDown(static_cast<size_t>(k));          // heapify
                return true;
            }
        }
        return false;
    }

    // All pending requests ordered by priority (copy is popped, original untouched)
    std::vector<BloodRequest> sorted() const {
        RequestHeap copy = *this;
        std::vector<BloodRequest> out;
        BloodRequest r;
        while (copy.pop(r)) out.push_back(r);
        return out;
    }

    size_t size() const { return heap.size(); }
    bool empty() const { return heap.empty(); }
};
