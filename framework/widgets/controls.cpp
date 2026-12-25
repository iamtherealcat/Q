#include "../headers/controls.hpp"
#include "../headers/host.hpp"
#include "../settings/motion.hpp"
#include "../settings/theme.hpp"
#include "../data/controls_ids.h"

namespace q {
using rez::Box, rez::Canvas, rez::Shape;
namespace {
constexpr const char* panelShader = "q.panel";
constexpr float lineWidth = 1.1f, halo = 10;            // units
constexpr rez::Way hoverWay{.2f, rez::ease::css}, pressWay{.12f, rez::ease::css}, knobWay{.22f, rez::ease::inOut};
constexpr ImU32 buttonRest = rez::hex(0xffffff), buttonHot = rez::hex(0xececec), buttonHeld = rez::hex(0xe5e5e5), ink = rez::hex(0x0a0a0a);
constexpr float heldScale = .98f, buttonCorner = 8;

int PanelShader(const Canvas& c) {                      // compiled when it is needed first, also after a change of the device
    if (!c.ctx->gpu) return -1;
    if (const int known = c.ctx->gpu->Shader(panelShader); known >= 0) return known;
    static_cast<rez::Gpu*>(c.ctx->gpu)->AddShader(panelShader, rez::ResourceText(SHADER_PANEL));
    return c.ctx->gpu->Shader(panelShader);
}
} // namespace

namespace icon {
const Shape arrow{16, 16, {{"M3.15 8H12.8M9.1 4.2L12.9 8L9.1 11.8", 1.8f}}};
const Shape back{16, 16, {{"M12.85 8H3.1M6.9 4.15L3.05 8L6.9 11.85", 1.2f}}};
const Shape play{16, 16, {{"M4.5 4.4C4.5 3.7 5.2 3.3 5.8 3.7L11.4 7.2C12 7.6 12 8.4 11.4 8.8L5.8 12.3C5.2 12.7 4.5 12.3 4.5 11.6Z"}}};
const Shape user{16, 16, {{"M4.6 4.6A3.45 3.45 0 1 1 11.5 4.6A3.45 3.45 0 1 1 4.6 4.6Z"}, {"M1.95 12C1.95 10 4.6 8.7 8 8.7S14 10 14 12S11.5 14.9 8 14.9S1.95 14 1.95 12Z"}}};
const Shape lock{16, 16, {{"M5.1 6.4V4.9C5.1 3 6.4 1.8 8.1 1.8S11.2 3 11.2 4.9V6.4", 1.35f}, {"M1.9 6.8C1.9 6.2 2.4 5.7 3 5.7H13.2C13.8 5.7 14.3 6.2 14.3 6.8V13.8C14.3 14.4 13.8 14.9 13.2 14.9H3C2.4 14.9 1.9 14.4 1.9 13.8Z"},
    {"M6.95 9.4A1.15 1.15 0 1 1 9.25 9.4A1.15 1.15 0 1 1 6.95 9.4Z", 0, 1, false, true}, {"M8.1 9.6V11.4", 1.15f, 1, false, true}}};
const Shape key{16, 16, {{"M5.85 6.3A4.25 4.25 0 1 1 14.35 6.3A4.25 4.25 0 1 1 5.85 6.3Z"}, {"M6.1 7.4L1.7 11.8C1.5 12 1.5 12.2 1.5 12.4V13.9C1.5 14.3 1.7 14.5 2.1 14.5H4.4L5.4 13.5V12.4H6.6L8.9 10.2Z"}, {"M9.2 5.7A1.15 1.15 0 1 1 11.5 5.7A1.15 1.15 0 1 1 9.2 5.7Z", 0, 1, false, true}}};
const Shape mail{16, 16, {{"M1 3.7C1 3 1.5 2.5 2.2 2.5H13.6C14.3 2.5 14.8 3 14.8 3.7V12.4C14.8 13.1 14.3 13.6 13.6 13.6H2.2C1.5 13.6 1 13.1 1 12.4Z"}, {"M.8 2.7L7.9 8.6L15 2.7", 1.15f, 1, false, true}}};
const Shape eye{16, 16, {{"M2.1 8C3.2 5.1 5.4 3.25 8 3.25S12.8 5.1 13.9 8C12.8 10.9 10.6 12.75 8 12.75S3.2 10.9 2.1 8Z"}, {"M6.2 8.1A1.75 1.75 0 1 1 9.7 8.1A1.75 1.75 0 1 1 6.2 8.1Z", 0, 1, false, true}, {"M8.1 7.1A.95 .95 0 1 1 10 7.1A.95 .95 0 1 1 8.1 7.1Z"}}};
const Shape eyeOff{16, 16, {eye.parts[0], eye.parts[1], eye.parts[2], {"M3.2 3.2L12.8 12.8", 2.6f, 1, false, true}, {"M3.2 3.2L12.8 12.8", 1.2f}}};
const Shape tick{16, 16, {{"M3.95 7.8L6.95 10.8L11.9 5.4", 1.45f}}};
const Shape chevronDown{16, 16, {{"M5 6.6L8 9.5L11 6.6", 1.3f}}};
const Shape chevronRight{16, 16, {{"M6.6 5L9.5 8L6.6 11", 1.3f}}};
} // namespace icon

void Panel(const Canvas& c, Box b, float radius, const Glow& g) {
    const int shader = PanelShader(c);
    if (shader < 0) return c.Frame(b, rez::alpha(rez::white, g.line), radius);
    rez::Quad q = c.Make(b.Grow(halo), 0, shader);
    const float round = 2 * (b.w + b.h) - (8 - 2 * rez::pi) * radius;
    q.Set(0, halo * c.z, halo * c.z, b.w * c.z, b.h * c.z).Set(1, radius * c.z, std::max(1.f, lineWidth * c.z), c.z, (12 + .1225f * round) * c.z);
    q.Set(2, g.line, g.ground, g.groundEnd, g.streak).Set(3, g.turn);
    c.Effect(q);
}
Glow Lit(float lit, float chosen) {
    lit = rez::unit(lit), chosen = rez::unit(chosen);
    const auto between = [&](float rest, float hot, float full) { return rez::lerp(rez::lerp(rest, hot, lit), full, chosen); };
    return {between(.075f, .27f, .66f), between(.008f, .034f, .062f), between(.004f, .024f, .062f), between(0, .5f, .95f)};
}
Glow Arriving(float age) {
    const float left = 1 - rez::smooth(rez::ramp(.55f, 1.4f, age));
    return {rez::lerp(.12f, .3f, left), .032f, .002f, .9f * left, .5f * (age - .3f)};
}
bool LitPanel(const Canvas& c, ImGuiID id, Box b, bool chosen, float radius) {
    const bool hot = c.Hot(b);
    LitFrame(c, b, c.Go(rez::sub(id, "lit"), hot, hoverWay), c.Go(rez::sub(id, "chosen"), chosen, hoverWay), radius);
    return hot;
}

bool MainButton(const Canvas& c, ImGuiID id, Box b, std::string_view text, const Shape& shape, int face, bool after, float lift) {
    const bool clicked = c.Click(id, b), hot = c.Over(b) && (!c.ctx->active), held = c.ctx->pressed == id && ImGui::IsMouseDown(0) && hot;
    const float lit = c.Go(rez::sub(id, "lit"), hot, hoverWay), down = c.Go(rez::sub(id, "down"), held, pressWay);
    const float k = rez::lerp(1, heldScale, down);
    const Canvas s = c.At(b.Center().x, b.Center().y).Scaled(k).Moving(down > 0 && down < 1);
    s.Fill({-b.w / 2, -b.h / 2, b.w, b.h}, rez::mix(rez::mix(buttonRest, buttonHot, lit), buttonHeld, down), buttonCorner);
    // the arrow stands behind the text, the triangle before it
    const float drawn = after ? 11.2f : 8.f, gap = after ? 8.9f : 6.6f, wide = s.Width(text, face), left = -(wide + gap + drawn) / 2 + (after ? -.8f : .9f);
    s.Text(after ? left : left + drawn + gap, .9f - lift, text, ink, face);
    s.Symbol(after ? left + wide + gap + drawn / 2 : left + drawn / 2, after ? .4f : .3f, shape, ink, icon::size);
    return clicked;
}

bool Toggle(const Canvas& c, ImGuiID id, float x, float y, bool& on) {
    const Box b{x, y, toggleW, toggleH};
    const bool clicked = c.Click(id, b);
    if (clicked) on = !on;
    const float t = c.Go(id, on, knobWay), lit = c.Go(rez::sub(id, "lit"), c.Hot(b), hoverWay), r = toggleH / 2;
    c.Fill(b, rez::alpha(rez::white, .085f * (1 - t)), r);
    if (t > 0) c.Fill(b.Grow(-.85f, -1), rez::alpha(rez::hex(0xf4f4f4), t), r - 1);
    if (lit > 0) c.Frame(b, rez::alpha(rez::white, .5f * lit * (1 - t)), r, 1);
    // away from both ends the knob turns from white to black, so it is never lost on the track
    c.Disc(x + rez::lerp(8.6f, toggleW - 9.1f, t), y + r, 7.3f, rez::mix(rez::hex(0xf2f2f2), rez::hex(0x0c0c0c), rez::smooth(rez::ramp(.25f, .75f, t))));
    return clicked;
}

bool DropDown(const Canvas& c, ImGuiID id, Box b, int& value, const char* const* names, int count, int face) {
    constexpr float row = 24, pad = 4, below = 4;
    const ImGuiID changed = rez::sub(id, "changed");
    const bool open = c.IsOpen(id), hot = c.Hot(b);
    if (c.Click(rez::sub(id, "head"), b)) {
        if (open) c.ctx->Close(id);
        else {
            auto& p = c.Open(id, {b.x, b.Bottom() + below, b.w, row * float(count) + 2 * pad}, [&value, names, count, face, changed](Canvas& o, rez::Popup& me) {
                const float t = rez::ease::standard(me.t), shift = (1 - t) * (me.foot > 0 ? 5.f : -5.f);
                const Canvas l = o.At(0, shift).Fade(t).Moving(t < 1);
                const Box all{0, 0, me.size.x, me.size.y};
                l.Shadow(all, 6, 9, rez::hex(0x000000, .55f), {0, 5});
                l.Fill(all, rez::hex(0x161616), 6);
                Panel(l, all, 6, {.16f, .02f, .005f});
                for (int i = 0; i < count; i++) {
                    const Box line{pad, pad + row * float(i), me.size.x - 2 * pad, row};
                    const float lit = o.Go(o.Id("row", i), o.Hot(line), hoverWay), here = i == value ? 1.f : 0.f;
                    l.Fill(line, rez::alpha(rez::white, .07f * lit), 4);
                    l.Text(line.x + 5, line.Center().y, names[i], rez::mix(theme::quiet, theme::text, std::max(lit, here)), face);
                    if (i == value) l.Symbol(line.Right() - 9, line.Center().y, icon::tick, theme::text, 11);
                    if (o.Click(o.Id("pick", i), line)) {
                        if (value != i) value = i, o.Set(changed, 1);
                        me.open = false;
                    }
                }
            }, b.h + below);
            p.in = .18f, p.out = .12f;
        }
    }
    LitFrame(c, b, c.Go(rez::sub(id, "lit"), hot || open, hoverWay) * .55f, 0, 5);
    const float turn = c.Go(rez::sub(id, "turn"), open, knobWay);
    c.Text(b.x + 9.75f, b.Center().y, names[std::clamp(value, 0, count - 1)], theme::text, face);
    c.Symbol(b.Right() - 13.4f, b.Center().y, icon::chevronDown, rez::hex(0xd8d8d8), icon::size, 1, 180 * turn);
    const bool now = c.Get(changed) > 0;
    if (now) c.Set(changed, 0);
    return now;
}
} // namespace q
