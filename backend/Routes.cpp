#include "Bank.h"

namespace bank {
static void visit(int site, const vector<int> links[], bool seen[], Row& network) {
    seen[site] = true;
    network.push_back(centres[site]);
    for (int next : links[site])
        if (!seen[next]) visit(next, links, seen, network);
}

Reply route(const Row& fields) {
    if (fields.size() != 2) return message(400, "Choose two centres.");
    int from = indexOf(centres, fields[0]), to = indexOf(centres, fields[1]);
    if (from < 0 || to < 0) return message(400, "Unknown centre.");
    vector<int> links[7];
    for (const auto& edge : roads) {
        links[edge[0]].push_back(edge[1]);
        links[edge[1]].push_back(edge[0]);
    }
    int queue[7], front = 0, rear = 0, parent[7];
    bool seen[7] = {};
    queue[rear++] = from;
    parent[from] = -1;
    seen[from] = true;
    while (front < rear) {
        int site = queue[front++];
        for (int next : links[site]) {
            if (seen[next]) continue;
            seen[next] = true;
            parent[next] = site;
            queue[rear++] = next;
        }
    }
    if (!seen[to]) return message(404, "No route connects these centres.");
    Row path, network;
    int reverse[7], length = 0;
    for (int i = to; i != -1; i = parent[i])
        reverse[length++] = i;
    while (length > 0)
        path.push_back(centres[reverse[--length]]);
    bool visited[7] = {};
    visit(from, links, visited, network);
    return {200, {path, network}};
}
}
