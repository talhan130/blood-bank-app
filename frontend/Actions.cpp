#include "View.h"
#include "../shared/Http.h"

namespace ui {
using http::call;

static bool fetch(Rows& dest, const string& path, const Row& body = {}) {
    Reply r = call(body.empty() ? "GET" : "POST", "/api/" + path, body);
    if (!r.ok()) {
        app.notice = r.message();
        app.error = true;
        app.online = false;
        return false;
    }
    dest = r.rows;
    return true;
}

void refresh() {
    app.online = true;
    if (!fetch(app.stats, "overview")) return;
    if ((app.page == Home || app.page == Requests) && !fetch(app.requests, "requests")) return;
    if ((app.page == Home || app.page == Stock || app.page == History) && !fetch(app.events, "history"))
        return;
    if (app.page == Donors && !fetch(app.donors, "donors/search", app.query)) return;
    if (app.page == Routes && !fetch(app.route, "route", app.trip)) return;
    int count = int(app.page == History  ? app.events.size()
                    : app.page == Donors ? app.donors.size()
                                         : app.requests.size());
    if (app.offset >= count) app.offset = 0;
}

static void closeForm() {
    hideFields();
    app.modal = Idle;
    app.issue.clear();
    app.fields.clear();
}

static void form(Action kind, const string& title, const string& help, const string& button,
                 const string& path, const vector<Field>& fields = {}) {
    app.modal = kind;
    app.heading = title;
    app.prompt = help;
    app.submit = button;
    app.endpoint = path;
    app.fields = fields;
    app.issue.clear();
    showFields();
}

static void submit() {
    readFields();
    Row values;
    for (const auto& field : app.fields)
        values.push_back(trim(field.value));
    Action a = app.modal;
    if (a == Filter || a == Directions) {
        if (a == Filter)
            app.query = values;
        else
            app.trip = values;
        app.notice = a == Filter ? "Search updated." : "Route updated.";
    } else {
        if (a == Undo) values = app.stats[9];
        string method = (a == Remove || a == CancelRequest) ? "DELETE" : a == Edit ? "PUT" : "POST";
        Reply r = call(method, "/api/" + app.endpoint, values);
        if (!r.ok()) {
            app.issue = r.message();
            return;
        }
        if (a == AddDonor || a == Edit) {
            app.query = {"", "All", "ID"};
            app.notice = "Saved donor #" + r.rows[0][0] + "   " + r.rows[0][1];
        } else if (a == NewRequest)
            app.notice = "Request #" + r.rows[0][0] + " added to the queue.";
        else
            app.notice = r.message();
    }
    closeForm();
    app.offset = 0;
    app.error = false;
    refresh();
}

void act(Action action, int index) {
    if (app.modal != Idle) {
        if (action == Dismiss)
            closeForm();
        else if (action == Submit)
            submit();
        return;
    }
    if (action == Navigate || action == Refresh || action == Previous || action == Next ||
        action == Reset) {
        int step = app.page == History ? 10 : 7;
        if (action == Navigate) app.page = Page(index);
        if (action == Reset) app.query = {"", "All", "ID"};
        if (action == Next)
            app.offset += step;
        else if (action == Previous)
            app.offset = app.offset < step ? 0 : app.offset - step;
        else if (action != Refresh)
            app.offset = 0;
        app.error = false;
        app.notice = action == Refresh ? "Records refreshed." : "Use fictional records only.";
        refresh();
        return;
    }
    if (!app.online) return;
    if (action == AddDonor || action == Edit) {
        bool edit = action == Edit;
        Row d = edit ? app.donors[index] : Row{"", "", "A+", "", "Clifton"};
        form(action, edit ? "Edit donor #" + d[0] : "Add donor",
             "Use a fictional name and a unique phone number.", "Save donor",
             edit ? "donors/" + d[0] : "donors",
             {{"Full name", d[1], {}},
              {"Blood group", d[2], groups},
              {"Phone (7 to 15 digits)", d[3], {}},
              {"Centre", d[4], centres}});
    } else if (action == Filter) {
        Row choices = groups;
        choices.insert(choices.begin(), "All");
        form(action, "Find donors", "Leave the search box empty to include every donor.", "Apply", "",
             {{"Name, phone, centre or #ID", app.query[0], {}},
              {"Blood group", app.query[1], choices},
              {"Order by", app.query[2], orders}});
    } else if (action == Remove || action == Donate) {
        const Row& d = app.donors[index];
        string path = "donors/" + d[0];
        if (action == Remove)
            form(action, "Remove donor #" + d[0] + "?", d[1] + " will leave the directory.", "Remove",
                 path);
        else
            form(action, "Record one " + d[2] + " unit?", "Donor #" + d[0] + "   " + d[1], "Record unit",
                 path + "/donate");
    } else if (action == Receive) {
        form(action, "Receive stock", "Add units received outside the donor directory.", "Add stock",
             "stock", {{"Blood group", "A+", groups}, {"Units (1 to 999)", "1", {}}});
    } else if (action == Undo) {
        const Row& receipt = app.stats[9];
        form(action, "Undo last receipt?",
             "Remove " + units(receipt[1]) + " of " + receipt[0] + " from stock.", "Undo receipt",
             "stock/undo");
    } else if (action == NewRequest) {
        form(action, "New blood request", "The case will join the end of the queue.", "Add request",
             "requests",
             {{"Case label", "", {}},
              {"Blood group", "A+", groups},
              {"Units (1 to 20)", "1", {}},
              {"Destination centre", "Clifton", centres}});
    } else if (action == Fill || action == CancelRequest) {
        const Row& r = app.requests[0];
        string path = "requests/" + r[0];
        string caption = r[1] + "   /   " + units(r[3]) + " of " + r[2];
        if (action == Fill)
            form(action, "Fill request #" + r[0] + "?", caption, "Issue stock", path + "/fill");
        else
            form(action, "Cancel request #" + r[0] + "?", caption, "Cancel request", path);
    } else if (action == Directions) {
        form(action, "Choose a route", "Compare centres by the number of links.", "Find route", "",
             {{"From", app.trip[0], centres}, {"To", app.trip[1], centres}});
    } else if (action == Sample) {
        form(action, "Load example records?", "Adds 6 demo donors, 66 units and 3 requests.", "Load sample",
             "sample");
    }
}
}
