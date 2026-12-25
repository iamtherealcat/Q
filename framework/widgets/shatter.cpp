#include "../headers/shatter.hpp"
#include "../headers/host.hpp"
#include "../data/shatter_ids.h"

namespace q {
namespace {
constexpr float flat = .85f;                // height of a cell over its width
constexpr float reveal = .54f, slower = .08f;       // seconds until the cracks have reached the lower edge, and more with fine pieces
constexpr float coarse = 36, fine = 24;     // widths of a piece
constexpr float hold = .10f;                // seconds from the crack to the start of a piece
constexpr float seconds = .50f, late = 1.95f, fade = .52f;      // the flight of a piece of a page
constexpr float rise = 150, higher = .50f;  // units it rises, and more of the height of the area
constexpr float gap = .088f;                 // a piece loses this much of a cell on every side
constexpr int corners = 48;                 // of a piece: a fan of 16 triangles, as in the shader
}
bool Shatter::Start(rez::Gpu& gpu) {
    if (!gpu.AddMesh("q.shatter", rez::ResourceText(SHATTER_HLSL), corners)) return false;
    shader = gpu.Shader("q.shatter");
    return true;
}
Shatter::Flight Shatter::Page(float height) { return {seconds, rise + higher * height, late, fade}; }
void Shatter::Draw(rez::Canvas& c, rez::Box area, float t, int seed, const std::function<void(rez::Canvas&)>& before, const std::function<void(rez::Canvas&)>& after, float size, rez::Box room, Flight flight) const {
    {
        rez::Clip k(c, area);
        rez::Canvas below = k.Dead();
        after(below);
    }
    auto* gpu = c.ctx->gpu;
    if (!gpu || t >= length) return;
    gpu->Begin(c.dl);
    {
        rez::Clip k(c, area);
        rez::Canvas above = k.Dead();
        above.opacity = 1;                  // the whole layer fades with the canvas
        before(above);
    }
    rez::Clip k(c, room);
    const float columns = std::max(1.f, std::round(area.w / size)), cell = area.w / columns, rows = std::max(1.f, std::round(area.h / (cell * flat)));
    rez::Quad q = c.Make(area, 0, shader);
    q.Set(0, c.z, t, float(seed % 97), cell).Set(1, columns, rows, reveal + slower * rez::unit((coarse - size) / (coarse - fine)), hold).Set(2, flight.seconds, flight.rise, gap * cell).Set(3, flight.late, flight.fade);
    gpu->EndPieces(c.dl, q, int(columns + 2) * int(rows + 2));
}
} // namespace q
