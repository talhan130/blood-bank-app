// main.cpp - REST API for the Blood Bank app (HTTP routing only; logic is in BloodBank.h)
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00   // Windows 10+ (needed by httplib on MinGW)
#endif
#endif

#include <cstdlib>
#include <functional>
#include <iostream>
#include <mutex>

#include "httplib.h"
#include "BloodBank.h"

using httplib::Request;
using httplib::Response;

static void sendJson(Response& res, const json& body, int status = 200) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

static void sendError(Response& res, int status, const std::string& message) {
    sendJson(res, {{"error", message}}, status);
}

// Parses the request body. Returns false (and sends a 400) if it is not valid JSON.
static bool parseBody(const Request& req, Response& res, json& out) {
    out = json::parse(req.body, nullptr, false);
    if (out.is_discarded() || !out.is_object()) {
        sendError(res, 400, "Request body must be a valid JSON object");
        return false;
    }
    return true;
}

int main() {
    const char* portEnv = std::getenv("PORT");
    int port = portEnv ? std::atoi(portEnv) : 8080;

    BloodBank bank("data.json");
    bank.load();
    bank.seedIfEmpty();

    std::mutex mtx;   // the server is multi-threaded, so protect the shared data structures
    httplib::Server svr;

    // CORS: lets the React app (another port) call this API
    svr.set_default_headers({{"Access-Control-Allow-Origin", "*"},
                             {"Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"},
                             {"Access-Control-Allow-Headers", "Content-Type"}});
    svr.Options(R"(.*)", [](const Request&, Response& res) { res.status = 204; });

    // Wraps a handler: locks the mutex and catches any unexpected error
    auto guarded = [&](std::function<void(const Request&, Response&)> fn) {
        return [&mtx, fn](const Request& req, Response& res) {
            std::lock_guard<std::mutex> lock(mtx);
            try {
                fn(req, res);
            } catch (const std::exception& e) {
                sendError(res, 400, std::string("Invalid input: ") + e.what());
            }
        };
    };

    // ---------- health & stats ----------
    svr.Get("/api/health", guarded([&](const Request&, Response& res) {
        sendJson(res, {{"status", "ok"}});
    }));

    svr.Get("/api/stats", guarded([&](const Request&, Response& res) {
        sendJson(res, bank.stats());
    }));

    // ---------- donors ----------
    svr.Get("/api/donors", guarded([&](const Request& req, Response& res) {
        std::string group = req.has_param("group") ? req.get_param_value("group") : "";
        std::string city = req.has_param("city") ? req.get_param_value("city") : "";
        std::string sort = req.has_param("sort") ? req.get_param_value("sort") : "id";
        json arr = json::array();
        for (const auto& d : bank.listDonors(group, city, sort)) arr.push_back(BloodBank::donorJson(d));
        sendJson(res, arr);
    }));

    svr.Post("/api/donors", guarded([&](const Request& req, Response& res) {
        json body;
        if (!parseBody(req, res, body)) return;
        Donor d;
        std::string err;
        if (!bank.addDonor(body, d, err)) return sendError(res, 400, err);
        bank.save();
        sendJson(res, BloodBank::donorJson(d), 201);
    }));

    svr.Get(R"(/api/donors/(\d+))", guarded([&](const Request& req, Response& res) {
        Donor* d = bank.donors.find(std::stoi(req.matches[1]));
        if (!d) return sendError(res, 404, "Donor not found");
        sendJson(res, BloodBank::donorJson(*d));
    }));

    svr.Put(R"(/api/donors/(\d+))", guarded([&](const Request& req, Response& res) {
        json body;
        if (!parseBody(req, res, body)) return;
        Donor d;
        std::string err;
        if (!bank.updateDonor(std::stoi(req.matches[1]), body, d, err))
            return sendError(res, err == "Donor not found" ? 404 : 400, err);
        bank.save();
        sendJson(res, BloodBank::donorJson(d));
    }));

    svr.Delete(R"(/api/donors/(\d+))", guarded([&](const Request& req, Response& res) {
        if (!bank.donors.remove(std::stoi(req.matches[1]))) return sendError(res, 404, "Donor not found");
        bank.save();
        sendJson(res, {{"message", "Donor deleted"}});
    }));

    // Eligible donors who can give blood to the given recipient group
    svr.Get("/api/compatible-donors", guarded([&](const Request& req, Response& res) {
        std::string group = req.has_param("group") ? req.get_param_value("group") : "";
        if (!BloodBank::isValidGroup(group)) return sendError(res, 400, "Query param 'group' must be a valid blood group");
        json arr = json::array();
        for (const auto& d : bank.compatibleDonors(group)) arr.push_back(BloodBank::donorJson(d));
        sendJson(res, arr);
    }));

    // ---------- inventory ----------
    svr.Get("/api/inventory", guarded([&](const Request& req, Response& res) {
        std::string group = req.has_param("group") ? req.get_param_value("group") : "";
        json arr = json::array();
        for (const auto& u : bank.inventory.all())            // already sorted by expiry (BST in-order)
            if (group.empty() || u.bloodGroup == group) arr.push_back(toJson(u));
        sendJson(res, arr);
    }));

    svr.Get("/api/inventory/summary", guarded([&](const Request&, Response& res) {
        json arr = json::array();
        for (const auto& kv : bank.stockSummary()) arr.push_back({{"bloodGroup", kv.first}, {"units", kv.second}});
        sendJson(res, arr);
    }));

    svr.Post("/api/inventory", guarded([&](const Request& req, Response& res) {
        json body;
        if (!parseBody(req, res, body)) return;
        BloodUnit u;
        std::string err;
        if (!bank.addUnit(body, u, err)) return sendError(res, 400, err);
        bank.save();
        sendJson(res, toJson(u), 201);
    }));

    svr.Post("/api/inventory/remove-expired", guarded([&](const Request&, Response& res) {
        int n = bank.inventory.removeExpired(BloodBank::todayString());
        bank.save();
        sendJson(res, {{"removed", n}});
    }));

    svr.Delete(R"(/api/inventory/(\d+))", guarded([&](const Request& req, Response& res) {
        if (!bank.inventory.removeById(std::stoi(req.matches[1]))) return sendError(res, 404, "Blood unit not found");
        bank.save();
        sendJson(res, {{"message", "Blood unit removed"}});
    }));

    // ---------- requests ----------
    svr.Get("/api/requests", guarded([&](const Request&, Response& res) {
        json arr = json::array();
        for (const auto& r : bank.requests.sorted()) arr.push_back(toJson(r));   // most urgent first
        sendJson(res, arr);
    }));

    svr.Post("/api/requests", guarded([&](const Request& req, Response& res) {
        json body;
        if (!parseBody(req, res, body)) return;
        BloodRequest r;
        std::string err;
        if (!bank.addRequest(body, r, err)) return sendError(res, 400, err);
        bank.save();
        sendJson(res, toJson(r), 201);
    }));

    svr.Post("/api/requests/fulfill-next", guarded([&](const Request&, Response& res) {
        FulfillResult result = bank.fulfillNext();
        bank.save();
        json skipped = json::array();
        for (const auto& s : result.skipped) skipped.push_back(toJson(s));
        json units = json::array();
        for (const auto& u : result.units) units.push_back(toJson(u));
        json out = {{"ok", result.ok}, {"message", result.message}, {"skipped", skipped}, {"unitsUsed", units}};
        if (result.ok) out["request"] = toJson(result.request);
        sendJson(res, out);   // 200 either way; the UI reads "ok"
    }));

    svr.Delete(R"(/api/requests/(\d+))", guarded([&](const Request& req, Response& res) {
        BloodRequest r;
        if (!bank.cancelRequest(std::stoi(req.matches[1]), r)) return sendError(res, 404, "Pending request not found");
        bank.save();
        sendJson(res, toJson(r));
    }));

    svr.Get("/api/history", guarded([&](const Request&, Response& res) {
        json arr = json::array();
        for (const auto& r : bank.history.toVector()) arr.push_back(toJson(r));
        sendJson(res, arr);
    }));

    // Serve the built React app (backend/public) so frontend + API live on ONE address
    if (svr.set_mount_point("/", "./public")) {
        std::cout << "Serving frontend from ./public" << std::endl;
    }

    svr.set_error_handler([](const Request&, Response& res) {
        if (res.body.empty()) sendError(res, res.status, "Route not found");
    });

    std::cout << "Blood Bank API running on http://localhost:" << port << std::endl;
    if (!svr.listen("0.0.0.0", port)) {
        std::cerr << "Could not start server on port " << port << " (is it already in use?)" << std::endl;
        return 1;
    }
    return 0;
}
