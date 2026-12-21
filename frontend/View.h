#pragma once
#include "../shared/Types.h"

namespace ui {
constexpr int width = 1120, height = 700;
constexpr int ink = 0x202339, muted = 0x626A80, red = 0xC92849, white = 0xFFFFFF;
constexpr int pink = 0xFDE9ED, border = 0xE1E4EC, paper = 0xF5F6FA;
constexpr int teal = 0x107260, pale = 0xE3F5EF, navy = 0x191D33;
enum Page { Home, Donors, Stock, Requests, Routes, History };
enum Action {
    Idle,
    Navigate,
    Refresh,
    Previous,
    Next,
    AddDonor,
    Edit,
    Remove,
    Donate,
    Filter,
    Reset,
    Receive,
    Undo,
    NewRequest,
    Fill,
    CancelRequest,
    Directions,
    Sample,
    Submit,
    Dismiss
};
struct Hit {
    int x, y, w, h;
    Action action;
    int index;
    bool inside(int a, int b) const { return a >= x && a < x + w && b >= y && b < y + h; }
};

struct Field {
    string label, value;
    Row options;
};

struct Screen {
    Page page = Home;
    int offset = 0;
    Rows stats, donors, requests, events, route;
    Row query = {"", "All", "ID"}, trip = {"Clifton", "Malir"};
    string notice = "Use fictional records only.";
    bool error = false, online = false;
    Action modal = Idle;
    string heading, prompt, issue, submit, endpoint;
    vector<Field> fields;
    int mouseX = -1, mouseY = -1;
};

inline Screen app;
inline vector<Hit> actions;
inline const Row pages = {"Overview", "Donors", "Blood stock", "Requests", "Centre routes", "Activity"};
inline int panelTop() {
    return 350 - (188 + int(app.fields.size()) * 74) / 2;
}
void box(int x, int y, int w, int h, int radius, int colour);
void line(int x1, int y1, int x2, int y2, int colour, int thickness = 1);
void label(int x, int y, int w, int h, const string& text, int size, int colour = ink, int weight = 400,
           int align = 0);
void drop(int x, int y, int size, int colour);
void shade();
inline string units(const string& n) {
    return n + (n == "1" ? " unit" : " units");
}
void draw();
void refresh();
void act(Action action, int index = 0);
void showFields();
void hideFields();
void readFields();
}
