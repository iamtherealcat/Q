#include "headers/host.hpp"
#include "headers/menu.hpp"

namespace q {
struct Program : rez::App {
    Menu menu;
    bool placed = false;
    const wchar_t* Title() const override { return L"Q"; }
    float TextScale() const override { return menu.scale; }
    void Fonts(rez::FontSet& set) override {
        q::Fonts(set);
        ImGui::GetIO().Fonts->TexDesiredWidth = set.scale > 3 ? 8192 : 0;      // a film needs more than the longest texture of 4096
    }
    bool Start(rez::Gpu& gpu, rez::Context& ctx) override {
        context = &ctx;
        if (played) menu.scale = 1;     // scripts are written in pixels of the video
        else menu.Intro();
        return menu.Start(gpu);
    }
    void Before(rez::Gpu& gpu) override { menu.Before(gpu, *context); }
    void Frame(rez::Canvas& stage) override {
        if (!placed) {
            const rez::Box w = menu.Window();
            menu.x = std::max(0.f, (stage.ctx->size.x / stage.z - w.w) / 2), menu.y = std::max(0.f, (stage.ctx->size.y / stage.z - w.h) / 2);
            placed = true;
        }
        menu.Draw(stage);
        close = menu.close;
        if (std::exchange(menu.minimised, false))
            if (const HWND window = static_cast<HWND>(ImGui::GetMainViewport()->PlatformHandleRaw)) ShowWindow(window, SW_MINIMIZE);
    }
    void Over(rez::Canvas& stage) override { menu.Over(stage); }
    void Solid(std::vector<rez::Box>& parts) override { parts.push_back(menu.Window()); }
    void Command(const std::vector<std::string>& words) override {
        if (!words.empty() && words[0] == "window") placed = true;
        menu.Command(words);
    }
private:
    rez::Context* context = nullptr;
};
} // namespace q

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    static q::Program app;
    return rez::Main(instance, app);
}
