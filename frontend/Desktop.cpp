#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include "View.h"
#include "../shared/Http.h"

namespace ui {
static HWND window;
static HDC canvas;
static int clientW = width, clientH = height;
static vector<HWND> inputs;
static HFONT inputFont;
static HANDLE server;
static Hit pressed{};

static COLORREF rgb(int c) {
    return RGB(c >> 16, (c >> 8) & 255, c & 255);
}
static int sx(int x) {
    return MulDiv(x, clientW, width);
}
static int sy(int y) {
    return MulDiv(y, clientH, height);
}

void box(int x, int y, int w, int h, int radius, int colour) {
    HBRUSH brush = CreateSolidBrush(rgb(colour));
    auto previous = SelectObject(canvas, brush);
    auto pen = SelectObject(canvas, GetStockObject(NULL_PEN));
    if (radius)
        RoundRect(canvas, x, y, x + w + 1, y + h + 1, radius * 2, radius * 2);
    else
        Rectangle(canvas, x, y, x + w + 1, y + h + 1);
    SelectObject(canvas, pen);
    SelectObject(canvas, previous);
    DeleteObject(brush);
}

void line(int x1, int y1, int x2, int y2, int colour, int thickness) {
    HPEN pen = CreatePen(PS_SOLID, thickness, rgb(colour));
    auto previous = SelectObject(canvas, pen);
    MoveToEx(canvas, x1, y1, nullptr);
    LineTo(canvas, x2, y2);
    SelectObject(canvas, previous);
    DeleteObject(pen);
}

static HFONT font(int size, int weight) {
    return CreateFontA(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
}

void label(int x, int y, int w, int h, const string& text, int size, int colour, int weight, int align) {
    HFONT face = font(size, weight);
    auto previous = SelectObject(canvas, face);
    RECT rect{x, y, x + w, y + h};
    SetTextColor(canvas, rgb(colour));
    SetBkMode(canvas, TRANSPARENT);
    UINT flags = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
    if (align == 1) flags |= DT_CENTER;
    if (align == 2) flags |= DT_RIGHT;
    DrawTextA(canvas, text.c_str(), int(text.size()), &rect, flags);
    SelectObject(canvas, previous);
    DeleteObject(face);
}

void drop(int x, int y, int size, int colour) {
    POINT vertices[] = {{x + size / 2, y}, {x + size / 8, y + size / 2}, {x + 7 * size / 8, y + size / 2}};
    HBRUSH brush = CreateSolidBrush(rgb(colour));
    auto previous = SelectObject(canvas, brush);
    auto pen = SelectObject(canvas, GetStockObject(NULL_PEN));
    Polygon(canvas, vertices, 3);
    Ellipse(canvas, x + size / 12, y + size / 3, x + size - size / 12, y + size + size / 8);
    SelectObject(canvas, pen);
    SelectObject(canvas, previous);
    DeleteObject(brush);
}

void shade() {
    HDC overlay = CreateCompatibleDC(canvas);
    HBITMAP pixel = CreateCompatibleBitmap(canvas, 1, 1);
    auto old = SelectObject(overlay, pixel);
    SetPixel(overlay, 0, 0, rgb(navy));
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 128, 0};
    AlphaBlend(canvas, 0, 0, width, height, overlay, 0, 0, 1, 1, blend);
    SelectObject(overlay, old);
    DeleteObject(pixel);
    DeleteDC(overlay);
}

static void paint() {
    PAINTSTRUCT ps;
    HDC target = BeginPaint(window, &ps);
    canvas = CreateCompatibleDC(target);
    HBITMAP image = CreateCompatibleBitmap(target, clientW, clientH);
    auto old = SelectObject(canvas, image);
    SetMapMode(canvas, MM_ANISOTROPIC);
    SetWindowExtEx(canvas, width, height, nullptr);
    SetViewportExtEx(canvas, clientW, clientH, nullptr);
    draw();
    SetMapMode(canvas, MM_TEXT);
    BitBlt(target, 0, 0, clientW, clientH, canvas, 0, 0, SRCCOPY);
    SelectObject(canvas, old);
    DeleteObject(image);
    DeleteDC(canvas);
    EndPaint(window, &ps);
}

static void layoutInputs() {
    HFONT next = font(sy(17), 400);
    for (int i = 0; i < int(inputs.size()); i++) {
        HWND field = inputs[i];
        bool list = !app.fields[i].options.empty();
        SendMessageA(field, WM_SETFONT, (WPARAM)next, TRUE);
        if (list) SendMessageA(field, CB_SETITEMHEIGHT, (WPARAM)-1, sy(26));
        MoveWindow(field, sx(345), sy(panelTop() + 114 + 74 * i), sx(430), sy(list ? 240 : 34), TRUE);
    }
    if (inputFont) DeleteObject(inputFont);
    inputFont = next;
}

void showFields() {
    for (const Field& f : app.fields) {
        bool list = !f.options.empty();
        DWORD style = WS_TABSTOP | WS_CHILD | WS_VISIBLE;
        style |= list ? (CBS_DROPDOWNLIST | WS_VSCROLL) : ES_AUTOHSCROLL;
        HWND field = CreateWindowExA(list ? 0 : WS_EX_CLIENTEDGE, list ? "COMBOBOX" : "EDIT", "", style, 0,
                                     0, 0, 0, window, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (list) {
            for (const auto& option : f.options)
                SendMessageA(field, CB_ADDSTRING, 0, (LPARAM)option.c_str());
            SendMessageA(field, CB_SETCURSEL, indexOf(f.options, f.value), 0);
        } else {
            SetWindowTextA(field, f.value.c_str());
            SendMessageA(field, EM_SETLIMITTEXT, 64, 0);
            SendMessageA(field, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(sx(7), sx(7)));
        }
        inputs.push_back(field);
    }
    layoutInputs();
    if (!inputs.empty()) SetFocus(inputs[0]);
}

void hideFields() {
    for (HWND field : inputs)
        DestroyWindow(field);
    inputs.clear();
    if (inputFont) DeleteObject(inputFont);
    inputFont = nullptr;
    SetFocus(window);
}

void readFields() {
    for (size_t i = 0; i < inputs.size(); i++) {
        char data[160] = {};
        GetWindowTextA(inputs[i], data, sizeof data);
        app.fields[i].value = data;
    }
}

static void redraw() {
    InvalidateRect(window, nullptr, FALSE);
    UpdateWindow(window);
}

static void mouse(LPARAM pos) {
    int x = MulDiv(GET_X_LPARAM(pos), width, clientW);
    int y = MulDiv(GET_Y_LPARAM(pos), height, clientH);
    bool change = false, over = false;
    for (const Hit& h : actions) {
        if (h.inside(x, y)) over = true;
        if (h.inside(x, y) != h.inside(app.mouseX, app.mouseY)) change = true;
    }
    SetCursor(LoadCursorA(nullptr, over ? IDC_HAND : IDC_ARROW));
    app.mouseX = x;
    app.mouseY = y;
    if (change) InvalidateRect(window, nullptr, FALSE);
}

static LRESULT CALLBACK events(HWND hwnd, UINT msg, WPARAM key, LPARAM pos) {
    switch (msg) {
    case WM_CREATE:
        window = hwnd;
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        if (key != SIZE_MINIMIZED && LOWORD(pos) && HIWORD(pos)) {
            clientW = LOWORD(pos);
            clientH = HIWORD(pos);
            if (!inputs.empty()) layoutInputs();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_GETMINMAXINFO: {
        auto* limits = (MINMAXINFO*)pos;
        limits->ptMinTrackSize.x = 910;
        limits->ptMinTrackSize.y = 610;
        return 0;
    }
    case WM_PAINT:
        paint();
        return 0;
    case WM_MOUSEMOVE:
        mouse(pos);
        return 0;
    case WM_LBUTTONDOWN:
        mouse(pos);
        pressed = {};
        for (const Hit& h : actions)
            if (h.inside(app.mouseX, app.mouseY)) pressed = h;
        return 0;
    case WM_LBUTTONUP:
        mouse(pos);
        for (Hit h : actions) {
            if (h.action == pressed.action && h.index == pressed.index &&
                h.inside(app.mouseX, app.mouseY)) {
                pressed = {};
                act(h.action, h.index);
                redraw();
                break;
            }
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, key, pos);
}

static bool launchServer() {
    wchar_t module[32768];
    DWORD len = GetModuleFileNameW(nullptr, module, 32768);
    if (!len || len >= 32768) return false;
    std::wstring dir(module, len);
    dir.resize(dir.find_last_of(L"\\/") + 1);
    std::wstring exe = dir + L"BloodBankServer.exe";
    std::wstring cmd = L"\"" + exe + L"\" --parent " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        dir.c_str(), &startup, &child))
        return false;
    CloseHandle(child.hThread);
    server = child.hProcess;
    for (int i = 0; i < 5; i++) {
        if (WaitForSingleObject(server, 120) != WAIT_TIMEOUT) return false;
        if (http::call("GET", "/api/health").message() == "BloodBank/1" &&
            WaitForSingleObject(server, 0) == WAIT_TIMEOUT)
            return true;
    }
    return false;
}

static bool handleKey(const MSG& event) {
    if (event.message != WM_KEYDOWN) return false;
    if (app.modal == Idle) {
        if (event.wParam != VK_F5) return false;
        act(Refresh);
    } else {
        int n = int(inputs.size());
        for (int i = 0; i < n; i++) {
            if (inputs[i] != GetFocus()) continue;
            if (!app.fields[i].options.empty() && SendMessageA(inputs[i], CB_GETDROPPEDSTATE, 0, 0))
                return false;
            if (event.wParam == VK_TAB) {
                int next = (i + (GetKeyState(VK_SHIFT) < 0 ? n - 1 : 1)) % n;
                SetFocus(inputs[next]);
                return true;
            }
        }
        if (event.wParam == VK_ESCAPE)
            act(Dismiss);
        else if (event.wParam == VK_RETURN)
            act(Submit);
        else
            return false;
    }
    redraw();
    return true;
}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR args, int) {
    using namespace ui;
    SetProcessDPIAware();
    bool connectOnly = string(args) == "--connect";
    if (!http::start()) return 1;
    if (connectOnly ? http::call("GET", "/api/health").message() != "BloodBank/1" : !launchServer()) {
        DWORD code = 0;
        if (server) GetExitCodeProcess(server, &code);
        const char* reason =
            code == 3   ? "Cannot read blood-bank.db. The file was left unchanged."
            : code == 2 ? "Port 18765 is busy. Close any other copy of Blood Bank first."
                        : "Extract both application files into the same writable folder, then try again.";
        MessageBoxA(nullptr, reason, "Blood Bank - startup", MB_ICONERROR);
        http::stop();
        return 1;
    }
    refresh();
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = events;
    wc.lpszClassName = L"BloodBankDesk";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    if (!RegisterClassW(&wc)) return 2;
    RECT area{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int w = area.right - area.left, h = area.bottom - area.top;
    int fit = (h - 65) * width / height;
    if (fit > w - 36) fit = w - 36;
    if (fit > 1380) fit = 1380;
    RECT size{0, 0, fit, fit * height / width};
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    AdjustWindowRect(&size, style, FALSE);
    int ww = size.right - size.left, hh = size.bottom - size.top;
    window = CreateWindowW(wc.lpszClassName, L"Blood Bank", style, area.left + (w - ww) / 2,
                           area.top + (h - hh) / 2, ww, hh, nullptr, nullptr, instance, nullptr);
    if (!window) return 3;
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    MSG event;
    while (GetMessageW(&event, nullptr, 0, 0) > 0) {
        if (handleKey(event)) continue;
        TranslateMessage(&event);
        DispatchMessageW(&event);
    }
    if (server) CloseHandle(server);
    http::stop();
    return 0;
}
