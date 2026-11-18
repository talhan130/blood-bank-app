#pragma once
// HistoryList.h - DSA #4: Singly Linked List (template)
// Stores the history of completed / cancelled requests. Newest record is at the head.
#include <vector>

template <typename T>
class HistoryList {
private:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* head = nullptr;
    size_t count = 0;

public:
    HistoryList() = default;
    HistoryList(const HistoryList&) = delete;
    HistoryList& operator=(const HistoryList&) = delete;
    ~HistoryList() {
        while (head) {
            Node* next = head->next;
            delete head;
            head = next;
        }
    }

    void pushFront(const T& value) {       // O(1)
        Node* n = new Node(value);
        n->next = head;
        head = n;
        count++;
    }

    std::vector<T> toVector() const {      // newest first
        std::vector<T> out;
        for (Node* cur = head; cur; cur = cur->next) out.push_back(cur->data);
        return out;
    }

    size_t size() const { return count; }
};
