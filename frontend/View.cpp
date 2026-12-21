#include "View.h"

namespace ui {
static bool hit(int x, int y, int w, int h, Action action, int index = 0) {
    Hit item{x, y, w, h, action, index};
    actions.push_back(item);
    return item.inside(app.mouseX, app.mouseY) && app.modal == Idle;
}

static void button(int x, int y, int w, const string& title, Action action, bool primary = false,
                   int index = 0) {
    bool over = hit(x, y, w, 38, action, index);
    int bg = primary ? (over ? 0xAB1939 : red) : (over ? border : white);
    box(x, y, w, 38, 9, primary ? bg : 0xD5D9E3);
    box(x + 1, y + 1, w - 2, 36, 8, bg);
    label(x + 3, y, w - 6, 38, title, 15, primary ? white : ink, 600, 1);
}

static void card(int x, int y, int w, int h) {
    box(x, y, w, h, 15, border);
    box(x + 1, y + 1, w - 2, h - 2, 14, white);
}

static void badge(int x, int y, const string& text) {
    box(x, y, 54, 28, 9, pink);
    label(x, y, 54, 28, text, 15, red, 700, 1);
}

static void sidebar() {
    box(0, 0, 200, height, 0, navy);
    drop(23, 30, 34, 0xFC536E);
    box(38, 45, 4, 14, 0, white);
    box(33, 50, 14, 4, 0, white);
    label(66, 27, 129, 41, "Blood Bank", 22, white, 700);
    label(26, 97, 155, 20, "WORKSPACE", 12, 0xA2A9C5, 600);
    for (int i = 0; i < 6; i++) {
        int y = 132 + i * 53;
        bool over = hit(14, y, 172, 44, Navigate, i);
        if (app.page == i || over) box(14, y, 172, 44, 10, app.page == i ? red : 0x2C314B);
        int colour = app.page == i ? white : 0xCDD1E4;
        int x = 30, t = y + 14;
        if (i == 0) {
            for (int j = 0; j < 4; j++)
                box(x + 10 * (j % 2), t + 10 * (j / 2), 7, 7, 2, colour);
        } else if (i == 1) {
            box(x + 5, t, 8, 8, 8, colour);
            box(x + 1, t + 10, 16, 7, 6, colour);
        } else if (i == 2)
            drop(x + 1, t - 2, 16, colour);
        else if (i == 3) {
            for (int j = 0; j < 3; j++) {
                box(x, t + 1 + j * 6, 3, 3, 1, colour);
                box(x + 6, t + 1 + j * 6, 12, 3, 1, colour);
            }
        } else if (i == 4) {
            line(x + 3, t + 14, x + 8, t + 3, colour, 2);
            line(x + 8, t + 3, x + 16, t + 13, colour, 2);
            box(x, t + 11, 6, 6, 6, colour);
            box(x + 6, t, 6, 6, 6, colour);
            box(x + 13, t + 10, 6, 6, 6, colour);
        } else {
            line(x, t + 9, x + 5, t + 9, colour, 2);
            line(x + 5, t + 9, x + 8, t + 2, colour, 2);
            line(x + 8, t + 2, x + 12, t + 15, colour, 2);
            line(x + 12, t + 15, x + 15, t + 9, colour, 2);
            line(x + 15, t + 9, x + 19, t + 9, colour, 2);
        }
        label(62, y, 121, 44, pages[i], 16, colour, app.page == i ? 600 : 400);
    }
    line(24, 573, 176, 573, 0x363B55);
    box(26, 601, 9, 9, 9, app.online ? 0x56DCB4 : 0xFC536E);
    label(44, 591, 150, 27, app.online ? "Local API online" : "API unavailable", 15, white, 600);
    label(25, 645, 165, 24, "Classroom simulation", 14, 0xAAB0CA);
}

static void inventory(bool detailed) {
    const Row names = {"A", "B", "AB", "O"};
    int top = detailed ? 111 : 244;
    int maxUnits = 1;
    for (int j = 1; j <= 8; j++)
        if (number(app.stats[j][1]) > maxUnits) maxUnits = number(app.stats[j][1]);
    for (int i = 0; i < 4; i++) {
        int x = 232 + i * 218;
        card(x, top, 202, detailed ? 213 : 156);
        label(x + 17, top + 10, 76, 34, "Type " + names[i], 17, ink, 600);
        label(x + 91, top + 10, 94, 34, app.stats[1 + i * 2][2] + " total", 14, muted, 400, 2);
        for (int j = 0; j < 2; j++) {
            int k = 1 + i * 2 + j, y = top + 49 + j * (detailed ? 77 : 49);
            const Row& record = app.stats[k];
            int n = number(record[1]);
            label(x + 17, y, 50, 23, record[0], 16, red, 700);
            label(x + 60, y, 125, 23, record[1] + (n == 1 ? " unit" : " units"), 16, ink, 600, 2);
            box(x + 17, y + 29, 168, 6, 4, paper);
            if (n) box(x + 17, y + 29, 3 + 165 * n / maxUnits, 6, 4, j ? 0xF58E9F : red);
            if (detailed)
                label(x + 17, y + 37, 174, 23, n ? "In stock" : "Out of stock", 13, n ? teal : muted, 500);
        }
    }
}

static void empty(int y, const string& title, const string& help) {
    label(245, y, 830, 34, title, 20, ink, 600, 1);
    label(245, y + 35, 830, 26, help, 15, muted, 400, 1);
}

static void queueRow(const Row& r, int y) {
    int have = number(app.stats[indexOf(groups, r[2]) + 1][1]);
    int need = number(r[3]);
    label(254, y, 87, 42, "#" + r[0], 15, muted, 600);
    label(344, y, 198, 42, r[1], 16, ink, 600);
    badge(555, y + 7, r[2]);
    label(635, y, 84, 42, r[3] + (need == 1 ? " unit" : " units"), 15);
    label(755, y, 145, 42, r[4], 15);
    bool ready = have >= need;
    box(933, y + 7, 132, 28, 9, ready ? pale : pink);
    label(933, y + 7, 132, 28, ready ? "In stock" : to_string(need - have) + " short", 14,
          ready ? teal : red, 600, 1);
}

static void overview() {
    const Row& stats = app.stats[0];
    if (stats[0] == "0" && stats[1] == "0" && stats[2] == "0" && app.events.empty())
        button(611, 29, 157, "Load sample", Sample);
    button(780, 29, 144, "+  Add donor", AddDonor);
    button(936, 29, 152, "+  New request", NewRequest, true);
    const Row titles = {"Registered donors", "Stock on hand", "Waiting requests"};
    const Row notes = {"Open directory", "Largest stock: " + stats[4], units(stats[3]) + " requested"};
    int links[] = {Donors, Stock, Requests};
    for (int i = 0; i < 3; i++) {
        int x = 232 + i * 291;
        bool over = hit(x, 100, 274, 122, Navigate, links[i]);
        card(x, 100, 274, 122);
        label(x + 19, 113, 225, 22, titles[i], 16, muted, 500);
        label(x + 19, 135, 222, 48, (i == 1 ? units(stats[i]) : stats[i]), 31, ink, 700);
        label(x + 19, 183, 240, 23, notes[i], 14, over ? red : muted, 500);
        label(x + 224, 111, 30, 28, ">", 19, red, 600, 1);
    }
    inventory(false);
    card(232, 422, 856, 221);
    label(254, 436, 400, 37, "Next in line", 20, ink, 700);
    button(918, 435, 148, "View queue", Navigate, false, Requests);
    if (app.requests.empty())
        empty(512, "No requests waiting", "Select New request to add the first case.");
    for (size_t i = 0; i < app.requests.size() && i < 3; i++) {
        int y = 484 + int(i) * 49;
        line(254, y - 4, 1066, y - 4, border);
        queueRow(app.requests[i], y);
    }
}

static void pageControls(int count, int perPage) {
    if (!count) return;
    int last = app.offset + perPage;
    if (last > count) last = count;
    label(254, 589, 330, 38,
          to_string(app.offset + 1) + " - " + to_string(last) + " of " + to_string(count), 15, muted);
    if (app.offset > 0) button(820, 589, 116, "Previous", Previous);
    if (last < count) button(948, 589, 118, "Next", Next);
}

static void directory() {
    button(935, 29, 153, "+  Add donor", AddDonor, true);
    button(232, 101, 150, "Search / sort", Filter);
    button(394, 101, 90, "Clear", Reset);
    string term = app.query[0].empty() ? "All names" : app.query[0];
    label(500, 101, 580, 38, term + "    /    " + app.query[1] + " groups    /    By " + app.query[2], 15,
          muted);
    card(232, 158, 856, 485);
    const Row names = {"ID", "DONOR", "GROUP", "PHONE", "CENTRE", "ACTIONS"};
    int col[] = {250, 324, 504, 590, 744, 857};
    for (int i = 0; i < 6; i++)
        label(col[i], 165, 120, 44, names[i], 13, muted, 600);
    if (app.donors.empty()) empty(330, "No matching donors", "Add a donor or clear the search filters.");
    for (int i = 0; i < 7 && i + app.offset < int(app.donors.size()); i++) {
        int y = 209 + 52 * i, k = i + app.offset;
        const Row& r = app.donors[k];
        line(250, y, 1070, y, border);
        label(col[0], y, 70, 52, "#" + r[0], 14, muted);
        label(col[1], y, 172, 52, r[1], 15, ink, 600);
        badge(col[2], y + 12, r[2]);
        label(col[3], y, 150, 52, r[3], 15);
        label(col[4], y, 110, 52, r[4], 14);
        button(857, y + 7, 52, "Edit", Edit, false, k);
        button(915, y + 7, 74, "Donate", Donate, false, k);
        button(995, y + 7, 79, "Remove", Remove, false, k);
    }
    pageControls(int(app.donors.size()), 7);
}

static void stock() {
    button(928, 29, 160, "+  Receive stock", Receive, true);
    inventory(true);
    card(232, 346, 856, 106);
    label(254, 360, 660, 34, "Last stock receipt", 18, ink, 600);
    bool undo = app.stats.size() > 9;
    string info =
        undo ? units(app.stats[9][1]) + " of " + app.stats[9][0] : "No receipt available to undo.";
    label(254, 396, 640, 31, info, 16, muted);
    if (undo) button(916, 379, 150, "Undo receipt", Undo);
    card(232, 474, 856, 169);
    label(254, 488, 500, 32, "Recent activity", 19, ink, 600);
    if (app.events.empty())
        label(254, 527, 780, 33, "Stock changes and donations will appear here.", 16, muted);
    for (int i = 0; i < 3 && i < int(app.events.size()); i++) {
        int y = 528 + i * 34;
        label(254, y, 175, 30, app.events[i][0], 14, muted);
        label(432, y, 210, 30, app.events[i][1], 15, ink, 600);
        label(652, y, 408, 30, app.events[i][2], 15);
    }
}

static void queue() {
    button(925, 29, 163, "+  New request", NewRequest, true);
    if (!app.requests.empty()) {
        label(232, 101, 515, 38, "First in line:   #" + app.requests[0][0] + "   " + app.requests[0][1], 17,
              ink, 600);
        button(767, 101, 150, "Cancel first", CancelRequest);
        button(929, 101, 159, "Fill first", Fill, true);
    }
    card(232, 158, 856, 485);
    if (app.requests.empty())
        empty(318, "Queue is clear", "New requests are processed in the order they arrive.");
    else {
        int x[] = {254, 344, 555, 635, 755, 933};
        const Row headers = {"ID", "CASE LABEL", "GROUP", "QUANTITY", "CENTRE", "CURRENT STOCK"};
        for (int i = 0; i < 6; i++)
            label(x[i], 165, 140, 44, headers[i], 13, muted, 600);
        for (int i = 0; i < 7 && i + app.offset < int(app.requests.size()); i++) {
            int y = 209 + i * 52;
            line(250, y, 1070, y, border);
            queueRow(app.requests[app.offset + i], y + 5);
        }
        pageControls(int(app.requests.size()), 7);
    }
}

static void activity() {
    card(232, 100, 856, 543);
    label(253, 111, 160, 35, "LOCAL TIME", 13, muted, 600);
    label(437, 111, 210, 35, "EVENT", 13, muted, 600);
    label(646, 111, 400, 35, "DETAILS", 13, muted, 600);
    if (app.events.empty()) empty(298, "No activity yet", "Changes are recorded here automatically.");
    for (int i = 0; i < 10 && app.offset + i < int(app.events.size()); i++) {
        int y = 150 + i * 42;
        const Row& r = app.events[app.offset + i];
        line(252, y, 1067, y, border);
        label(253, y, 180, 42, r[0], 15, muted);
        label(437, y, 204, 42, r[1], 15, ink, 600);
        label(646, y, 420, 42, r[2], 15);
    }
    pageControls(int(app.events.size()), 10);
}

static void routes() {
    button(926, 29, 162, "Change route", Directions, true);
    card(232, 100, 856, 358);
    const Row& path = app.route[0];
    int x[] = {355, 355, 790, 600, 983, 594, 600};
    int y[] = {253, 390, 246, 390, 246, 160, 273};
    for (const auto& e : roads) {
        int a = e[0], b = e[1];
        int i = indexOf(path, centres[a]), j = indexOf(path, centres[b]);
        bool inPath = i >= 0 && j >= 0 && (i == j + 1 || j == i + 1);
        line(x[a], y[a], x[b], y[b], inPath ? red : 0xCFD4E2, inPath ? 4 : 2);
    }
    for (int i = 0; i < 7; i++) {
        bool active = indexOf(path, centres[i]) >= 0;
        box(x[i] - 64, y[i] - 20, 128, 40, 18, active ? red : 0xE9ECF4);
        label(x[i] - 63, y[i] - 20, 126, 40, centres[i], 16, active ? white : ink, 600, 1);
    }
    card(232, 477, 856, 166);
    label(256, 489, 800, 28,
          "Fewest connections  /  " + to_string(path.size() - 1) + (path.size() == 2 ? " link" : " links"),
          15, muted, 600);
    label(256, 519, 802, 35, join(path, "   >   "), 21, ink, 600);
    label(256, 565, 790, 22, "Connected centres in visiting order", 14, muted, 600);
    label(256, 590, 804, 32, join(app.route[1], "   /   "), 16, ink);
}

void draw() {
    actions.clear();
    box(0, 0, width, height, 0, paper);
    sidebar();
    label(232, 17, 370, 44, pages[app.page], 30, ink, 700);
    const Row subtitles = {"Current stock and upcoming requests",
                           "Search by name, phone, centre or #ID.",
                           "Bars compare each group with the largest stock.",
                           "Only the first case can be filled or cancelled.",
                           "Illustrative Karachi network. Links represent connections, not distance.",
                           "Latest 500 changes, newest first."};
    label(233, 59, 660, 25, subtitles[app.page], 15, muted);
    if (app.online) {
        switch (app.page) {
        case Home:
            overview();
            break;
        case Donors:
            directory();
            break;
        case Stock:
            stock();
            break;
        case Requests:
            queue();
            break;
        case Routes:
            routes();
            break;
        case History:
            activity();
            break;
        }
    } else
        empty(273, "Cannot reach the server", "Check that the server is running, then select Refresh.");
    label(233, 652, 721, 38, app.notice, 15, app.error ? red : teal, 500);
    button(982, 652, 106, "Refresh", Refresh);
    if (app.modal == Idle) return;
    shade();
    actions.clear();
    int y = panelTop(), bottom = height - y;
    card(317, y, 486, bottom - y);
    label(345, y + 16, 420, 39, app.heading, 23, ink, 700);
    label(345, y + 54, 430, 26, app.prompt, 15, muted);
    for (int i = 0; i < int(app.fields.size()); i++)
        label(345, y + 87 + i * 74, 428, 23, app.fields[i].label, 15, ink, 600);
    label(345, bottom - 99, 432, 35, app.issue, 14, red, 600);
    button(479, bottom - 57, 112, "Cancel", Dismiss);
    button(603, bottom - 57, 172, app.submit, Submit, true);
}
}
