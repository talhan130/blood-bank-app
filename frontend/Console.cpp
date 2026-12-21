#include "../shared/Http.h"
#include <iostream>
#include <iomanip>
#include <cstdlib>

using http::call;
static string ask(const string& label) {
    std::cout << label << " > ";
    string text;
    if (!std::getline(std::cin, text)) std::exit(0);
    return trim(text);
}

static void show(const Reply& reply) {
    if (reply.rows.empty()) std::cout << "No records.\n";
    for (const auto& row : reply.rows)
        std::cout << join(row, "  |  ") << '\n';
}

static void overview() {
    Reply r = call("GET", "/api/overview");
    if (!r.ok()) {
        show(r);
        return;
    }
    const Row& stats = r.rows[0];
    std::cout << "\nBLOOD BANK    " << stats[0] << " donors    " << stats[1] << " units    "
              << "Queue: " << stats[2] << "    Units requested: " << stats[3] << "\n";
    for (int i = 1; i <= 8; i++)
        std::cout << std::setw(4) << r.rows[i][0] << " " << std::setw(4) << r.rows[i][1]
                  << (i % 4 ? "    " : "\n");
}

static string choose(const string& label, const Row& values) {
    for (size_t i = 0; i < values.size(); i++)
        std::cout << i + 1 << ". " << values[i] << "  ";
    std::cout << '\n';
    int n = 0;
    while (n < 1)
        n = number(ask(label), int(values.size()));
    return values[n - 1];
}

static void process(int n) {
    if (n == 1) {
        Row choices = groups;
        choices.push_back("All");
        Row query = {ask("Name / phone / centre / #ID (blank for all)"), choose("Group", choices),
                     choose("Sort", orders)};
        show(call("POST", "/api/donors/search", query));
    } else if (n == 2 || n == 3) {
        string path = "/api/donors";
        if (n == 3) path += "/" + to_string(number(ask("Donor ID")));
        Row fields = {ask("Name"), choose("Group", groups), ask("Phone"), choose("Centre", centres)};
        show(call(n == 2 ? "POST" : "PUT", path, fields));
    } else if (n == 4 || n == 5) {
        string path = "/api/donors/" + to_string(number(ask("Donor ID")));
        Reply r = call("GET", path);
        show(r);
        if (r.ok() && ask(n == 4 ? "Remove donor? y/n" : "Record one unit? y/n") == "y")
            show(n == 4 ? call("DELETE", path) : call("POST", path + "/donate"));
    } else if (n == 6) {
        show(call("POST", "/api/stock", {choose("Group", groups), ask("Units")}));
    } else if (n == 7) {
        Reply r = call("GET", "/api/overview");
        if (!r.ok())
            show(r);
        else if (r.rows.size() < 10)
            std::cout << "Nothing to undo.\n";
        else if (ask("Undo " + r.rows[9][1] + " units of " + r.rows[9][0] + "? y/n") == "y")
            show(call("POST", "/api/stock/undo", r.rows[9]));
    } else if (n == 8) {
        show(call("POST", "/api/requests",
                  {ask("Case label"), choose("Group", groups), ask("Units"), choose("Centre", centres)}));
    } else if (n >= 9 && n <= 11) {
        Reply r = call("GET", "/api/requests");
        show(r);
        if (n == 9 || !r.ok() || r.rows.empty()) return;
        string path = "/api/requests/" + r.rows[0][0];
        if (ask(n == 10 ? "Fill first request? y/n" : "Cancel first request? y/n") == "y")
            show(n == 10 ? call("POST", path + "/fill") : call("DELETE", path));
    } else if (n == 12) {
        Reply r = call("POST", "/api/route", {choose("From", centres), choose("To", centres)});
        if (!r.ok())
            show(r);
        else
            std::cout << "Fewest links: " << join(r.rows[0], " -> ")
                      << "\nConnected centres: " << join(r.rows[1], ", ") << '\n';
    } else if (n == 13)
        show(call("GET", "/api/history"));
    else if (n == 14 && ask("Load fictional sample records? y/n") == "y")
        show(call("POST", "/api/sample"));
}

int main() {
    if (!http::start()) return 1;
    if (call("GET", "/api/health").message() != "BloodBank/1") {
        std::cerr << "Start BloodBankServer first.\n";
        return 1;
    }
    std::cout << "Classroom simulation. Use fictional data only.\n";
    while (true) {
        overview();
        std::cout << "\n 1  Find donors      2  Add donor       3  Edit donor     4  Remove donor\n"
                     " 5  Record donation  6  Receive stock   7  Undo receipt   8  New request\n"
                     " 9  View queue      10  Fill next      11  Cancel next   12  Centre routes\n"
                     "13  Activity        14  Sample data     0  Exit\n";
        int choice = number(ask("Choose"), 14);
        if (choice == 0) break;
        process(choice);
    }
    http::stop();
}
