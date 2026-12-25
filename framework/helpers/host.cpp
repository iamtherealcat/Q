#include "../headers/host.hpp"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <shellapi.h>
#include <wincodec.h>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace rez {
namespace {
constexpr int showKey = 1;
constexpr float sharpest = 6.4f;     // pixels per unit of the baked letters: beyond it their texture would be too long, so they are enlarged
bool show = false, refit = false;
bool messages = false;              // the pointer is made of messages alone (--hidden): the real one never enters the window

LRESULT CALLBACK Procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (messages && msg == WM_MOUSELEAVE) return 0;
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return 1;
    switch (msg) {
    case WM_HOTKEY: if (wp == showKey) show = true; return 0;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU) return 0; break;       // F10 would stop the loop in a window menu nobody sees
    case WM_DISPLAYCHANGE: case WM_DPICHANGED: case WM_SETTINGCHANGE: refit = true; break;
    case WM_ERASEBKGND: return 1;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

struct Event { double frame; std::string verb; std::vector<std::string> args; };
struct Options {
    std::wstring mode, script, out;
    std::vector<int> frames;
    int w = 1920, h = 1080, test = 6000;
    unsigned seed = 7;              // of the random input
    float scale = 1, fps = 60;
    bool raw = false, pointer = true;
    bool hidden = false;            // the live window beyond the monitors, operated by messages alone
    bool placed = false;            // on the monitor of this point, without taking the keyboard from another program
    POINT place{};
};

// the monitor of the pointer without the task bar, and its scale
RECT WorkArea(float& scale, const POINT* near_ = nullptr) {
    POINT p{};
    if (near_) p = *near_;
    else GetCursorPos(&p);
    const HMONITOR monitor = MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info{sizeof info};
    GetMonitorInfoW(monitor, &info);
    scale = std::max(.5f, ImGui_ImplWin32_GetDpiScaleForMonitor(monitor));
    return info.rcWork;
}

struct Host {
    App& app;
    Gpu gpu;
    Context ctx;
    float baked = 0;
    bool through = false;           // the live window ignores the pointer

    bool Bake(float scale) {
        const float stage = scale;
        scale = std::min(scale * app.TextScale(), sharpest);
        if (std::abs(scale - baked) < .002f) return true;
        baked = scale;
        auto& io = ImGui::GetIO();
        if (io.BackendRendererUserData) ImGui_ImplDX11_InvalidateDeviceObjects();
        io.Fonts->Clear();
        FontSet set(ctx, scale, stage);
        app.Fonts(set);
        if (!set.good || !io.Fonts->Build()) return false;
        if (set.gamma != 1) {
            uint8_t curve[256];
            for (int i = 0; i < 256; i++) curve[i] = uint8_t(255 * std::pow(float(i) / 255, set.gamma) + .5f);
            const size_t n = size_t(io.Fonts->TexWidth) * size_t(io.Fonts->TexHeight);
            for (size_t i = 0; i < n; i++) io.Fonts->TexPixelsAlpha8[i] = curve[io.Fonts->TexPixelsAlpha8[i]];
        }
        return true;
    }
    bool Open() {
        ImGui::CreateContext();
        auto& io = ImGui::GetIO();
        io.IniFilename = io.LogFilename = nullptr;
        io.ConfigInputTextCursorBlink = true;
        auto& style = ImGui::GetStyle();
        style.WindowPadding = {0, 0}, style.WindowMinSize = {1, 1};
        style.WindowBorderSize = 0;
        style.AntiAliasedLinesUseTex = false;           // even thin lines get their real width
        style.CircleTessellationMaxError = .1f;
        style.CurveTessellationTol = .5f;
        ctx.gpu = &gpu;
        return true;
    }
    void Draw(float scale, float dt) {
        gpu.seconds += dt;
        gpu.frame++;
        ctx.Begin(dt);
        const auto& io = ImGui::GetIO();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("##stage", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoNav);
        Canvas stage;
        stage.ctx = &ctx, stage.dl = ImGui::GetWindowDrawList(), stage.z = scale;
        app.Frame(stage);
        DrawPopups(ctx, stage.dl);
        app.Over(stage);
        ImGui::End();
        ImGui::Render();
    }
};

bool Save(const std::filesystem::path& file, const std::vector<uint8_t>& bgra, UINT w, UINT h) {
    Ptr<IWICImagingFactory> factory;
    Ptr<IWICStream> stream;
    Ptr<IWICBitmapEncoder> encoder;
    Ptr<IWICBitmapFrameEncode> frame;
    std::vector<BYTE> bgr(size_t(w) * h * 3);
    for (size_t i = 0, n = size_t(w) * h; i < n; i++) std::copy_n(bgra.data() + i * 4, 3, bgr.data() + i * 3);
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
           SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE)) &&
           SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
           SUCCEEDED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) && SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) &&
           SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(w, h)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
           SUCCEEDED(frame->WritePixels(h, w * 3, UINT(bgr.size()), bgr.data())) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

