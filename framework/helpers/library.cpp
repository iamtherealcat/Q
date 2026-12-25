#include "../headers/parts.hpp"
#include "../settings/theme.hpp"
#include "../headers/controls.hpp"

// The library: the heading with the rolling name, the list of games and the picture of the chosen one.
namespace q {
using rez::Box, rez::Canvas, rez::hex, rez::unit, rez::lerp;
namespace {
constexpr float left = 139.5f, rowWide = 232.5f, rowHigh = 49.5f, rowTop = 81.75f, rowStep = 54;
constexpr Poster::Place poster{{385, 21, 325.5f, 425}, 329, 1};
constexpr Box go{404.55f, 402, 286.2f, 29.25f};
constexpr Box label{139.5f, 51.75f, 0, 22.5f};
constexpr float labelPad = 6.6f, labelMiddle = 63.4f, tailLift = 1.7f;      // a name with letters below the line sits higher

// the rolling name: seconds
constexpr float hold = 2.6f, perLetter = .0125f, inTime = .32f, outTime = .085f, inWay = 20, outWay = 17, wideAfter = .1f, wideTime = .42f;
constexpr int order[]{2, 4, 3, 5, 1, 0, 4, 3, 1, 2, 0, 5};
constexpr int orders = int(std::size(order));
constexpr float hurry = 2.5f;                           // the picture changes quicker while another choice waits
constexpr rez::Way hover{.15f, rez::ease::css}, choose{.17f, rez::ease::css};

const char* const statusName[]{"Undetected", "On update", "Detected"};
// the original rounds the lines of every row to whole pixels of its screen: name, status and dot
constexpr float settle[][3]{{0, 0, 0}, {-.75f, -.75f, 0}, {-.75f, .75f, .75f}, {0, 0, 0}, {0, 0, 0}, {-.75f, -.75f, 0}};
constexpr ImU32 statusColour[]{hex(0x71d587), hex(0x808082), hex(0xf0708a)};

ImGuiID Key(const char* name) { return ImHashStr(name, 0, ImHashStr("q.library")); }

void Letters(const Canvas& c, const char* name, float x, float y, float t, bool in) {
    const int count = int(std::strlen(name));
    for (int i = 0; i < count; i++) {
        const float own = t - float(count - 1 - i) * perLetter;     // the last letter goes first
        float shift = 0, seen = 1;
        if (in) {
            const float way = rez::ease::outCubic(own / inTime);
            shift = inWay * (1 - way), seen = own <= 0 ? 0 : way;
        } else {
            const float way = unit(own / outTime);
            shift = -outWay * way * std::sqrt(way), seen = 1 - way;
        }
        if (seen > 0 && name[i] != ' ')
            // the width up to the letter and of the letter itself, so that the kerning of the word stays
            c.Moving(shift != 0).Glide(true, false).Fade(seen).Text(x + c.Width({name, size_t(i) + 1}, PageLabel) - c.Width({name + i, 1}, PageLabel), y + shift, {name + i, 1}, hex(0x101010), PageLabel);
    }
}
void Label(const Canvas& c, float age, int at) {
    const char *now = games[order[at % orders]].name, *old = games[order[(at + orders - 1) % orders]].name;
    const auto middle = [](const char* s) { return labelMiddle - (std::strpbrk(s, "gjpqy") ? tailLift : 0); };
    const float wide = c.Width(now, PageLabel), before = c.Width(old, PageLabel);
    const float w = lerp(before, wide, rez::smooth((age - wideAfter) / wideTime)) + 2 * labelPad;
    const Box b{label.x, label.y, w, label.h};
    c.Fill(b, rez::white, 4);
    rez::Clip k(c, b);
    if (age < outTime + perLetter * 20) Letters(k, old, b.x + labelPad, middle(old), age, false);
    Letters(k, now, b.x + labelPad, middle(now), age, true);
}
void Row(const Canvas& c, Parts& p, int i) {
    const Box b{left, rowTop + rowStep * float(i), rowWide, rowHigh};
    const Canvas k = c.In(i);
    if (k.Click(k.Id("row"), b) && i != p.model.game) p.model.Ask(Wish::Choose, i);
    const float chosen = k.Go(k.Id("chosen"), i == p.model.game, choose), lit = k.Go(k.Id("lit"), k.Hot(b), hover);
    LitFrame(c, b, lit, chosen);
    p.poster.Icon(c, {b.x + 6.6f, b.y + 7.65f, 34.2f, 34.2f}, i);
    c.Text(189.75f, b.y + 19 + settle[i][0], games[i].name, rez::white, RowName);
    const int s = int(games[i].status);
    c.Disc(191.75f, b.y + 30.5f + settle[i][2], 2.2f, statusColour[s]);
    c.Text(198.65f, b.y + 30.7f + settle[i][1], statusName[s], hex(0xc2c2c2), RowState);
    c.Symbol(359.3f, b.y + 24, icon::chevronRight, rez::mix(rez::mix(hex(0x787878), hex(0x969696), lit), rez::white, chosen), icon::size);
}
} // namespace

void DrawLibrary(Canvas& c, Parts& p) {
    auto& x = *c.ctx;
    // the page starts afresh when it was not drawn in the frame before
    const ImGuiID seen = Key("seen"), age = Key("age"), at = Key("at"), from = Key("from"), to = Key("to"), change = Key("change");
    const int last = x.store.GetInt(seen, -9);
    if (last != x.frame) {
        if (last != x.frame - 1) {
            if (last >= 0) x.store.SetInt(at, x.store.GetInt(at) + 1);
            x.store.SetFloat(age, 9);                   // the first name rests; only the time to the next one runs
            x.store.SetFloat(Key("wait"), 0);
            x.store.SetInt(from, p.model.game), x.store.SetInt(to, p.model.game), x.store.SetFloat(change, 1);
        } else {
            float wait = x.store.GetFloat(Key("wait")) + x.dt, a = x.store.GetFloat(age) + x.dt;
            if (wait >= hold) wait -= hold, a = wait, x.store.SetInt(at, x.store.GetInt(at) + 1);
            x.store.SetFloat(Key("wait"), wait), x.store.SetFloat(age, a);
            const bool waits = x.store.GetInt(to) != p.model.game;
            float t = std::min(1.f, x.store.GetFloat(change, 1) + x.dt / Poster::change * (waits ? hurry : 1));
            if (waits && t >= 1) x.store.SetInt(from, x.store.GetInt(to)), x.store.SetInt(to, p.model.game), t = 0;
            x.store.SetFloat(change, t);
        }
        x.store.SetInt(seen, x.frame);
    }
    const Canvas k = c.In("library");
    c.Text(139.55f, 34.1f, "The best cheats for", hex(0xdadada), PageHeading);
    Label(k, x.store.GetFloat(age), x.store.GetInt(at));
    for (int i = 0; i < gameCount; i++) Row(k, p, i);
    p.poster.Change(c, poster, x.store.GetInt(from), x.store.GetInt(to), x.store.GetFloat(change, 1), p.clock, p.shatter);
    if (MainButton(k, k.Id("go"), go, "Continue", icon::play, ActionName)) p.model.Ask(Wish::Open, p.model.game);
}
} // namespace q
