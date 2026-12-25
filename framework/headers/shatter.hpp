#pragma once
#include "gpu.hpp"
#include "canvas.hpp"
#include "../settings/layout.hpp"
#include <functional>

// The change of a page: the old picture cracks from top to bottom, its torn pieces turn in space and rise, the new one lies
// still below and is seen through the gaps.
namespace q {
struct Shatter {
    struct Flight { float seconds, rise, late, fade; };     // of a piece: how long, units it rises, exponent of the rise, part of it before the piece fades
    int shader = -1;
    bool Start(rez::Gpu& gpu);
    // t: seconds since the change began; seed: other cracks. Both sides are drawn live, clipped to `area` (units); `before`
    // has to cover the area with its ground. size: width of a piece. They fly as far as `room`
    void Draw(rez::Canvas& c, rez::Box area, float t, int seed, const std::function<void(rez::Canvas&)>& before, const std::function<void(rez::Canvas&)>& after,
              float size, rez::Box room, Flight flight) const;
    void Draw(rez::Canvas& c, rez::Box area, float t, int seed, const std::function<void(rez::Canvas&)>& before, const std::function<void(rez::Canvas&)>& after, float size) const {
        Draw(c, area, t, seed, before, after, size, {-14, layout::header, layout::width + 28, layout::height - layout::header}, Page(area.h));
    }
    static Flight Page(float height);                       // how a page of this height breaks
    static constexpr float length = 1.27f;     // seconds of the whole change
};
} // namespace q
