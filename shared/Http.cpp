#include "Http.h"
#include <cctype>
#include <sstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
using Socket = SOCKET;
constexpr Socket invalid = INVALID_SOCKET;
static void release(Socket s) {
    closesocket(s);
}
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
constexpr Socket invalid = -1;
static void release(Socket s) {
    close(s);
}
#endif

namespace http {
static Socket listener = invalid;
static const string host = "127.0.0.1:" + to_string(port);

bool start() {
#ifdef _WIN32
    WSADATA info;
    return WSAStartup(MAKEWORD(2, 2), &info) == 0;
#else
    return true;
#endif
}
void stop() {
#ifdef _WIN32
    WSACleanup();
#endif
}

static sockaddr_in local() {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

static void deadlines(Socket s) {
#ifdef _WIN32
    DWORD timeout = 3000;
#else
    timeval timeout{3, 0};
#endif
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof timeout);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof timeout);
}

static bool sendAll(Socket s, const string& bytes) {
    size_t offset = 0;
    while (offset < bytes.size()) {
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags = MSG_NOSIGNAL;
#endif
        int n = send(s, bytes.data() + offset, int(bytes.size() - offset), flags);
        if (n <= 0) return false;
        offset += n;
    }
    return true;
}

struct Packet {
    string first, body, address;
    bool app = false;
};

static bool readPacket(Socket s, Packet& p, int limit) {
    string buffer;
    char block[4096];
    while (buffer.find("\r\n\r\n") == string::npos) {
        int n = recv(s, block, sizeof block, 0);
        if (n <= 0) return false;
        buffer.append(block, n);
        if (buffer.size() > 16384) return false;
    }
    size_t end = buffer.find("\r\n\r\n");
    std::istringstream headers(buffer.substr(0, end));
    if (!std::getline(headers, p.first)) return false;
    if (!p.first.empty() && p.first.back() == '\r') p.first.pop_back();
    string line;
    int length = 0;
    bool specified = false;
    while (std::getline(headers, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto colon = line.find(':');
        if (colon == string::npos) return false;
        string key = line.substr(0, colon), value = trim(line.substr(colon + 1));
        for (char& c : key)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        if (key == "content-length") {
            if (specified || (length = number(value, limit)) < 0) return false;
            specified = true;
        }
        if (key == "transfer-encoding" || key == "origin") return false;
        if (key == "host") p.address = value;
        if (key == "x-blood-bank" && value == "1") p.app = true;
    }
    p.body = buffer.substr(end + 4);
    while (int(p.body.size()) < length) {
        int n = recv(s, block, sizeof block, 0);
        if (n <= 0) return false;
        p.body.append(block, n);
    }
    return int(p.body.size()) == length;
}

static string payload(const string& body) {
    return "Content-Type: text/tab-separated-values; charset=utf-8\r\n"
           "Cache-Control: no-store\r\nConnection: close\r\nContent-Length: " +
           to_string(body.size()) + "\r\n\r\n" + body;
}

Reply call(const string& method, const string& path, const Row& fields) {
    for (const auto& field : fields)
        if (!printable(field)) return message(400, "Use single-line English text.");
    Socket s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == invalid) return message(503, "Cannot open a socket.");
    deadlines(s);
    sockaddr_in a = local();
    string request = method + " " + path + " HTTP/1.1\r\nHost: " + host + "\r\nX-Blood-Bank: 1\r\n" +
                     payload(join(fields));
    Packet response;
    bool ok =
        connect(s, (sockaddr*)&a, sizeof a) == 0 && sendAll(s, request) && readPacket(s, response, 256000);
    release(s);
    if (!ok) return message(503, "Local server unavailable. Check the server and refresh.");
    Row line = split(response.first, ' ');
    if (line.size() < 2 || !response.app || number(line[1], 599) < 100)
        return message(502, "Unexpected server response.");
    Rows rows;
    std::istringstream body(response.body);
    string row;
    while (std::getline(body, row))
        rows.push_back(split(row));
    return {number(line[1]), rows};
}

bool openServer() {
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == invalid) return false;
    int yes = 1;
#ifdef _WIN32
    setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&yes, sizeof yes);
#else
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
#endif
    sockaddr_in a = local();
    if (bind(listener, (sockaddr*)&a, sizeof a) != 0 || listen(listener, 12) != 0) {
        closeServer();
        return false;
    }
    return true;
}

void serveOne(Reply (*handle)(const string&, const string&, const Row&)) {
    fd_set ready;
    FD_ZERO(&ready);
    FD_SET(listener, &ready);
    timeval timeout{0, 200000};
    if (select(int(listener) + 1, &ready, nullptr, nullptr, &timeout) <= 0) return;
    Socket s = accept(listener, nullptr, nullptr);
    if (s == invalid) return;
    deadlines(s);
    Packet p;
    Reply result = message(400, "Invalid HTTP request.");
    if (readPacket(s, p, 1024)) {
        Row line = split(p.first, ' ');
        if (!p.app || p.address != host)
            result = message(403, "Local app header and host required.");
        else if (line.size() == 3 && line[2] == "HTTP/1.1") {
            Row fields = p.body.empty() ? Row{} : split(p.body);
            result = handle(line[0], line[1], fields);
        }
    }
    string body;
    for (const Row& row : result.rows)
        body += join(row) + "\n";
    string status = result.status == 201 ? "Created" : result.ok() ? "OK" : "Error";
    sendAll(s, "HTTP/1.1 " + to_string(result.status) + " " + status + "\r\nX-Blood-Bank: 1\r\n" +
                   payload(body));
    release(s);
}

void closeServer() {
    if (listener != invalid) release(listener);
    listener = invalid;
}
}
