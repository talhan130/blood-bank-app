#pragma once
// Models.h - plain data structures used by the whole backend
#include <string>
#include "json.hpp"

using json = nlohmann::json;

struct Donor {
    int id = 0;
    std::string name;
    std::string bloodGroup;     // A+, A-, B+, B-, AB+, AB-, O+, O-
    std::string phone;
    std::string city;
    std::string lastDonation;   // YYYY-MM-DD or empty
    int age = 0;
};

struct BloodUnit {
    int id = 0;
    std::string bloodGroup;
    int quantityMl = 450;
    std::string expiryDate;     // YYYY-MM-DD
};

struct BloodRequest {
    int id = 0;
    std::string patientName;
    std::string bloodGroup;
    std::string hospital;
    std::string status = "pending";   // pending | fulfilled | cancelled
    int units = 1;
    int urgency = 1;                  // 1 (low) .. 5 (critical)
    long long createdAt = 0;          // unix time
};

// ---------- JSON conversion helpers ----------
inline json toJson(const Donor& d) {
    return {{"id", d.id}, {"name", d.name}, {"bloodGroup", d.bloodGroup},
            {"phone", d.phone}, {"city", d.city}, {"age", d.age},
            {"lastDonation", d.lastDonation}};
}

inline json toJson(const BloodUnit& u) {
    return {{"id", u.id}, {"bloodGroup", u.bloodGroup},
            {"quantityMl", u.quantityMl}, {"expiryDate", u.expiryDate}};
}

inline json toJson(const BloodRequest& r) {
    return {{"id", r.id}, {"patientName", r.patientName}, {"bloodGroup", r.bloodGroup},
            {"hospital", r.hospital}, {"status", r.status}, {"units", r.units},
            {"urgency", r.urgency}, {"createdAt", r.createdAt}};
}

inline Donor donorFromJson(const json& j) {
    Donor d;
    d.id = j.value("id", 0);
    d.name = j.value("name", "");
    d.bloodGroup = j.value("bloodGroup", "");
    d.phone = j.value("phone", "");
    d.city = j.value("city", "");
    d.age = j.value("age", 0);
    d.lastDonation = j.value("lastDonation", "");
    return d;
}

inline BloodUnit unitFromJson(const json& j) {
    BloodUnit u;
    u.id = j.value("id", 0);
    u.bloodGroup = j.value("bloodGroup", "");
    u.quantityMl = j.value("quantityMl", 450);
    u.expiryDate = j.value("expiryDate", "");
    return u;
}

inline BloodRequest requestFromJson(const json& j) {
    BloodRequest r;
    r.id = j.value("id", 0);
    r.patientName = j.value("patientName", "");
    r.bloodGroup = j.value("bloodGroup", "");
    r.hospital = j.value("hospital", "");
    r.status = j.value("status", "pending");
    r.units = j.value("units", 1);
    r.urgency = j.value("urgency", 1);
    r.createdAt = j.value("createdAt", 0LL);
    return r;
}