ImGuiKey KeyOf(const std::string& name) {
    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; k++)
        if (_stricmp(ImGui::GetKeyName(ImGuiKey(k)), name.c_str()) == 0) return ImGuiKey(k);
    return ImGuiKey_None;
}
std::vector<Event> Load(const std::wstring& file) {
    std::vector<Event> out;
    std::ifstream in{std::filesystem::path(file)};
    for (std::string line; std::getline(in, line);) {
        std::istringstream words(line);
        Event e;
        if (!(words >> e.frame >> e.verb)) continue;    // empty lines and comments
        for (std::string w; words >> w;) e.args.push_back(w);
        if (e.verb == "text") {
            const size_t at = line.find("text");
            e.args = {at + 5 <= line.size() ? line.substr(at + 5) : ""};
            while (!e.args[0].empty() && e.args[0].back() == '\r') e.args[0].pop_back();
        }
        out.push_back(e);
    }
    std::stable_sort(out.begin(), out.end(), [](const Event& a, const Event& b) { return a.frame < b.frame; });
    return out;
}

// the arrow of Windows, white with a black edge, in the size it has in the reference: there a unit is 4/3 pixels of the screen
void Pointer(ImVec2 at, float scale) {
    auto* dl = ImGui::GetForegroundDrawList();
    static constexpr ImVec2 shape[]{{1, 1.6f}, {11.2f, 12}, {7, 12}, {9.3f, 17.3f}, {7.1f, 18.2f}, {4.7f, 12.9f}, {1, 16.3f}};
    const float k = scale * .75f;
    ImVec2 p[7];
    for (int i = 0; i < 7; i++) p[i] = {at.x + shape[i].x * k, at.y + shape[i].y * k};
    dl->AddPolyline(p, 7, black, ImDrawFlags_Closed, 2 * k);
    dl->AddConcavePolyFilled(p, 7, white);
}

