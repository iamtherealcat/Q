#include "headers/menu.hpp"
#include <utility>
#include "headers/intro.hpp"
#include "settings/layout.hpp"
#include "settings/motion.hpp"
#include "settings/theme.hpp"

// The window, its intro and the way from page to page.
namespace q {
using rez::Box, rez::Canvas;
namespace {
const char* const pages[]{"login", "library", "details"};
Page PageOf(const std::string& name) { return name == pages[0] ? Page::Login : name == pages[1] ? Page::Library : Page::Details; }
Form FormOf(int n) { return Form(std::clamp(n, 0, 2)); }
Box Card(Page page) { return {layout::cardX, layout::cardY, page == Page::Login ? Dust::wide : Dust::narrow, Dust::tall}; }
// the last snapshot; beyond the window there is nothing, so near its edge only what lies inside counts
constexpr std::string_view hazeShader = R"(
float4 effect(Px i) {
    const float4 b = backdrop.SampleLevel(linearClamp, i.pos.xy * screen.zw, 0);
    return float4(b.rgb / max(b.a, .02), 1);
}
)";
float Toward(float v, bool on, float dt, float seconds) { return rez::unit(v + (on ? dt : -dt) / seconds); }
}
Box Menu::Window() const { return {x, y, layout::width * scale, layout::height * scale}; }
bool Menu::Start(rez::Gpu& g) { return gpu = &g, g.AddShader("q.haze", hazeShader) && metal.Start(g) && dust.Start(g) && shatter.Start(g) && poster.Start(g); }
void Menu::Before(rez::Gpu& g, const rez::Context& ctx) {
    const float k = ctx.size.x > 0 && dot > 0 ? dot * scale : 1;
    const ImVec2 at = ctx.pointer;
    const bool there = at.x >= 0 && at.y >= 0 && haze <= 0 && intro < 0;
    dust.Step(g, Card(model.page), there ? ImVec2{at.x / k - x / scale, at.y / k - y / scale} : ImVec2{-1e4f, -1e4f}, ctx.dt, clock);
}
bool Menu::Busy() const { return change.part != Part::None || task != Task::None || haze > 0 || intro >= 0; }

// ---------------------------------------------------------------- what runs
void Menu::Say(const char* text, bool busy, float stay) {
    if (!notice.on && notice.t <= 0) notice.age = 0;
    notice.text = text, notice.busy = busy, notice.on = true, notice.left = stay;
}
void Menu::Break(Part part) {
    change = {part, 0, false, model.page, model.form, model.game, model.tab, seed};
    seed = seed % 96 + 1;
}
void Menu::Finish() {
    if (task == Task::Verify || task == Task::Verified) model.page = Page::Library;
    change = {}, notice = {}, task = Task::None;
    haze = injecting = 0, intro = -1;
}
void Menu::Advance(float dt) {
    clock += dt;
    if (intro >= 0) intro += dt;
    if (change.part != Part::None && !change.still && (change.t += dt) >= Shatter::length) change = {};
    if (notice.on && (notice.left -= dt) <= 0 && !notice.busy) notice.on = false;
    notice.t = Toward(notice.t, notice.on, dt, motion::notice);
    notice.age += dt;
    haze = Toward(haze, task == Task::Inject, dt, motion::haze);
    if (haze > 0) injecting += dt;
    else injecting = 0;
    age += dt;
    switch (task) {
    case Task::Verify:
        if (age >= motion::verify) Say("Authentication complete", false, motion::welcome), Begin(Task::Verified);
        break;
    case Task::Verified:
        if (age >= motion::verified) Break(Part::Page), model.page = Page::Library, Begin(Task::None);
        break;
    case Task::Send:
        if (age >= motion::sending) Say("Reset link sent", false, motion::sent), Begin(Task::None);
        break;
    case Task::Inject:
        if (age >= motion::inject) Begin(Task::Injected);
        break;
    case Task::Injected:
        if (age < motion::injected) break;
        Begin(Task::None);
        if (model.notify) Say("Injection successful", false, motion::success);
        minimised |= model.minimise;
        break;
    case Task::None: break;
    }
}
void Menu::Carry(Wish wish, int about) {
    if (wish == Wish::Minimise) { minimised = true; return; }
    if (wish == Wish::Close) { close = true; return; }
    if (Busy() && !(wish == Wish::Form && task == Task::Send && change.part == Part::None)) return;       // the way back stays open while a link is sent
    switch (wish) {
    case Wish::Form:
        if (model.page != Page::Login || FormOf(about) == model.form) break;
        Break(Part::Form), model.form = FormOf(about);
        break;
    case Wish::Verify:
        if (model.page != Page::Login) break;
        Say(model.form == Form::Key ? "Verifying license" : "Verifying account", true, 0), Begin(Task::Verify);
        break;
    case Wish::SendLink: Say("Sending reset link", true, 0), Begin(Task::Send); break;
    case Wish::Choose: model.game = std::clamp(about, 0, gameCount - 1); break;
    case Wish::Open:
        if (model.page != Page::Library) break;
        Break(Part::Page), model.page = Page::Details, model.tab = 0;
        break;
    case Wish::Back:
        if (model.page != Page::Details) break;
        Break(Part::Page), model.page = Page::Library;
        break;
    case Wish::Tab:
        if (model.page != Page::Details || std::clamp(about, 0, 2) == model.tab) break;
        Break(Part::Tab), model.tab = std::clamp(about, 0, 2);
        break;
    case Wish::Inject:
        if (model.page == Page::Details) notice.on = false, Begin(Task::Inject);
        break;
    default: break;
    }
}

