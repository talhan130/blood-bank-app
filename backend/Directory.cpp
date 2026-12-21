#include "Bank.h"
#include <cctype>

namespace bank {
bool validName(const string& name) {
    if (name.empty() || name.size() > 32) return false;
    for (char c : name)
        if (std::isalnum(static_cast<unsigned char>(c))) return true;
    return false;
}

bool validPhone(const string& phone) {
    if (phone.size() < 7 || phone.size() > 15) return false;
    for (char digit : phone)
        if (digit < '0' || digit > '9') return false;
    return true;
}

static string lower(string text) {
    for (char& c : text)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

static bool contains(string text, string part) {
    text = lower(text);
    part = lower(part);
    for (size_t start = 0; start + part.size() <= text.size(); start++) {
        size_t k = 0;
        while (k < part.size() && text[start + k] == part[k])
            k++;
        if (k == part.size()) return true;
    }
    return false;
}

int Bank::find(int id, int low, int high) const {
    if (low > high) return -1;
    int mid = low + (high - low) / 2;
    if (donors[mid].id == id) return mid;
    if (id < donors[mid].id) return find(id, low, mid - 1);
    return find(id, mid + 1, high);
}

Rows Bank::search(const Row& filter) const {
    Rows matches;
    string term = filter[0], group = filter[1], order = filter[2];
    if (!term.empty() && term[0] == '#') {
        int exact = find(number(term.substr(1)), 0, count - 1);
        if (exact < 0) return {};
        if (group != "All" && group != donors[exact].group) return {};
        return {donors[exact].row()};
    }
    for (int i = 0; i < count; i++) {
        const Donor& d = donors[i];
        if (group != "All" && group != d.group) continue;
        if (contains(d.name, term) || contains(d.centre, term) || contains(d.phone, term))
            matches.push_back(d.row());
    }
    int column = order == "Name" ? 1 : order == "Group" ? 2 : order == "Centre" ? 4 : 0;
    if (column == 0) return matches;
    for (int pass = 1; pass < int(matches.size()); pass++) {
        bool changed = false;
        for (int k = 0; k < int(matches.size()) - pass; k++) {
            if (lower(matches[k][column]) > lower(matches[k + 1][column])) {
                Row temp = matches[k];
                matches[k] = matches[k + 1];
                matches[k + 1] = temp;
                changed = true;
            }
        }
        if (!changed) break;
    }
    return matches;
}

struct StockNode {
    int units;
    StockNode* left;
    StockNode* right;
};

static int total(StockNode* node) {
    if (node == nullptr) return 0;
    if (!node->left && !node->right) return node->units;
    node->units = total(node->left) + total(node->right);
    return node->units;
}

Reply Bank::overview() const {
    StockNode tree[15] = {};
    for (int i = 0; i < 8; i++)
        tree[7 + i].units = stock[i];
    for (int i = 0; i < 7; i++) {
        tree[i].left = &tree[2 * i + 1];
        tree[i].right = &tree[2 * i + 2];
    }
    int units = total(&tree[0]);
    int highest = 0, requested = 0;
    for (int i = 1; i < 8; i++)
        if (stock[i] > stock[highest]) highest = i;
    for (int i = 0; i < waiting; i++)
        requested += pending[(front + i) % maxRequests].units;
    Rows rows = {{to_string(count), to_string(units), to_string(waiting), to_string(requested),
                  units ? groups[highest] : "None"}};
    for (int i = 0; i < 8; i++)
        rows.push_back({groups[i], to_string(stock[i]), to_string(tree[3 + i / 2].units)});
    if (top >= 0) rows.push_back({groups[receipts[top].group], to_string(receipts[top].units)});
    return {200, rows};
}
}