int Play(Host& host, const Options& o) {
    auto& io = ImGui::GetIO();
    io.ConfigInputTrickleEventQueue = false;
    const auto events = Load(o.script);
    if (o.frames.empty()) return 11;
    const int last = *std::max_element(o.frames.begin(), o.frames.end());
    std::error_code ec;
    if (!o.raw) std::filesystem::create_directories(o.out, ec);
    if (ec) return 5;
    const auto num = [](const Event& e, size_t i, float other = 0) { return i < e.args.size() ? float(std::atof(e.args[i].c_str())) : other; };
    float unit = 1;
    ImVec2 corner{};
    double lag = 0;
    for (const Event& e : events)
        if (e.verb == "units") unit = o.scale, corner = {num(e, 0), num(e, 1)};
        else if (e.verb == "lag") lag = num(e, 0);
    const auto place = [&](const Event& e) { return ImVec2{(num(e, 0) + corner.x) * unit, (num(e, 1) + corner.y) * unit}; };
    struct Stop { double frame; ImVec2 at; };
    std::vector<Stop> way;
    for (const Event& e : events) if (e.verb == "move") way.push_back({e.frame, place(e)});
    // the pointer runs on a straight line between two moves; before the first one there is none
    const auto along = [&](double t, ImVec2& at) {
        const auto to = std::upper_bound(way.begin(), way.end(), t, [](double v, const Stop& s) { return v < s.frame; });
        if (to == way.begin()) return false;
        const Stop& from = to[-1];
        at = to == way.end() ? from.at : lerp(from.at, to->at, float((t - from.frame) / (to->frame - from.frame)));
        return true;
    };
    ImVec2 size{float(o.w), float(o.h)}, held{};
    std::vector<uint8_t> pixels;
    size_t next = 0;
    bool pressed = false;
    double now = -1;
    for (int n = 0; n <= last;) {
        // An event between two pictures gets a step of its own that nobody sees, so whatever it starts begins exactly there
        const auto after = std::upper_bound(events.begin(), events.end(), now, [](double v, const Event& e) { return v < e.frame; });
        const double until = after != events.end() && after->frame < n ? after->frame : n;
        const bool picture = until == n;
        const float dt = float(until - now) / o.fps;
        bool released = false;
        for (; next < events.size() && events[next].frame <= (picture ? until : now); next++) {
            const Event& e = events[next];
            if (e.verb == "down") io.AddMouseButtonEvent(int(num(e, 0)), true);
            else if (e.verb == "up") io.AddMouseButtonEvent(int(num(e, 0)), false);
            else if (e.verb == "press") pressed = true, held = place(e);
            else if (e.verb == "release") released = true;
            else if (e.verb == "wheel") io.AddMouseWheelEvent(0, num(e, 0));
            else if (e.verb == "text") io.AddInputCharactersUTF8(e.args[0].c_str());
            else if (e.verb == "key" && !e.args.empty()) {
                const ImGuiKey k = KeyOf(e.args[0]);
                if (e.args.size() < 2 || e.args[1] == "down") io.AddKeyEvent(k, true);
                if (e.args.size() < 2 || e.args[1] == "up") io.AddKeyEvent(k, false);
            } else if (e.verb == "size") {
                size = {num(e, 0, size.x), num(e, 1, size.y)};
                if (!host.gpu.Resize(UINT(size.x), UINT(size.y))) return 6;
            } else if (e.verb == "cmd") host.app.Command(e.args);
        }
        ImVec2 mouse{}, drawn{};
        if (along(until - lag, mouse)) io.AddMousePosEvent(mouse.x, mouse.y);
        const bool there = along(until, drawn);
        host.ctx.pointer = there ? drawn : ImVec2{-1, -1}, host.ctx.scripted = true;
        if (pressed) {
            io.AddMousePosEvent(held.x, held.y);
            io.AddMouseButtonEvent(0, !released);
            pressed = !released;
        }
        io.DisplaySize = size;
        io.DeltaTime = dt;
        if (!host.Bake(o.scale)) return 3;
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        if (o.pointer && there) Pointer(drawn, o.scale);
        host.Draw(o.scale, dt);
        host.app.Before(host.gpu);
        now = until;
        if (!picture) continue;
        n++;
        if (std::find(o.frames.begin(), o.frames.end(), n - 1) == o.frames.end()) continue;
        host.gpu.Render(ImGui::GetDrawData());
        if (!host.gpu.Read(pixels)) return 6;
        if (o.raw) {
            DWORD written = 0;
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), pixels.data(), DWORD(pixels.size()), &written, nullptr) || written != pixels.size()) return 7;
        } else if (!Save(std::filesystem::path(o.out) / (std::to_wstring(n - 1) + L".png"), pixels, host.gpu.width, host.gpu.height)) return 7;
    }
    return 0;
}

