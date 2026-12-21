#pragma once
#include "../shared/Types.h"

namespace bank {
constexpr int maxDonors = 500;
constexpr int maxRequests = 100;
constexpr int maxStock = 9999;
constexpr int maxHistory = 500;
constexpr int maxUndo = 50;

struct Donor {
    int id;
    string name, group, phone, centre;
    Row row() const { return {to_string(id), name, group, phone, centre}; }
};

struct Request {
    int id;
    string patient, group;
    int units;
    string centre;
    Row row() const { return {to_string(id), patient, group, to_string(units), centre}; }
};

struct Entry {
    string time, event, detail;
    Entry* next;
};

struct Receipt {
    int group, units;
};

struct Bank {
    Donor donors[maxDonors];
    int count = 0, donorId = 1;
    int stock[8] = {};
    Request pending[maxRequests];
    int front = 0, waiting = 0, requestId = 1;
    Receipt receipts[maxUndo];
    int top = -1;
    Entry* history = nullptr;
    int logged = 0;

    Bank() = default;
    Bank(const Bank&) = delete;
    Bank& operator=(const Bank&) = delete;
    ~Bank();
    int find(int id, int low, int high) const;
    Rows search(const Row& filter) const;
    void log(const string& event, const string& detail);
    Reply overview() const;
    Reply handle(const string& method, const string& path, Row fields);
    string snapshot() const;
    bool restore(const string& text);
    bool load(const string& path);
    bool save(const string& path) const;
};

bool validPhone(const string& phone);
bool validName(const string& name);
Reply route(const Row& fields);
}
