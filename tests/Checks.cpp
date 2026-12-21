#include "../backend/Bank.h"
#include "../shared/Http.h"
#include <iostream>
#include <cstdlib>

static int checks = 0;
static void check(bool success, const string& label) {
    if (!success) {
        std::cerr << "Failed: " << label << '\n';
        std::exit(1);
    }
    checks++;
}

static void offline() {
    bank::Bank b;
    check(b.handle("POST", "/api/donors", {"Zara", "O+", "00000001", "Clifton"}).status == 201, "register");
    check(b.handle("POST", "/api/donors", {"Amy", "A-", "00000001", "DHA"}).status == 409,
          "duplicate phone");
    check(b.handle("POST", "/api/donors", {"Noor", "AB+", "00000002", "DHA"}).ok(), "second donor");
    check(b.handle("POST", "/api/donors", {"Ali", "AB+", "00000003", "Saddar"}).ok(), "third donor");
    check(b.search({"", "All", "Name"})[0][1] == "Ali" && b.donors[0].id == 1, "sorted copy");
    check(b.search({"Oo", "AB+", "ID"}).size() == 1, "substring");
    check(b.handle("DELETE", "/api/donors/2", {}).ok() && b.find(3, 0, b.count - 1) == 1,
          "delete and shift");
    check(b.search({"#3", "All", "ID"})[0][1] == "Ali", "ID after shift");
    check(b.handle("PUT", "/api/donors/1", {"Zoya", "B-", "00000001", "Malir"}).ok(), "edit");
    check(b.handle("POST", "/api/donors/1/donate", {}).ok() && b.stock[3] == 1, "donate");
    for (int i = 0; i < bank::maxRequests; i++)
        check(b.handle("POST", "/api/requests", {"Test", "A+", "1", "DHA"}).ok(), "enqueue");
    check(!b.handle("POST", "/api/requests", {"Test", "A+", "1", "DHA"}).ok(), "full queue");
    check(!b.handle("POST", "/api/requests/1/fill", {}).ok() && b.waiting == 100,
          "low stock retains request");
    check(!b.handle("DELETE", "/api/requests/2", {}).ok(), "FIFO guard");
    check(b.handle("DELETE", "/api/requests/1", {}).ok(), "cancel");
    check(b.handle("POST", "/api/requests", {"Wrapped", "A+", "2", "DHA"}).ok() &&
              b.pending[0].patient == "Wrapped",
          "wrap around");
    check(b.handle("POST", "/api/stock", {"A+", "5"}).ok(), "receive");
    check(b.handle("POST", "/api/stock", {"A-", "7"}).ok(), "receive again");
    check(b.overview().rows[1][2] == "12" && b.overview().rows[0][1] == "13", "tree subtotals");
    check(!b.handle("POST", "/api/stock/undo", {"A+", "5"}).ok(), "reject old undo");
    check(b.handle("POST", "/api/stock/undo", {"A-", "7"}).ok() && b.stock[1] == 0, "undo last");
    check(b.handle("POST", "/api/requests/2/fill", {}).ok() && b.stock[0] == 4 && b.top == -1, "issue");
    for (int i = 0; i < 520; i++)
        b.log("Event", to_string(i));
    check(b.handle("GET", "/api/history", {}).rows.size() == 500 && b.history->detail == "519",
          "bounded history");
    bank::Bank copy;
    check(copy.restore(b.snapshot()) && copy.snapshot() == b.snapshot(), "round trip");
    bank::Bank damaged;
    check(!damaged.restore(b.snapshot().substr(0, 80)), "damaged file");
    check(bank::route({"Clifton", "Malir"}).rows[0] == Row{"Clifton", "Saddar", "Gulshan", "Malir"},
          "route");
    for (const auto& a : centres)
        for (const auto& z : centres) {
            Reply result = bank::route({a, z});
            check(result.ok() && result.rows[0].front() == a && result.rows[0].back() == z &&
                      result.rows[1].size() == 7,
                  "connected centres");
        }
}

static void online() {
    check(http::start(), "network");
    using http::call;
    check(call("GET", "/api/health").message() == "BloodBank/1", "health");
    check(call("GET", "/api/history").rows.empty(), "requires a fresh test folder");
    check(call("POST", "/api/sample").status == 201, "sample");
    check(call("POST", "/api/sample").status == 409, "no overwrite");
    check(call("GET", "/api/overview").rows[0] == Row{"6", "66", "3", "6", "B+"}, "sample counts");
    check(call("POST", "/api/donors", {"Test user", "AB-", "00000001000", "Malir"}).ok(), "add donor");
    check(call("PUT", "/api/donors/7", {"Test case", "O+", "00000001000", "DHA"}).ok(), "change donor");
    check(call("POST", "/api/donors/search", {"#7", "All", "Name"}).rows[0][1] == "Test case", "find");
    check(call("POST", "/api/donors/7/donate").ok(), "record unit");
    check(call("DELETE", "/api/donors/7").ok(), "remove donor");
    check(call("GET", "/api/donors/7").status == 404, "missing donor");
    check(call("POST", "/api/stock", {"A+", "0"}).status == 400, "invalid quantity");
    check(call("POST", "/api/stock", {"AB-", "3"}).ok(), "stock");
    check(call("POST", "/api/stock/undo", {"AB-", "3"}).ok(), "undo");
    check(call("POST", "/api/requests/1/fill").ok(), "issue stock");
    check(call("DELETE", "/api/requests/2").ok(), "cancel request");
    check(call("POST", "/api/requests/3/fill").status == 409, "shortfall");
    check(call("GET", "/api/requests").rows[0][0] == "3", "still waiting");
    check(call("POST", "/api/route", {"Malir", "DHA"}).rows[0].size() == 5, "directions");
    check(call("GET", "/api/overview").rows[0][1] == "65", "final total");
    http::stop();
}

int main(int argc, char** argv) {
    offline();
    if (argc == 2 && string(argv[1]) == "--api") online();
    std::cout << checks << " checks passed.\n";
}