// Random clicks, drags, wheel and keys. Looks for coordinates that are not numbers, popups that pile up and texts of ImGui errors.
int SelfTest(Host& host, const Options& o) {
    auto& io = ImGui::GetIO();
    io.ConfigInputTrickleEventQueue = false;
    std::mt19937 random(o.seed);
    const auto events = o.script.empty() ? std::vector<Event>{} : Load(o.script);       // its cmd lines run at their frames
    size_t next = 0;
    auto roll = [&](int n) { return int(random() % unsigned(n)); };
    ImVec2 mouse{float(o.w) / 2, float(o.h) / 2}, goal = mouse;
    bool down = false;
    std::vector<Box> parts;
    for (int n = 0; n < o.test; n++) {
        for (; next < events.size() && events[next].frame <= n; next++) if (events[next].verb == "cmd") host.app.Command(events[next].args);
        if (roll(18) == 0) {
            parts.clear();
            host.app.Solid(parts);
            Box b = parts.empty() ? Box{0, 0, float(o.w), float(o.h)} : parts[size_t(roll(int(parts.size())))];
            for (const auto& p : host.ctx.popups) if (p.open && roll(2)) { b = p.Pixels(); b = {b.x / o.scale, b.y / o.scale, b.w / o.scale, b.h / o.scale}; }
            goal = {(b.x + b.w * float(roll(1000)) / 1000) * o.scale, (b.y + b.h * float(roll(1000)) / 1000) * o.scale};
        }
        mouse = lerp(mouse, goal, .35f);
        io.AddMousePosEvent(mouse.x, mouse.y);
        if (roll(down ? 9 : 14) == 0) io.AddMouseButtonEvent(0, down = !down);
        if (roll(40) == 0) io.AddMouseWheelEvent(0, float(roll(5) - 2));
        if (roll(60) == 0) io.AddInputCharactersUTF8(roll(2) ? "a" : "7");
        if (roll(90) == 0) {
            static constexpr ImGuiKey keys[]{ImGuiKey_Backspace, ImGuiKey_Enter, ImGuiKey_Tab, ImGuiKey_LeftArrow, ImGuiKey_Escape, ImGuiKey_F, ImGuiKey_Delete};
            const ImGuiKey k = keys[roll(7)];
            io.AddKeyEvent(k, true), io.AddKeyEvent(k, false);
        }
        io.DisplaySize = {float(o.w), float(o.h)};
        io.DeltaTime = 1 / 60.f;
        if (!host.Bake(o.scale)) return 3;
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        host.Draw(o.scale, 1 / 60.f);
        host.app.Before(host.gpu);
        host.app.close = false;
        const ImDrawData* data = ImGui::GetDrawData();
        for (const ImDrawList* list : data->CmdLists)
            for (const auto& v : list->VtxBuffer) if (!(std::abs(v.pos.x) < 1e6f) || !(std::abs(v.pos.y) < 1e6f)) return 20;
        if (host.ctx.popups.size() > 12) return 21;
        if (n % 12 == 0) host.gpu.Render(ImGui::GetDrawData());
    }
    return 0;
}

// The window lets the pointer through everywhere except over the parts of the menu and its popups. Shadows and parts that are only
// shown have to belong to the region as well, so the whole window ignores the pointer while it is over one of them.
void Region(HWND hwnd, Host& host, float scale, std::vector<RECT>& last) {
    std::vector<Box> parts;
    host.app.Solid(parts);
    std::vector<RECT> now, solid;       // what is seen, what takes the pointer
    const auto put = [&](const Box& b, float shadow) {
        const auto rect = [](const Box& r) { return RECT{LONG(std::floor(r.x)), LONG(std::floor(r.y)), LONG(std::ceil(r.Right())), LONG(std::ceil(r.Bottom()))}; };
        solid.push_back(rect(b)), now.push_back(rect(b.Grow(shadow)));
    };
    for (const auto& b : parts) put({b.x * scale, b.y * scale, b.w * scale, b.h * scale}, 95 * scale);
    if (!now.empty())
        for (const auto& p : host.ctx.popups) put(p.Pixels(), 100);
    parts.clear();
    if (!now.empty()) host.app.Shown(parts);
    for (const auto& b : parts) {
        const auto down = [](float v) { return LONG(std::floor(v / 16)) * 16; };       // on a coarse grid: few new regions while something moves
        now.push_back({down(b.x), down(b.y), down(b.Right()) + 16, down(b.Bottom()) + 16});
    }
    POINT at{};
    GetCursorPos(&at), ScreenToClient(hwnd, &at);
    const auto over = [&](const RECT& r) { return PtInRect(&r, at) != 0; };
    const bool through = GetCapture() != hwnd && std::none_of(solid.begin(), solid.end(), over) && std::any_of(now.begin(), now.end(), over);
    if (through != host.through) {
        host.through = through;
        const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, through ? style | WS_EX_LAYERED | WS_EX_TRANSPARENT : style & ~LONG_PTR(WS_EX_TRANSPARENT));
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    }
    if (now.size() == last.size() && std::equal(now.begin(), now.end(), last.begin(), [](const RECT& a, const RECT& b) {
            return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom; })) return;
    last = now;
    HRGN region = nullptr;
    if (!now.empty()) {
        region = CreateRectRgn(0, 0, 0, 0);
        for (const auto& r : now) {
            HRGN part = CreateRectRgn(r.left, r.top, r.right, r.bottom);
            CombineRgn(region, region, part, RGN_OR);
            DeleteObject(part);
        }
    }
    if (!SetWindowRgn(hwnd, region, FALSE) && region) DeleteObject(region);
}

