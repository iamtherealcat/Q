#include "../headers/parts.hpp"
#include "../settings/theme.hpp"
#include "../headers/controls.hpp"
#include "../headers/icons.hpp"

// The details of a game: its picture and name, three tabs, and the cards below them.
namespace q {
using rez::Box, rez::Canvas, rez::hex;
namespace {
constexpr float left = 377.75f, wide = 328.75f, right = 693;      // of the cards; where values end
constexpr float iconX = 398, textX = 414.25f, plainX = 391.8f, ruleX = 391;
constexpr Poster::Place picture{{137, 13, 224.5f, 429.5f}, 377, .8f};
constexpr Box inject{left, 402, wide, 31.5f};
constexpr float tabTop = 108, tabHigh = 22.5f, lineY = 129.4f, lineHigh = 1.4f;
constexpr ImU32 bright = hex(0xffffff), note = hex(0xbebebe), sign = hex(0xcac8c8), value = hex(0xfafafa), rule = hex(0xffffff, .05f);
constexpr rez::Way slide{.22f, rez::Bezier{.25f, 1, .5f, 1}}, hover{.15f, rez::ease::css};

const char* const tabs[]{"Overview", "Updates", "Settings"};
const char* const statusName[]{"Undetected", "On update", "Detected"};
constexpr ImU32 statusColour[]{hex(0x71d587), hex(0x7a7a7c), hex(0xe0504c)};
const char* const channels[]{"Release", "Beta", "Nightly"};
const char* const channelNote[]{"Stable release build", "Upcoming features first", "Latest experimental build"};
const char* const channelVersion[]{"v2.4.2", "v2.5.0", "v2.6.0"};
const char* const methods[]{"Automatic", "Standard", "Compatible"};
const char* const methodNote[]{"Let the product select its loading method.", "Use the standard loading method.", "Use the most compatible loading method."};
const char* const afters[]{"Keep open", "Minimize"};

// seconds since this page came: it starts afresh when it was not drawn in the frame before
float Age(const Canvas& c, ImGuiID id) {
    auto& s = c.ctx->store;
    const ImGuiID seen = rez::sub(id, 1), age = rez::sub(id, 2);
    const int last = s.GetInt(seen, -9), now = c.ctx->frame;
    if (last != now) s.SetFloat(age, last == now - 1 ? s.GetFloat(age) + c.ctx->dt : 0), s.SetInt(seen, now);
    return s.GetFloat(age);
}
// Two lights start at opposite corners when the page has come, run half around the card, slow down and fade
constexpr float lightFast = .33f, lightRun = 1.5f, lightStrong = .9f;     // first once in a hurry, then slowly
constexpr Box cards[][2]{{{left, 141.75f, wide, 126.75f}, {left, 276.75f, wide, 112.5f}}, {{left, 141.75f, wide, 236.25f}, {}}, {{left, 141.75f, wide, 113.25f}, {left, 263.25f, wide, 126}}};
Glow Light(const Box& b, float age) {
    const float quick = age / lightFast, u = std::max(age - lightFast, 0.f) / lightRun, half = b.w + b.h;
    Glow g = Arriving(9);                               // the card at rest
    g.streak = lightStrong * (quick < 1 ? rez::smooth(rez::ramp(.1f, .8f, quick)) : 1 - rez::smooth(rez::ramp(.22f, .8f, u)));
    g.turn = (half * (quick < 1 ? quick : rez::ease::outCubic(u)) - b.w / 2) / (2 * half);
    return g;
}
void Card(const Canvas& c, const Box& b, float age) { Panel(c, b, 6, Light(b, age)); }
void Name(const Canvas& c, float x, float y, const char* name, const char* text, float gap) {
    c.Text(x, y, name, bright, CardName);
    c.Text(x, y + gap, text, note, CardNote);
}
void Rule(const Canvas& c, float y) { c.Fill({ruleX, y, right - ruleX, .75f}, rule); }

void Overview(const Canvas& c, Parts& p, float age) {
    auto& m = p.model;
    m.channel = std::clamp(m.channel, 0, int(std::size(channels)) - 1);
    Card(c, cards[0][0], age);
    DropDown(c, c.Id("channel"), {593.25f, 150.75f, 99.75f, 25.5f}, m.channel, channels, int(std::size(channels)), ActionName);
    c.Symbol(iconX, 164, glyph::layers, sign, glyph::size);
    Name(c, textX, 158.4f, "Build channel", channelNote[m.channel], 11.35f);
    Rule(c, 187.1f);
    c.Symbol(iconX, 205, glyph::box, sign, glyph::size);
    Name(c, textX, 198.3f, "Client version", "Current product version", 11.35f);
    c.Text(right, 204.6f, channelVersion[m.channel], value, CardValue, 1);
    Rule(c, 227.25f);
    c.Symbol(iconX, 245, glyph::crown, sign, glyph::size);
    Name(c, textX, 238.4f, "Subscription", "Your product access", 12.4f);
    c.Text(right, 240, "Active", value, CardValue, 1);
    c.Text(right, 254.1f, "28 days left", note, CardNote, 1);

    Card(c, cards[0][1], age);
    c.Text(plainX, 294.8f, "Injection preferences", bright, CardHead);
    Toggle(c, c.Id("notify"), 657, 314.1f, m.notify);
    c.Symbol(397, 323, glyph::tick, sign, glyph::size);
    Name(c, textX, 315.1f, "Injection notification", "Show a completion message", 13.4f);
    Rule(c, 344.25f);
    Toggle(c, c.Id("minimise"), 657, 356.4f, m.minimise);
    c.Symbol(397, 365, glyph::minus, sign, glyph::size);
    Name(c, textX, 357.8f, "Minimize after injection", "Hide the loader after injection", 13.4f);
}
void Updates(const Canvas& c, Parts& p, float age) {
    struct Entry { const char *name, *text; float y, gap, dot; };
    static constexpr Entry list[]{{"Release channel", "Stable builds for everyday use", 214.4f, 10.9f, 216}, {"Beta channel", "Try upcoming features before release", 265.5f, 11.6f, 267.8f},
                                  {"Nightly channel", "The latest experimental client builds", 317, 12.4f, 319.6f}};
    Card(c, cards[1][0], age);
    c.Text(plainX, 163.2f, "What's new", bright, CardHead);
    c.Text(plainX, 184.5f, "Product updates and release notes", note, CardNote);
    for (int i = 0; i < 3; i++) {
        c.Disc(394.1f, list[i].dot, 2.4f, rez::mix(hex(0x7c7c7c), bright, c.Go(c.Id("dot", i), i == p.model.channel, hover)));
        Name(c, 404.8f, list[i].y, list[i].name, list[i].text, list[i].gap);
        if (i < 2) Rule(c, i ? 298.5f : 246.75f);
    }
    c.Text(plainX, 365.2f, "Choose your preferred channel in Overview", note, CardNote);
}
int method = 0, after = 0;                              // the open lists keep hold of them, so they stand still
void Settings(const Canvas& c, Parts& p, float age) {
    Card(c, cards[2][0], age);
    c.Symbol(iconX, 163, glyph::layers, bright, glyph::size);
    c.Text(textX, 162.2f, "Injection settings", bright, CardHead);
    Rule(c, 183);
    DropDown(c, c.Id("method"), {568.5f, 195, 124.5f, 26.25f}, method, methods, int(std::size(methods)), ActionName);
    Name(c, plainX, 200.5f, "Injection method", "Choose a loading method", 13.4f);
    c.Text(plainX, 241, methodNote[method], note, CardNote);

    Card(c, cards[2][1], age);
    c.Symbol(397, 284, glyph::gear, bright, glyph::size);
    c.Text(textX, 283.6f, "Injection behavior", bright, CardHead);
    Rule(c, 303.75f);
    // the same choice as the switch in the overview; the open list writes it after this page was drawn
    if (DropDown(c, c.Id("after"), {568.5f, 312.75f, 124.5f, 26.25f}, after, afters, int(std::size(afters)), ActionName)) p.model.minimise = after != 0;
    else if (!c.IsOpen(c.Id("after"))) after = p.model.minimise;
    Name(c, plainX, 319.8f, "After injection", "Loader window behavior", 12.7f);
    Rule(c, 348.75f);
    Toggle(c, c.Id("notify"), 657, 359.25f, p.model.notify);
    Name(c, plainX, 361.8f, "Injection notification", "Show a success message", 12.5f);
}
} // namespace

void DrawDetails(Canvas& c, Parts& p, int game) {
    const Canvas k = c.In("details");
    auto& m = p.model;
    p.poster.Draw(c, picture, game, p.clock);
    const Box back{376, 19, 86, 20};
    if (k.Click(k.Id("back"), back)) m.Ask(Wish::Back);
    const float on = k.Go(k.Id("back.lit"), k.Hot(back), hover);
    c.Symbol(384, 28, glyph::back, rez::mix(hex(0xc8c8c8), bright, on), glyph::size);
    c.Text(395, 29.1f, "Back to Library", rez::mix(hex(0xb0b0b0), bright, on), CardNote);
    c.Text(378.15f, 61.2f, games[game].name, bright, GameTitle);
    const int s = int(games[game].status);
    c.Disc(381.65f, 85.5f, 2.2f, statusColour[s]);
    const float end = 390.25f + c.Text(390.25f, 84, statusName[s], value, GameState);
    c.Fill({end + 9, 80.25f, .75f, 8.25f}, rez::hex(0xffffff, .16f));
    c.Text(end + 17.4f, 84, games[game].guard, note, GameState);

    constexpr float each = wide / 3;
    c.Fill({left, lineY + .3f, wide, .75f}, rule);
    for (int i = 0; i < 3; i++) {
        const Box b{left + each * float(i), tabTop, each, tabHigh};
        if (k.Click(k.Id("tab", i), b) && i != m.tab) m.Ask(Wish::Tab, i);
        const float lit = k.Go(k.Id("tab.lit", i), i == m.tab || k.Hot(b), hover), here = k.Go(k.Id("tab.on", i), i == m.tab, hover);
        c.Fill(b, hex(0xffffff, .026f * lit), 3, ImDrawFlags_RoundCornersTop);
        c.Text(b.Center().x - (i == 2 ? .75f : 0), 119.2f, tabs[i], rez::mix(hex(0xaeaeae), value, std::max(here, lit * .6f)), TabName, .5f);
    }
    c.Fill({left + each * k.Go(k.Id("line"), float(m.tab), slide), lineY, each, lineHigh}, hex(0xe6e2e2), .7f);
    if (MainButton(k, k.Id("inject"), inject, "Inject", icon::play, ActionName, false, 1.6f)) m.Ask(Wish::Inject, game);
}
void DrawTab(Canvas& c, Parts& p, int, int tab) {
    const Canvas k = c.In("tab").In(tab);
    const float age = Age(k, ImHashStr(tabs[std::clamp(tab, 0, 2)], 0, ImHashStr("q.details")));
    (tab == 0 ? Overview : tab == 1 ? Updates : Settings)(k, p, age);
    const ImGuiID gone = ImHashStr("q.details.leaving");
    if (tab == p.model.tab) return;
    // while this one breaks, the lights of the cards that come are seen on it already
    const float since = Age(k, rez::sub(gone, tab));
    for (const Box& b : cards[std::clamp(p.model.tab, 0, 2)]) {
        Glow g = Light(b, since);
        g.line = g.ground = g.groundEnd = 0;
        if (b.w > 0) Panel(k, b, 6, g);
    }
}
} // namespace q
