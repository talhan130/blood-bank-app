#include "Bank.h"
#include <ctime>

namespace bank {
Bank::~Bank() {
    while (history) {
        Entry* old = history;
        history = history->next;
        delete old;
    }
}

void Bank::log(const string& event, const string& detail) {
    std::time_t now = std::time(nullptr);
    char stamp[32] = {};
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M", std::localtime(&now));
    history = new Entry{stamp, event, detail, history};
    if (logged < maxHistory) {
        logged++;
    } else {
        Entry* p = history;
        for (int i = 1; i < maxHistory; i++)
            p = p->next;
        delete p->next;
        p->next = nullptr;
    }
}

static string quantity(int units, const string& group) {
    return to_string(units) + (units == 1 ? " unit of " : " units of ") + group;
}

static Reply updateDonor(Bank& b, int pos, const Row& f) {
    if (f.size() != 4 || !validName(f[0])) return message(400, "Enter a name up to 32 characters.");
    if (indexOf(groups, f[1]) < 0 || indexOf(centres, f[3]) < 0)
        return message(400, "Select a valid group and centre.");
    if (!validPhone(f[2])) return message(400, "Phone must have 7 to 15 digits.");
    for (int i = 0; i < b.count; i++)
        if (i != pos && b.donors[i].phone == f[2]) return message(409, "That phone is already registered.");
    bool isNew = pos == -1;
    if (isNew && (b.count == maxDonors || b.donorId >= 99999999))
        return message(409, "Donor directory is full.");
    if (isNew) pos = b.count++;
    int id = isNew ? b.donorId++ : b.donors[pos].id;
    b.donors[pos] = {id, f[0], f[1], f[2], f[3]};
    b.log(isNew ? "Donor registered" : "Donor updated", "#" + to_string(id) + "  " + f[0]);
    return {isNew ? 201 : 200, {b.donors[pos].row()}};
}

static Reply changeStock(Bank& b, const Row& f, bool undo) {
    if (undo) {
        if (b.top < 0) return message(409, "No stock entry to undo.");
        Receipt last = b.receipts[b.top];
        if (f != Row{groups[last.group], to_string(last.units)})
            return message(409, "Stock changed. Refresh and try again.");
        b.stock[last.group] -= last.units;
        b.top--;
        b.log("Stock entry undone", quantity(last.units, groups[last.group]));
        return message(200, "Stock entry undone.");
    }
    if (f.size() != 2) return message(400, "Enter a blood group and units.");
    int group = indexOf(groups, f[0]), units = number(f[1], 999);
    if (group < 0 || units < 1) return message(400, "Select a group and enter 1 to 999 units.");
    if (b.stock[group] + units > maxStock) return message(409, "Stock limit is 9999 units per group.");
    if (b.top + 1 == maxUndo) {
        for (int i = 1; i < maxUndo; i++)
            b.receipts[i - 1] = b.receipts[i];
        b.top--;
    }
    b.receipts[++b.top] = {group, units};
    b.stock[group] += units;
    b.log("Stock received", quantity(units, f[0]));
    return message(201, "Stock added.");
}

static Reply enqueue(Bank& b, const Row& f) {
    if (b.waiting == maxRequests || b.requestId >= 99999999) return message(409, "Request queue is full.");
    if (f.size() != 4 || !validName(f[0]) || indexOf(groups, f[1]) < 0 || number(f[2], 20) < 1 ||
        indexOf(centres, f[3]) < 0)
        return message(400, "Check the patient label, group, units (1 to 20) and centre.");
    int rear = (b.front + b.waiting) % maxRequests;
    Request& r = b.pending[rear];
    r = {b.requestId++, f[0], f[1], number(f[2]), f[3]};
    b.waiting++;
    b.log("Request queued", "#" + to_string(r.id) + "  " + r.patient + " / " + quantity(r.units, r.group));
    return {201, {r.row()}};
}

static Reply finish(Bank& b, int id, bool cancel) {
    if (!b.waiting || b.pending[b.front].id != id)
        return message(409, "Only the first waiting request can be processed. Refresh the queue.");
    const Request& r = b.pending[b.front];
    int g = indexOf(groups, r.group);
    if (!cancel) {
        if (b.stock[g] < r.units)
            return message(409, "Need " + quantity(r.units - b.stock[g], r.group) +
                                    " more. Request kept in line.");
        b.stock[g] -= r.units;
        b.top = -1;
    }
    b.log(cancel ? "Request cancelled" : "Request filled",
          "#" + to_string(id) + "  " + r.patient + " / " + quantity(r.units, r.group));
    b.front = (b.front + 1) % maxRequests;
    b.waiting--;
    return message(200, cancel ? "Request cancelled." : "Request filled.");
}

Reply Bank::handle(const string& method, const string& path, Row f) {
    for (string& field : f) {
        if (field.size() > 80 || !printable(field))
            return message(400, "Use short, single-line English text.");
        field = trim(field);
    }
    if (method == "GET") {
        if (path == "/api/health") return message(200, "BloodBank/1");
        if (path == "/api/overview") return overview();
        if (path == "/api/donors") return {200, search({"", "All", "ID"})};
        Rows rows;
        if (path == "/api/requests") {
            for (int i = 0; i < waiting; i++)
                rows.push_back(pending[(front + i) % maxRequests].row());
            return {200, rows};
        }
        if (path == "/api/history") {
            for (Entry* p = history; p; p = p->next)
                rows.push_back({p->time, p->event, p->detail});
            return {200, rows};
        }
    }
    if (method == "POST") {
        if (path == "/api/route") return route(f);
        if (path == "/api/donors/search") {
            if (f.size() != 3 || (f[1] != "All" && indexOf(groups, f[1]) < 0) || indexOf(orders, f[2]) < 0)
                return message(400, "Check the search options.");
            return {200, search(f)};
        }
        if (path == "/api/donors") return updateDonor(*this, -1, f);
        if (path == "/api/stock") return changeStock(*this, f, false);
        if (path == "/api/stock/undo") return changeStock(*this, f, true);
        if (path == "/api/requests") return enqueue(*this, f);
        if (path == "/api/sample" && f.empty()) {
            if (logged || count || waiting) return message(409, "Sample data needs a new database.");
            const Row names = {"Demo Sana",  "Demo Rayyan", "Demo Noor",
                               "Demo Hamza", "Demo Zara",   "Demo Ali"};
            for (int i = 0; i < 6; i++)
                donors[count++] = {donorId++, names[i], groups[(i * 3) % 8], "0000000000" + to_string(i),
                                   centres[i]};
            int samples[] = {12, 4, 17, 3, 7, 2, 15, 6};
            for (int i = 0; i < 8; i++)
                stock[i] = samples[i];
            log("Sample data loaded", "6 fictional donors and 66 units");
            enqueue(*this, {"Case A", "B+", "2", "Gulshan"});
            enqueue(*this, {"Case B", "O-", "1", "Clifton"});
            enqueue(*this, {"Case C", "AB-", "3", "Saddar"});
            return message(201, "Sample data loaded.");
        }
    }
    Row parts = split(path, '/');
    if (parts.size() < 4 || parts[1] != "api" || number(parts[3]) < 1)
        return message(404, "Unknown endpoint.");
    int id = number(parts[3]);
    if (parts[2] == "requests" && f.empty()) {
        if (method == "DELETE" && parts.size() == 4) return finish(*this, id, true);
        if (method == "POST" && parts.size() == 5 && parts[4] == "fill") return finish(*this, id, false);
    }
    if (parts[2] == "donors") {
        int pos = find(id, 0, count - 1);
        if (pos < 0) return message(404, "Donor not found.");
        Donor& d = donors[pos];
        if (parts.size() == 4) {
            if (method == "GET") return {200, {d.row()}};
            if (method == "PUT") return updateDonor(*this, pos, f);
            if (method == "DELETE" && f.empty()) {
                log("Donor removed", "#" + to_string(id) + "  " + d.name);
                for (int i = pos; i < count - 1; i++)
                    donors[i] = donors[i + 1];
                count--;
                return message(200, "Donor removed.");
            }
        }
        if (method == "POST" && parts.size() == 5 && parts[4] == "donate" && f.empty()) {
            int group = indexOf(groups, d.group);
            if (stock[group] >= maxStock) return message(409, "Stock is full for this group.");
            stock[group]++;
            log("Donation recorded", "#" + to_string(id) + "  " + d.name + " / " + quantity(1, d.group));
            return message(200, "Donation recorded.");
        }
    }
    return message(404, "Unknown endpoint.");
}
}
