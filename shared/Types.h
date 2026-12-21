#pragma once
#include <string>
#include <vector>

using std::string;
using std::to_string;
using std::vector;
using Row = vector<string>;
using Rows = vector<Row>;

inline const Row groups = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
inline const Row centres = {"Clifton", "DHA", "Gulshan", "Korangi", "Malir", "Nazimabad", "Saddar"};
inline const int roads[][2] = {{0, 1}, {0, 6}, {1, 3}, {2, 4}, {2, 5}, {2, 6}, {3, 6}, {5, 6}};
inline const Row orders = {"ID", "Name", "Group", "Centre"};
inline constexpr int port = 18765;

struct Reply {
    int status;
    Rows rows;
    bool ok() const { return status >= 200 && status < 300; }
    string message() const { return rows.empty() || rows[0].empty() ? "" : rows[0][0]; }
};

inline Reply message(int status, const string& text) {
    return {status, {{text}}};
}

inline int indexOf(const Row& names, const string& key) {
    for (int i = 0; i < int(names.size()); i++)
        if (names[i] == key) return i;
    return -1;
}

inline int number(const string& s, int high = 99999999) {
    if (s.empty() || s.size() > 8) return -1;
    int n = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return -1;
        n = n * 10 + (c - '0');
    }
    return n <= high ? n : -1;
}

inline bool printable(const string& text) {
    for (unsigned char c : text)
        if (c < 32 || c > 126) return false;
    return true;
}

inline string trim(const string& s) {
    auto first = s.find_first_not_of(' ');
    if (first == string::npos) return "";
    return s.substr(first, s.find_last_not_of(' ') - first + 1);
}

inline string join(const Row& fields, const string& delimiter = "\t") {
    string result;
    for (size_t i = 0; i < fields.size(); i++) {
        if (i) result += delimiter;
        result += fields[i];
    }
    return result;
}

inline Row split(const string& line, char delimiter = '\t') {
    Row fields;
    size_t start = 0;
    while (true) {
        size_t end = line.find(delimiter, start);
        fields.push_back(line.substr(start, end - start));
        if (end == string::npos) return fields;
        start = end + 1;
    }
}
