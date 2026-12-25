#pragma once
#include "gpu.hpp"
#include "canvas.hpp"
#include <memory>

// The dark card on the left with its field of fine particles. It flows by itself and gives way to the pointer.
namespace q {
struct Dust {
    static constexpr float wide = 235.5f, narrow = 121.5f, tall = 448;      // sizes of the card; its corner lies at 5, 3.5
    bool Start(rez::Gpu& gpu);
    // once per frame before the drawing. panel: the card in units of the window, a narrower one squeezes the field; pointer in the
    // same units, far away when it is not there. The state follows from the series of dt, panel and pointer alone
    void Step(rez::Gpu& gpu, rez::Box panel, ImVec2 pointer, float dt, float clock);
    void Draw(const rez::Canvas& c, rez::Box panel, float opacity = 1) const;       // the card and the dots
    void Restart();                     // the state of the first frame, for scripts

private:
    struct State;
    std::shared_ptr<State> state;
};
} // namespace q