int Live(Host& host, HWND hwnd, float scale, const Options& o) {
    const bool test = messages = o.hidden;
    auto& io = ImGui::GetIO();
    std::vector<RECT> region;
    bool visible = false, sent = true, hidden = false;
    LARGE_INTEGER freq{}, before{}, now{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&before);
    while (!host.app.close) {
        if (sent && !host.gpu.Wait()) return 2;
        sent = false;
        for (MSG msg{}; PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE);) {
            if (msg.message == WM_QUIT) return 0;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (hidden) {
            if (!show) { WaitMessage(); continue; }
            show = hidden = false;
            UnregisterHotKey(hwnd, showKey);
            ShowWindow(hwnd, SW_SHOW);
            SetForegroundWindow(hwnd);
            io.ClearInputMouse();
            io.ClearInputKeys();
        }
        if (IsIconic(hwnd)) { WaitMessage(); continue; }
        if (refit && !test) {
            refit = false;
            RECT own{};
            GetWindowRect(hwnd, &own);
            const POINT middle{(own.left + own.right) / 2, (own.top + own.bottom) / 2};
            const RECT r = WorkArea(scale, &middle);        // it stays on its monitor
            if (!EqualRect(&r, &own)) {
                SetWindowPos(hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
                if (!host.gpu.Resize(UINT(r.right - r.left), UINT(r.bottom - r.top))) return 2;
            }
        }
        if (!host.Bake(scale)) return 3;
        QueryPerformanceCounter(&now);
        const float dt = std::clamp(float(double(now.QuadPart - before.QuadPart) / double(freq.QuadPart)), 1e-4f, .05f);
        before = now;
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        io.DeltaTime = dt;
        ImGui::NewFrame();
        host.Draw(scale, dt);
        host.app.Before(host.gpu);
        host.gpu.Render(ImGui::GetDrawData());
        if (!host.gpu.Present()) return 2;
        sent = true;
        Region(hwnd, host, scale, region);
        if (!visible) {                 // in front of the other windows, also when another program has started it
            ShowWindow(hwnd, test || o.placed ? SW_SHOWNOACTIVATE : SW_SHOWDEFAULT);
            if (!test)
                for (const HWND place : {HWND_TOPMOST, HWND_NOTOPMOST}) SetWindowPos(hwnd, place, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            if (!test && !o.placed) SetForegroundWindow(hwnd);
        }
        visible = true;
        if (!host.ctx.taken && ImGui::IsKeyPressed(ImGuiKey_Insert, false) && RegisterHotKey(hwnd, showKey, MOD_NOREPEAT, VK_INSERT)) {
            hidden = true;
            ShowWindow(hwnd, SW_HIDE);
        }
    }
    return 0;
}

int Run(HINSTANCE instance, App& app, const Options& o) {
    Host host{app};
    if (!host.gpu.Create()) return 2;
    if (!o.mode.empty()) {
        host.Open();
        if (!host.gpu.Offscreen(UINT(o.w), UINT(o.h))) return 2;
        if (!ImGui_ImplDX11_Init(host.gpu.device.Get(), host.gpu.context.Get())) return 4;
        ImGui::GetIO().DisplaySize = {float(o.w), float(o.h)};
        // the clipboard of the user is left alone
        static std::string kept;
        auto& platform = ImGui::GetPlatformIO();
        platform.Platform_SetClipboardTextFn = [](ImGuiContext*, const char* text) { kept = text; };
        platform.Platform_GetClipboardTextFn = [](ImGuiContext*) { return kept.c_str(); };
        int status = 0;
        app.played = o.mode == L"--play";
        if (!host.Bake(o.scale)) status = 3;
        else if (!app.Start(host.gpu, host.ctx)) {
            status = 9;
            const HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
            DWORD written = 0;
            if (err) WriteFile(err, host.gpu.error.data(), DWORD(host.gpu.error.size()), &written, nullptr);
        } else status = o.mode == L"--play" ? Play(host, o) : SelfTest(host, o);
        ImGui_ImplDX11_Shutdown();
        ImGui::DestroyContext();
        return status;
    }
    ImGui_ImplWin32_EnableDpiAwareness();
    float scale = 1;
    RECT work = WorkArea(scale, o.placed ? &o.place : nullptr);
    if (o.hidden) work = {-20000, 0, -20000 + o.w, o.h}, scale = o.scale;
    WNDCLASSEXW wc{sizeof wc};
    wc.lpfnWndProc = Procedure;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"QLoader";
    if (!RegisterClassExW(&wc)) return 1;
    const HWND hwnd = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | (o.hidden ? WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE : WS_EX_APPWINDOW), wc.lpszClassName, app.Title(), WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                                      work.left, work.top, work.right - work.left, work.bottom - work.top, nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    int status = 2;
    if (host.gpu.Attach(hwnd)) {
        host.Open();
        if (!ImGui_ImplWin32_Init(hwnd) || !ImGui_ImplDX11_Init(host.gpu.device.Get(), host.gpu.context.Get())) status = 4;
        else if (!host.Bake(scale)) status = 3;
        else if (!app.Start(host.gpu, host.ctx)) {
            status = 9;
            MessageBoxA(nullptr, host.gpu.error.c_str(), "Start", MB_ICONERROR);
        } else status = Live(host, hwnd, scale, o);
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (IsWindow(hwnd)) DestroyWindow(hwnd);
    return status;
}
} // namespace

std::span<const std::byte> Resource(int id) {
    const HRSRC info = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!info) return {};
    return {static_cast<const std::byte*>(LockResource(LoadResource(nullptr, info))), SizeofResource(nullptr, info)};
}
std::string_view ResourceText(int id) {
    const auto r = Resource(id);
    return {reinterpret_cast<const char*>(r.data()), r.size()};
}

void FontSet::Add(int face, int resource, float size, float track, float digit, float at) {
    const auto file = Resource(resource);
    if (file.size() < 100) { good = false; return; }
    // the font size of Dear ImGui is the line height of the font file; menus give the size of the em as in CSS
    auto u16 = [&](size_t at) { return at + 1 < file.size() ? unsigned(file[at]) << 8 | unsigned(file[at + 1]) : 0u; };
    auto s16 = [&](size_t at) { return int(int16_t(u16(at))); };
    float em = 1.2f;
    size_t head = 0, hhea = 0;
    for (unsigned i = 0; i < u16(4); i++) {
        const size_t entry = 12 + size_t(i) * 16;
        if (entry + 16 > file.size()) break;
        const std::string_view tag(reinterpret_cast<const char*>(file.data() + entry), 4);
        const size_t where = size_t(u16(entry + 8)) << 16 | u16(entry + 10);
        if (tag == "head") head = where;
        if (tag == "hhea") hhea = where;
    }
    if (head && hhea && u16(head + 18)) em = float(s16(hhea + 4) - s16(hhea + 6)) / float(u16(head + 18));
    static constexpr ImWchar latin[]{0x20, 0x17f, 0x2010, 0x2027, 0x2030, 0x203a, 0x20a0, 0x20bf, 0x2116, 0x2122, 0x2190, 0x2199, 0x2212, 0x2212, 0x2248, 0x2265, 0};
    static constexpr ImWchar both[]{0x20, 0x17f, 0x400, 0x45f, 0x490, 0x491, 0x2010, 0x2027, 0x2030, 0x203a, 0x20a0, 0x20bf, 0x2116, 0x2122, 0x2190, 0x2199, 0x2212, 0x2212, 0x2248, 0x2265, 0};
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    cfg.OversampleH = 3, cfg.OversampleV = floating ? 3 : 1;
    cfg.GlyphRanges = cyrillic ? both : latin;
    cfg.RasterizerMultiply = boost;
    const float pixels = size * em * (at > 0 ? at : scale);
    auto it = std::find_if(made.begin(), made.end(), [&](const Made& m) { return m.resource == resource && m.boost == boost && m.floating == floating && m.cyrillic == cyrillic && std::abs(m.pixels - pixels) < .01f; });
    if (it == made.end()) {
        const float whole = std::max(1.f, std::round(pixels));      // Dear ImGui cuts sizes to whole pixels; the density makes up for the rest
        cfg.RasterizerDensity = pixels / whole;
        ImFont* font = ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<std::byte*>(file.data()), int(file.size()), whole, &cfg);
        if (!font) { good = false; return; }
        it = made.insert(it, {resource, pixels, em, boost, floating, cyrillic, font, Kern::Open(file)});
    }
    if (ctx.faces.size() <= size_t(face)) ctx.faces.resize(size_t(face) + 1);
    ctx.faces[size_t(face)] = {it->font, size, track, em, digit, it->kern};
}

