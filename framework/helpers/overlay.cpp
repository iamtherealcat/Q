#include "../headers/parts.hpp"
#include "../settings/theme.hpp"
#include "../headers/controls.hpp"

// What lies over a page: the notice at the upper edge and the view while injecting. Places are units of the window.
namespace q {
using rez::Box, rez::Canvas;
namespace {
constexpr Box notice{264.4f, 14.2f, 191.2f, 36.8f};
constexpr float noticeRise = 6;                         // it comes from this far above
constexpr float signX = 288.4f, noticeY = 32.4f, noticeText = 307.6f;
constexpr float ringRadius = 7.85f, ringWidth = 1.65f, ringGap = 90, ringSpeed = 257;      // degrees, degrees a second
constexpr float lampStart = -.117f, lampSpeed = .149f;    // turns, turns a second
constexpr float checkIn = .06f;

constexpr float middle = 360;
constexpr float logoX = 319.2f, logoY = 202.9f, logoSize = 55.7f, arrowX = 363.9f, arrowY = 204.1f, markX = 406.3f, markY = 205.3f, markSize = 50;
constexpr float nameY = 257.2f, wordY = 278.8f;
constexpr Box track{256.5f, 303.2f, 207, 3};
constexpr float runLength = .25f, runSeconds = 1.25f, runStart = .06f;      // of the bar: part of the track, one passage, where it begins
} // namespace

void DrawNotice(Canvas& stage, Parts&, std::string_view text, float t, bool busy, float age) {
    if (t <= 0) return;
    const Canvas c = stage.In("notice").At(0, (t - 1) * noticeRise).Fade(t).Moving(t < 1);
    const float r = notice.h / 2;
    c.Fill(notice, rez::hex(0x101010), r);
    Panel(c, notice, r, {.2f, .05f, .004f, .8f, lampStart + lampSpeed * age});

    const float done = c.Go(c.Id("done"), !busy, {checkIn, rez::ease::css}), start = age * ringSpeed + ringGap / 2 - 30;
    if (done < 1) {
        c.Ring(signX, noticeY, ringRadius, rez::alpha(rez::white, .13f * (1 - done)), ringWidth);
        c.Arc(signX, noticeY, ringRadius, start, start + 360 - ringGap, rez::alpha(rez::white, 1 - done), ringWidth);
    }
    if (done > 0) {
        c.Disc(signX, noticeY, 8.65f * rez::lerp(.8f, 1, done), rez::alpha(rez::hex(0xf6f6f6), done));
        c.Symbol(signX, noticeY + .25f, icon::tick, rez::alpha(rez::hex(0x101010), done), icon::size);
    }
    c.Text(noticeText, noticeY - .6f, text, rez::hex(0xf2f2f2), NoticeText);
}

void DrawInjecting(Canvas& stage, Parts& p, int game, float t, float age) {
    if (t <= 0) return;
    const Canvas c = stage.In("injecting").Fade(t);
    p.metal.Logo(c, logoX, logoY, logoSize, p.clock);
    c.Symbol(arrowX, arrowY, icon::arrow, rez::hex(0xdcdcdc), icon::size);
    p.poster.Mark(c, markX, markY, markSize, game);
    c.Text(middle, nameY, games[std::clamp(game, 0, gameCount - 1)].name, rez::white, InjectName, .5f);
    c.Text(middle, wordY, "Injecting", rez::hex(0xb4b4b4), InjectWord, .5f);

    // the bar enters at the left end and leaves at the right one, cut by the round ends of the track
    c.Fill(track, rez::alpha(rez::white, .14f), track.h / 2);
    const float run = track.w * runLength, at = std::fmod(age / runSeconds + runStart, 1.f) * (track.w + run) - run;
    const float left = std::max(at, 0.f), right = std::min(at + run, track.w);
    if (right > left) c.Fill({track.x + left, track.y, right - left, track.h}, rez::white, std::min(track.h, right - left) / 2);
}
} // namespace q
