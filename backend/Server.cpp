#include "../shared/Http.h"
#include "Bank.h"
#include <iostream>
#include <memory>
#include <cstdlib>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

using bank::Bank;
const string dataFile = "blood-bank.db";
static std::unique_ptr<Bank> current(new Bank);

static Reply api(const string& method, const string& path, const Row& fields) {
    if (method == "GET" || path == "/api/route" || path == "/api/donors/search")
        return current->handle(method, path, fields);
    string before = current->snapshot();
    Reply reply = current->handle(method, path, fields);
    if (reply.ok() && !current->save(dataFile)) {
        current.reset(new Bank);
        if (!current->restore(before)) std::abort();
        return message(500, "Cannot save here. Use a writable folder.");
    }
    return reply;
}

int main(int argc, char** argv) {
#ifdef _WIN32
    HANDLE parent = nullptr;
    if (argc == 3 && string(argv[1]) == "--parent") {
        parent = OpenProcess(SYNCHRONIZE, FALSE, DWORD(std::strtoul(argv[2], nullptr, 10)));
        if (!parent) return 4;
    }
#else
    (void)argc;
    (void)argv;
#endif
    if (!http::start() || !http::openServer()) {
        std::cerr << "Cannot start the local API on port " << port << ".\n";
        return 2;
    }
    if (!current->load(dataFile)) {
        std::cerr << "Cannot read blood-bank.db. Your file has been left unchanged.\n";
        return 3;
    }
    std::cout << "Blood Bank API listening on 127.0.0.1:" << port << std::endl;
    while (true) {
#ifdef _WIN32
        if (parent && WaitForSingleObject(parent, 0) != WAIT_TIMEOUT) break;
#endif
        http::serveOne(api);
    }
    http::closeServer();
    http::stop();
#ifdef _WIN32
    if (parent) CloseHandle(parent);
#endif
}
