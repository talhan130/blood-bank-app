#pragma once
// BloodBank.h - all business logic. main.cpp only does HTTP routing and calls these methods.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Models.h"
#include "DonorHashTable.h"
#include "BloodInventoryBST.h"
#include "RequestHeap.h"
#include "HistoryList.h"
#include "Sorting.h"

struct FulfillResult {
    bool ok = false;
    std::string message;
    BloodRequest request;
    std::vector<BloodUnit> units;
    std::vector<BloodRequest> skipped;   // higher-priority requests that could not be filled (no stock)
};

class BloodBank {
public:
    DonorHashTable donors;           // hash table  -> fast donor lookup by id
    BloodInventoryBST inventory;     // BST         -> blood units ordered by expiry
    RequestHeap requests;            // max-heap    -> most urgent request first
    HistoryList<BloodRequest> history; // linked list -> finished / cancelled requests

    explicit BloodBank(const std::string& file = "data.json") : dataFile(file) {}

    // ---------------- helpers ----------------
    static const std::vector<std::string>& allGroups() {
        static const std::vector<std::string> g = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
        return g;
    }

    static bool isValidGroup(const std::string& g) {
        return std::find(allGroups().begin(), allGroups().end(), g) != allGroups().end();
    }

    static std::string todayString() {
        std::time_t t = std::time(nullptr);
        std::tm tmv{};
#ifdef _WIN32
        localtime_s(&tmv, &t);      // Windows
#else
        localtime_r(&t, &tmv);      // Linux / Mac
#endif
        char buf[16];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tmv);
        return buf;
    }

    static bool parseDate(const std::string& s, std::tm& out) {
        int y, m, d;
        if (s.size() != 10 || std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return false;
        if (y < 1900 || y > 2200 || m < 1 || m > 12 || d < 1 || d > 31) return false;
        out = std::tm{};
        out.tm_year = y - 1900;
        out.tm_mon = m - 1;
        out.tm_mday = d;
        out.tm_hour = 12;
        return true;
    }

    static bool isValidDate(const std::string& s) {
        std::tm tmv;
        return parseDate(s, tmv);
    }

    static long daysSince(const std::string& date) {
        std::tm a;
        if (!parseDate(date, a)) return 100000;
        std::time_t then = std::mktime(&a);
        return static_cast<long>(std::difftime(std::time(nullptr), then) / 86400.0);
    }

    // A donor may donate again 90 days after the last donation
    static bool isEligible(const Donor& d) {
        return d.lastDonation.empty() || daysSince(d.lastDonation) >= 90;
    }

    static std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
        return s;
    }

    // Can a donor of `donorGroup` give blood to a patient of `recipientGroup`?
    static bool canDonate(const std::string& donorGroup, const std::string& recipientGroup) {
        static const std::map<std::string, std::set<std::string>> table = {
            {"O-",  {"O-", "O+", "A-", "A+", "B-", "B+", "AB-", "AB+"}},
            {"O+",  {"O+", "A+", "B+", "AB+"}},
            {"A-",  {"A-", "A+", "AB-", "AB+"}},
            {"A+",  {"A+", "AB+"}},
            {"B-",  {"B-", "B+", "AB-", "AB+"}},
            {"B+",  {"B+", "AB+"}},
            {"AB-", {"AB-", "AB+"}},
            {"AB+", {"AB+"}}};
        auto it = table.find(donorGroup);
        return it != table.end() && it->second.count(recipientGroup) > 0;
    }

    static json donorJson(const Donor& d) {
        json j = toJson(d);
        j["eligible"] = isEligible(d);
        return j;
    }

    // ---------------- donors ----------------
    static bool validateDonor(const Donor& d, std::string& err) {
        if (d.name.empty()) { err = "Name is required"; return false; }
        if (!isValidGroup(d.bloodGroup)) { err = "Invalid blood group (use A+, A-, B+, B-, AB+, AB-, O+, O-)"; return false; }
        if (d.age < 18 || d.age > 65) { err = "Donor age must be between 18 and 65"; return false; }
        if (d.phone.empty()) { err = "Phone is required"; return false; }
        if (d.city.empty()) { err = "City is required"; return false; }
        if (!d.lastDonation.empty() && !isValidDate(d.lastDonation)) { err = "lastDonation must be YYYY-MM-DD"; return false; }
        return true;
    }

    bool addDonor(const json& body, Donor& out, std::string& err) {
        Donor d = donorFromJson(body);
        if (!validateDonor(d, err)) return false;
        d.id = nextDonorId++;
        donors.insert(d);
        out = d;
        return true;
    }

    bool updateDonor(int id, const json& body, Donor& out, std::string& err) {
        Donor* existing = donors.find(id);
        if (!existing) { err = "Donor not found"; return false; }
        Donor d = *existing;
        if (body.contains("name")) d.name = body["name"].get<std::string>();
        if (body.contains("bloodGroup")) d.bloodGroup = body["bloodGroup"].get<std::string>();
        if (body.contains("phone")) d.phone = body["phone"].get<std::string>();
        if (body.contains("city")) d.city = body["city"].get<std::string>();
        if (body.contains("age")) d.age = body["age"].get<int>();
        if (body.contains("lastDonation")) d.lastDonation = body["lastDonation"].get<std::string>();
        if (!validateDonor(d, err)) return false;
        *existing = d;
        out = d;
        return true;
    }

    std::vector<Donor> listDonors(const std::string& group, const std::string& city, const std::string& sortBy) {
        std::vector<Donor> list;
        for (const auto& d : donors.all()) {
            if (!group.empty() && d.bloodGroup != group) continue;
            if (!city.empty() && lower(d.city) != lower(city)) continue;
            list.push_back(d);
        }
        if (sortBy == "name")
            mergeSort(list, [](const Donor& a, const Donor& b) { return lower(a.name) < lower(b.name); });
        else if (sortBy == "age")
            mergeSort(list, [](const Donor& a, const Donor& b) { return a.age < b.age; });
        else if (sortBy == "bloodGroup")
            mergeSort(list, [](const Donor& a, const Donor& b) { return a.bloodGroup < b.bloodGroup; });
        else
            mergeSort(list, [](const Donor& a, const Donor& b) { return a.id < b.id; });
        return list;
    }

    // Eligible donors whose blood can be given to a patient with `recipientGroup`
    std::vector<Donor> compatibleDonors(const std::string& recipientGroup) {
        std::vector<Donor> list;
        for (const auto& d : donors.all())
            if (canDonate(d.bloodGroup, recipientGroup) && isEligible(d)) list.push_back(d);
        mergeSort(list, [&](const Donor& a, const Donor& b) {
            bool ea = a.bloodGroup == recipientGroup, eb = b.bloodGroup == recipientGroup;
            if (ea != eb) return ea;                      // exact match first
            return lower(a.name) < lower(b.name);
        });
        return list;
    }

    // ---------------- inventory ----------------
    bool addUnit(const json& body, BloodUnit& out, std::string& err) {
        BloodUnit u = unitFromJson(body);
        if (!isValidGroup(u.bloodGroup)) { err = "Invalid blood group"; return false; }
        if (u.quantityMl < 50 || u.quantityMl > 1000) { err = "quantityMl must be between 50 and 1000"; return false; }
        if (!isValidDate(u.expiryDate)) { err = "expiryDate must be YYYY-MM-DD"; return false; }
        if (u.expiryDate < todayString()) { err = "This blood unit is already expired"; return false; }
        u.id = nextUnitId++;
        inventory.insert(u);
        out = u;
        return true;
    }

    std::map<std::string, int> stockSummary() const {
        std::map<std::string, int> summary;
        for (const auto& g : allGroups()) summary[g] = 0;
        for (const auto& u : inventory.all()) summary[u.bloodGroup]++;
        return summary;
    }

    // ---------------- requests ----------------
    bool addRequest(const json& body, BloodRequest& out, std::string& err) {
        BloodRequest r = requestFromJson(body);
        if (r.patientName.empty()) { err = "patientName is required"; return false; }
        if (!isValidGroup(r.bloodGroup)) { err = "Invalid blood group"; return false; }
        if (r.hospital.empty()) { err = "hospital is required"; return false; }
        if (r.units < 1 || r.units > 20) { err = "units must be between 1 and 20"; return false; }
        if (r.urgency < 1 || r.urgency > 5) { err = "urgency must be between 1 and 5"; return false; }
        r.id = nextRequestId++;
        r.status = "pending";
        r.createdAt = static_cast<long long>(std::time(nullptr));
        requests.push(r);
        out = r;
        return true;
    }

    bool cancelRequest(int id, BloodRequest& out) {
        BloodRequest r;
        if (!requests.removeById(id, &r)) return false;
        r.status = "cancelled";
        history.pushFront(r);
        out = r;
        return true;
    }

    // Serve the most urgent request that can be fulfilled with the current stock
    FulfillResult fulfillNext() {
        FulfillResult res;
        if (requests.empty()) { res.message = "No pending requests."; return res; }

        std::vector<BloodRequest> skipped;
        BloodRequest r;
        while (requests.pop(r)) {
            std::vector<BloodUnit> taken = inventory.consume(r.bloodGroup, r.units);
            if (!taken.empty()) {
                r.status = "fulfilled";
                history.pushFront(r);
                res.ok = true;
                res.request = r;
                res.units = taken;
                res.message = "Request fulfilled.";
                break;
            }
            skipped.push_back(r);
        }
        for (const auto& s : skipped) requests.push(s);   // put unfulfilled ones back
        res.skipped = skipped;
        if (!res.ok) res.message = "Not enough stock for any pending request.";
        return res;
    }

    json stats() const {
        int critical = 0;
        for (const auto& r : requests.sorted()) if (r.urgency >= 4) critical++;
        return {{"donors", donors.size()},
                {"bloodUnits", inventory.size()},
                {"pendingRequests", requests.size()},
                {"criticalRequests", critical},
                {"completedRequests", history.size()}};
    }

    // ---------------- persistence (data.json) ----------------
    void save() const {
        json j;
        j["nextDonorId"] = nextDonorId;
        j["nextUnitId"] = nextUnitId;
        j["nextRequestId"] = nextRequestId;
        j["donors"] = json::array();
        for (const auto& d : donors.all()) j["donors"].push_back(toJson(d));
        j["units"] = json::array();
        for (const auto& u : inventory.all()) j["units"].push_back(toJson(u));
        j["requests"] = json::array();
        for (const auto& r : requests.sorted()) j["requests"].push_back(toJson(r));
        j["history"] = json::array();
        for (const auto& r : history.toVector()) j["history"].push_back(toJson(r));
        std::ofstream out(dataFile);
        out << j.dump(2);
    }

    bool load() {
        std::ifstream in(dataFile);
        if (!in) return false;
        json j = json::parse(in, nullptr, false);
        if (j.is_discarded() || !j.is_object()) return false;
        nextDonorId = j.value("nextDonorId", 1);
        nextUnitId = j.value("nextUnitId", 1);
        nextRequestId = j.value("nextRequestId", 1);
        for (const auto& x : j.value("donors", json::array())) donors.insert(donorFromJson(x));
        for (const auto& x : j.value("units", json::array())) inventory.insert(unitFromJson(x));
        for (const auto& x : j.value("requests", json::array())) requests.push(requestFromJson(x));
        json h = j.value("history", json::array());
        for (auto it = h.rbegin(); it != h.rend(); ++it) history.pushFront(requestFromJson(*it));  // keep newest first
        return true;
    }

    // Demo data so the app is not empty on first run
    void seedIfEmpty() {
        if (donors.size() > 0 || inventory.size() > 0) return;
        Donor d;
        std::string err;
        const char* seed[][5] = {
            {"Ali Raza", "O+", "0300-1111111", "Karachi", "2026-05-10"},
            {"Sara Khan", "A+", "0301-2222222", "Karachi", ""},
            {"Hamza Ahmed", "B+", "0302-3333333", "Lahore", "2026-10-25"},
            {"Ayesha Noor", "O-", "0303-4444444", "Islamabad", "2026-03-02"},
            {"Bilal Hussain", "AB+", "0304-5555555", "Karachi", ""}};
        int ages[] = {24, 30, 27, 35, 22};
        for (int i = 0; i < 5; i++) {
            json b = {{"name", seed[i][0]}, {"bloodGroup", seed[i][1]}, {"phone", seed[i][2]},
                      {"city", seed[i][3]}, {"lastDonation", seed[i][4]}, {"age", ages[i]}};
            addDonor(b, d, err);
        }
        BloodUnit u;
        const char* groups[] = {"O+", "O+", "A+", "B+", "O-", "AB+", "A+"};
        const char* expiry[] = {"2027-01-15", "2027-02-01", "2027-01-20", "2027-01-10", "2027-02-10", "2027-01-30", "2027-03-01"};
        for (int i = 0; i < 7; i++) {
            json b = {{"bloodGroup", groups[i]}, {"quantityMl", 450}, {"expiryDate", expiry[i]}};
            addUnit(b, u, err);
        }
        BloodRequest r;
        addRequest({{"patientName", "Imran Shah"}, {"bloodGroup", "O+"}, {"hospital", "Civil Hospital"}, {"units", 2}, {"urgency", 5}}, r, err);
        addRequest({{"patientName", "Fatima Ali"}, {"bloodGroup", "A+"}, {"hospital", "Aga Khan Hospital"}, {"units", 1}, {"urgency", 3}}, r, err);
        save();
    }

private:
    std::string dataFile;
    int nextDonorId = 1;
    int nextUnitId = 1;
    int nextRequestId = 1;
};