// ---------------------------------------------------------------- pictures
void Menu::DrawContent(Canvas& c, Page page, Form form, int game, int tab) {
    Canvas k = c.In(pages[int(page)]);
    if (page == Page::Login) {
        DrawSwitch(k, *this, model.form);
        Canvas f = k.In(10 + int(form));
        DrawForm(f, *this, form);
    } else if (page == Page::Library) DrawLibrary(k, *this);
    else {
        DrawDetails(k, *this, game);
        Canvas t = k.In(20 + tab);
        DrawTab(t, *this, game, tab);
    }
}
void Menu::DrawPage(Canvas& c, Page page, Form form, int game, int tab) {
    c.Fill({0, 0, layout::width, layout::height}, theme::back, layout::radius);
    dust.Draw(c, Card(page));
    const layout::Mark& q = page == Page::Login ? layout::logoWide : layout::logoNarrow;
    metal.Logo(c, q.x, q.y, q.size, clock);
    DrawContent(c, page, form, game, tab);
}
void Menu::Signs(const Canvas& c) {
    using namespace layout;
    const auto button = [&](const char* name, float at, Wish wish) {
        const Box b = Box::Around({at, signY}, closeX - minimiseX, header);
        const ImGuiID id = c.Id(name);
        c.Go(id, c.Hot(b) ? 1.f : 0.f, motion::hover);
        if (c.Click(id, b)) Carry(wish, 0);
    };
    button("minimise", minimiseX, Wish::Minimise), button("close", closeX, Wish::Close);
}
void Menu::DrawSigns(const Canvas& c) const {
    using namespace layout;
    const auto ground = [&](const char* name, float at) {
        const float lit = c.Seen(c.Id(name));
        c.Fill(Box::Around({at, signY}, 15, 13), rez::alpha(rez::white, .07f * lit), 3.5f);
        return rez::mix(theme::sign, rez::white, lit);
    };
    const ImU32 less = ground("minimise", minimiseX), end = ground("close", closeX);
    c.Line(minimiseX - signReach, signY, minimiseX + signReach, signY, less, signWidth);
    c.Line(closeX - signReach, signY - signReach, closeX + signReach, signY + signReach, end, signWidth);
    c.Line(closeX - signReach, signY + signReach, closeX + signReach, signY - signReach, end, signWidth);
}
// what is drawn so far under the window becomes blurred and darker; amount: opacity of the blurred picture over the sharp one
void Menu::Blur(const Canvas& c, float sigma, float veil, float amount) const {
    constexpr float reach = 1.49f;                      // radius of Renderer::Snapshot for a sigma of 1
    const Box all{0, 0, layout::width, layout::height};
    if (sigma > .05f && amount > 0 && c.ctx->gpu) {
        c.ctx->gpu->Snapshot(c.dl, sigma * reach * c.z);
        const Canvas k = c.Fade(amount);
        k.Effect(k.Make(all, layout::radius, c.ctx->gpu->Shader("q.haze")));
    }
    c.Fill(all, rez::alpha(rez::black, veil), layout::radius);
}
void Menu::Draw(Canvas& stage) {
    dot = stage.z;
    if (intro < 0 || model.wish == Wish::Minimise || model.wish == Wish::Close) Carry(std::exchange(model.wish, Wish::None), model.about);
    model.wish = Wish::None;
    if (model.page == Page::Login && !Busy() && ImGui::IsKeyPressed(ImGuiKey_Enter, false)) Carry(model.form == Form::Reset ? Wish::SendLink : Wish::Verify, 0);
    Advance(stage.ctx->dt);

    Canvas c = stage.At(x, y).Scaled(scale).In("q");
    Signs(c);                                           // first, so they get the click
    const bool dead = Busy() && task != Task::Send;
    if (dead && !stage.ctx->popups.empty()) stage.ctx->CloseAll();
    {
        Canvas k = c.Dead(dead);
        k.clip.y = std::max(k.clip.y, c.pos.y);
        if (change.part == Part::Page) {
            const Box& b = layout::breakPage;
            c.Fill({0, 0, layout::width, layout::height}, theme::back, layout::radius);
            {
                rez::Clip top(k, {0, 0, layout::width, b.y});
                dust.Draw(top, Card(model.page));
            }
            shatter.Draw(k, b, change.t, change.seed, [&](Canvas& o) { DrawPage(o, change.page, change.form, change.game, change.tab); },
                         [&](Canvas& o) { DrawPage(o, model.page, model.form, model.game, model.tab); }, layout::piecePage);
        } else DrawPage(k, model.page, model.form, model.game, model.tab);
        if (change.part == Part::Form || change.part == Part::Tab) {
            const bool form = change.part == Part::Form;
            const Box& b = form ? layout::breakForm : layout::breakTab;
            const auto old = [&](Canvas& o) {
                o.Fill(b, theme::back);
                Canvas p = o.In(pages[int(model.page)]).In(form ? 10 + int(change.form) : 20 + change.tab);
                if (form) DrawForm(p, *this, change.form);
                else DrawTab(p, *this, change.game, change.tab);
            };
            shatter.Draw(k, b, change.t, change.seed, old, [](Canvas&) {}, form ? layout::pieceForm : layout::pieceTab);
        }
    }
    DrawSigns(c);
    // the free places of the header move the window
    const ImGuiID bar = c.Id("bar");
    const ImVec2 mouse = stage.Mouse();
    const bool held = stage.ctx->active == bar;
    if (c.Drag(bar, {0, 0, layout::width, layout::grip})) {
        if (!held) grip = {mouse.x - x, mouse.y - y};
        const Box w = Window();
        const ImVec2 room{stage.ctx->size.x / stage.z, stage.ctx->size.y / stage.z};
        x = std::clamp(mouse.x - grip.x, 60 - w.w, std::max(60 - w.w, room.x - 60));
        y = std::clamp(mouse.y - grip.y, 0.f, std::max(0.f, room.y - layout::grip * scale));
    }
    if (haze > 0) {
        const float t = rez::smooth(haze);
        Blur(c, theme::hazeBlur, theme::hazeVeil * t, t);
        Canvas k = c.In("injecting");
        DrawInjecting(k, *this, model.game, t, injecting);
        DrawSigns(c);
    }
    if (notice.t > 0) {
        Canvas k = c.In("notice").Dead();
        DrawNotice(k, *this, notice.text, rez::smooth(notice.t), notice.busy, notice.age);
    }
    if (intro >= 0) {
        Blur(c, IntroBlur(intro), IntroVeil(intro), 1);
        Canvas k = c.In("intro").Dead();
        if (!DrawIntro(k, *this, intro)) intro = -1;
    }
}
void Menu::Over(Canvas&) {}