int Main(HINSTANCE instance, App& app) {
    Options o;
    int count = 0;
    if (wchar_t** args = CommandLineToArgvW(GetCommandLineW(), &count)) {
        bool good = true;
        for (int i = 1; i < count && good; i++) {
            const std::wstring_view a = args[i];
            const wchar_t* value = i + 1 < count ? args[i + 1] : L"";
            if (a == L"--play") o.mode = a, o.script = value, i++;
            else if (a == L"--with") o.script = value, i++;
            else if (a == L"--seed") o.seed = unsigned(_wtoi(value)), i++;
            else if (a == L"--out") o.out = value, i++;
            else if (a == L"--raw") o.raw = true;
            else if (a == L"--nopointer") o.pointer = false;
            else if (a == L"--hidden") o.hidden = true;
            else if (a == L"--near") o.placed = good = swscanf_s(value, L"%ld,%ld", &o.place.x, &o.place.y) == 2, i++;
            else if (a == L"--scale") o.scale = float(_wtof(value)), i++;
            else if (a == L"--fps") o.fps = float(_wtof(value)), i++;
            else if (a == L"--size") good = swscanf_s(value, L"%dx%d", &o.w, &o.h) == 2, i++;
            else if (a == L"--selftest") {
                o.mode = a;
                if (iswdigit(value[0])) o.test = _wtoi(value), i++;
            } else if (a == L"--frames") {
                std::wistringstream list{std::wstring(value)};
                for (std::wstring part; std::getline(list, part, L',');) {
                    int from = 0, to = 0, step = 1;
                    const int n = swscanf_s(part.c_str(), L"%d-%d:%d", &from, &to, &step);
                    if (n < 1 || from < 0) { good = false; break; }
                    if (n == 1) to = from;
                    for (int f = from; f <= to; f += std::max(1, step)) o.frames.push_back(f);
                }
                i++;
            } else good = false;        // a slip in a script must not open the window
        }
        LocalFree(args);
        if (!good || o.w < 16 || o.h < 16 || o.w > 8192 || o.h > 8192 || o.scale <= 0 || o.fps <= 0) return 10;
    }
    if (!o.mode.empty() || o.hidden) {      // a run nobody looks at gives way, and a failed assertion must not open a message box
        SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
        _set_error_mode(_OUT_TO_STDERR);
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    const int result = Run(instance, app, o);
    CoUninitialize();
    return result;
}
} // namespace rez
