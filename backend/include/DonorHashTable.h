#pragma once
// DonorHashTable.h - DSA #1: Hash Table with separate chaining
// Key = donor id. Average O(1) insert / find / remove. Rehashes when load factor > 0.75.
#include <list>
#include <vector>
#include <utility>
#include "Models.h"

class DonorHashTable {
private:
    std::vector<std::list<Donor>> buckets;
    size_t count = 0;

    size_t hashFn(int id) const {
        return static_cast<size_t>(id) % buckets.size();
    }

    void rehash() {
        std::vector<std::list<Donor>> old = std::move(buckets);
        buckets.assign(old.size() * 2, std::list<Donor>());
        for (auto& bucket : old)
            for (auto& d : bucket)
                buckets[hashFn(d.id)].push_back(d);
    }

public:
    explicit DonorHashTable(size_t capacity = 16) : buckets(capacity) {}

    bool insert(const Donor& d) {
        if (find(d.id)) return false;                       // duplicate id
        if (static_cast<double>(count + 1) / buckets.size() > 0.75) rehash();
        buckets[hashFn(d.id)].push_back(d);
        count++;
        return true;
    }

    Donor* find(int id) {
        for (auto& d : buckets[hashFn(id)])
            if (d.id == id) return &d;
        return nullptr;
    }

    bool remove(int id) {
        auto& bucket = buckets[hashFn(id)];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (it->id == id) {
                bucket.erase(it);
                count--;
                return true;
            }
        }
        return false;
    }

    std::vector<Donor> all() const {
        std::vector<Donor> out;
        out.reserve(count);
        for (const auto& bucket : buckets)
            for (const auto& d : bucket) out.push_back(d);
        return out;
    }

    size_t size() const { return count; }
};
