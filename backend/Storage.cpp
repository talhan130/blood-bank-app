#include "Bank.h"
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace bank {
string Bank::snapshot() const {
    std::ostringstream out;
    out << "BLOODBANK-1\n" << donorId << '\t' << requestId << '\n';
    for (int i = 0; i < 8; i++)
        out << stock[i] << (i == 7 ? '\n' : '\t');
    out << count << '\n';
    for (int i = 0; i < count; i++)
        out << join(donors[i].row()) << '\n';
    out << waiting << '\n';
    for (int i = 0; i < waiting; i++)
        out << join(pending[(front + i) % maxRequests].row()) << '\n';
    out << top + 1 << '\n';
    for (int i = 0; i <= top; i++)
        out << receipts[i].group << '\t' << receipts[i].units << '\n';
    out << logged << '\n';
    for (Entry* p = history; p; p = p->next)
        out << join({p->time, p->event, p->detail}) << '\n';
    out << "END\n";
    return out.str();
}

static Row readRow(std::istream& in) {
    string line;
    if (!std::getline(in, line)) return {};
    Row fields = split(line);
    for (const string& s : fields)
        if (!printable(s) || s.size() > 160) return {};
    return fields;
}

static int readCount(std::istream& in, int limit) {
    Row r = readRow(in);
    return r.size() == 1 ? number(r[0], limit) : -1;
}

bool Bank::restore(const string& text) {
    std::istringstream in(text);
    if (readRow(in) != Row{"BLOODBANK-1"}) return false;
    Row ids = readRow(in), units = readRow(in);
    if (ids.size() != 2 || units.size() != 8) return false;
    donorId = number(ids[0]);
    requestId = number(ids[1]);
    if (donorId < 1 || requestId < 1) return false;
    for (int i = 0; i < 8; i++) {
        stock[i] = number(units[i], maxStock);
        if (stock[i] < 0) return false;
    }
    count = readCount(in, maxDonors);
    if (count < 0) return false;
    int last = 0;
    for (int i = 0; i < count; i++) {
        Row f = readRow(in);
        if (f.size() != 5 || number(f[0]) <= last || number(f[0]) >= donorId || !validName(f[1]) ||
            indexOf(groups, f[2]) < 0 || !validPhone(f[3]) || indexOf(centres, f[4]) < 0)
            return false;
        last = number(f[0]);
        donors[i] = {last, f[1], f[2], f[3], f[4]};
    }
    front = 0;
    waiting = readCount(in, maxRequests);
    if (waiting < 0) return false;
    last = 0;
    for (int i = 0; i < waiting; i++) {
        Row f = readRow(in);
        if (f.size() != 5 || number(f[0]) <= last || number(f[0]) >= requestId || !validName(f[1]) ||
            indexOf(groups, f[2]) < 0 || number(f[3], 20) < 1 || indexOf(centres, f[4]) < 0)
            return false;
        last = number(f[0]);
        pending[i] = {last, f[1], f[2], number(f[3]), f[4]};
    }
    top = readCount(in, maxUndo) - 1;
    if (top < -1) return false;
    int reversible[8] = {};
    for (int i = 0; i <= top; i++) {
        Row f = readRow(in);
        if (f.size() != 2 || number(f[0], 7) < 0 || number(f[1], 999) < 1) return false;
        int group = number(f[0]);
        receipts[i] = {group, number(f[1])};
        reversible[group] += receipts[i].units;
        if (reversible[group] > stock[group]) return false;
    }
    logged = readCount(in, maxHistory);
    if (logged < 0) return false;
    Entry* tail = nullptr;
    for (int i = 0; i < logged; i++) {
        Row f = readRow(in);
        if (f.size() != 3) return false;
        Entry* item = new Entry{f[0], f[1], f[2], nullptr};
        if (tail)
            tail->next = item;
        else
            history = item;
        tail = item;
    }
    return readRow(in) == Row{"END"} && in.peek() == EOF;
}

bool Bank::load(const string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return errno == ENOENT;
    std::ostringstream content;
    content << input.rdbuf();
    return !input.bad() && restore(content.str());
}

bool Bank::save(const string& path) const {
    string temp = path + ".tmp";
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << snapshot();
    out.close();
    if (!out) return false;
#ifdef _WIN32
    return MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return std::rename(temp.c_str(), path.c_str()) == 0;
#endif
}
}