void Menu::Command(const std::vector<std::string>& w) {
    if (w.empty()) return;
    const auto num = [&](size_t i, float other = 0) { return i < w.size() ? float(std::atof(w[i].c_str())) : other; };
    const auto rest = [&] {
        std::string all;
        for (size_t i = 1; i < w.size(); i++) all += (i > 1 ? " " : "") + w[i];
        return all;
    };
    const std::string& a = w[0];
    const std::string to = w.size() > 1 ? w[1] : "";
    if (a == "window") x = num(1), y = num(2);
    else if (a == "scale") scale = num(1, 1);
    else if (a == "clock") clock = num(1), dust.Restart();
    else if (a == "page" && !to.empty()) model.page = PageOf(to), change = {};
    else if (a == "form") model.form = FormOf(int(num(1))), change = {};
    else if (a == "game" || a == "choose") model.game = std::clamp(int(num(1)), 0, gameCount - 1);
    else if (a == "tab") model.tab = std::clamp(int(num(1)), 0, 2), change = {};
    else if (a == "skip") Finish();
    else if (a == "user") model.user = rest();
    else if (a == "password") model.password = rest();
    else if (a == "key") model.key = rest();
    else if (a == "mail") model.mail = rest();
    else if (a == "intro") Finish(), intro = num(1);
    else if (a == "verify") Carry(Wish::Verify, 0);
    else if (a == "send") Carry(Wish::SendLink, 0);
    else if (a == "open") Carry(Wish::Open, model.game);
    else if (a == "back") Carry(Wish::Back, 0);
    else if (a == "inject") Carry(Wish::Inject, 0);
    else if (a == "go" && !to.empty()) { if (PageOf(to) != model.page) Finish(), Break(Part::Page), model.page = PageOf(to); }
    else if (a == "goform") Carry(Wish::Form, int(num(1)));
    else if (a == "gotab") Carry(Wish::Tab, int(num(1)));
    else if (a == "seed") seed = std::max(1, int(num(1, 1)));
    else if (a == "notice") Say(rest().c_str(), false, motion::welcome);
    else if (a == "break" && to == "run") change.still = false;
    else if (a == "break") {
        if (change.part == Part::None) {
            Break(to == "page" ? Part::Page : to == "form" ? Part::Form : Part::Tab);
            if (w.size() > 3) {
                if (to == "page") model.page = PageOf(w[3]);
                else if (to == "form") model.form = FormOf(int(num(3)));
                else model.tab = std::clamp(int(num(3)), 0, 2);
            }
        }
        change.t = std::clamp(num(2), 0.f, Shatter::length), change.still = true;
    }
}
} // namespace q
