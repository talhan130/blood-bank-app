#pragma once
// BloodInventoryBST.h - DSA #2: Binary Search Tree
// Blood units are ordered by (expiryDate, id), so an in-order traversal always
// gives the units that expire FIRST. That lets us use oldest blood first (FEFO).
#include <vector>
#include <string>
#include "Models.h"

class BloodInventoryBST {
private:
    struct Node {
        BloodUnit unit;
        Node* left = nullptr;
        Node* right = nullptr;
        explicit Node(const BloodUnit& u) : unit(u) {}
    };

    Node* root = nullptr;
    size_t count = 0;

    static bool lessThan(const BloodUnit& a, const BloodUnit& b) {
        if (a.expiryDate != b.expiryDate) return a.expiryDate < b.expiryDate;  // YYYY-MM-DD sorts correctly
        return a.id < b.id;
    }

    static bool sameKey(const BloodUnit& a, const BloodUnit& b) {
        return a.id == b.id && a.expiryDate == b.expiryDate;
    }

    Node* insertNode(Node* n, const BloodUnit& u) {
        if (!n) { count++; return new Node(u); }
        if (lessThan(u, n->unit)) n->left = insertNode(n->left, u);
        else n->right = insertNode(n->right, u);
        return n;
    }

    static Node* minNode(Node* n) {
        while (n->left) n = n->left;
        return n;
    }

    Node* removeNode(Node* n, const BloodUnit& key, bool& removed) {
        if (!n) return nullptr;
        if (sameKey(n->unit, key)) {
            removed = true;
            if (!n->left)  { Node* r = n->right; delete n; return r; }
            if (!n->right) { Node* l = n->left;  delete n; return l; }
            Node* successor = minNode(n->right);          // two children: use in-order successor
            n->unit = successor->unit;
            bool dummy = false;
            n->right = removeNode(n->right, successor->unit, dummy);
            return n;
        }
        if (lessThan(key, n->unit)) n->left = removeNode(n->left, key, removed);
        else n->right = removeNode(n->right, key, removed);
        return n;
    }

    static void inorder(Node* n, std::vector<BloodUnit>& out) {
        if (!n) return;
        inorder(n->left, out);
        out.push_back(n->unit);
        inorder(n->right, out);
    }

    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

public:
    BloodInventoryBST() = default;
    BloodInventoryBST(const BloodInventoryBST&) = delete;
    BloodInventoryBST& operator=(const BloodInventoryBST&) = delete;
    ~BloodInventoryBST() { destroy(root); }

    void insert(const BloodUnit& u) { root = insertNode(root, u); }

    bool remove(const BloodUnit& u) {
        bool removed = false;
        root = removeNode(root, u, removed);
        if (removed) count--;
        return removed;
    }

    bool removeById(int id) {
        for (const auto& u : all())
            if (u.id == id) return remove(u);
        return false;
    }

    // All units, earliest expiry first
    std::vector<BloodUnit> all() const {
        std::vector<BloodUnit> out;
        inorder(root, out);
        return out;
    }

    std::vector<BloodUnit> byGroup(const std::string& group) const {
        std::vector<BloodUnit> out;
        for (const auto& u : all())
            if (u.bloodGroup == group) out.push_back(u);
        return out;
    }

    // Takes `needed` units of a group (earliest expiry first).
    // All-or-nothing: if not enough stock, nothing is removed and an empty vector is returned.
    std::vector<BloodUnit> consume(const std::string& group, int needed) {
        std::vector<BloodUnit> available = byGroup(group);
        if (needed <= 0 || static_cast<int>(available.size()) < needed) return {};
        std::vector<BloodUnit> taken(available.begin(), available.begin() + needed);
        for (const auto& u : taken) remove(u);
        return taken;
    }

    // Removes every unit whose expiry date is before `today`. Returns how many were removed.
    int removeExpired(const std::string& today) {
        int removedCount = 0;
        for (const auto& u : all()) {
            if (u.expiryDate < today && remove(u)) removedCount++;
        }
        return removedCount;
    }

    size_t size() const { return count; }
};
