#pragma once
#include "gpu.hpp"
#include "canvas.hpp"
#include "shatter.hpp"

// The pictures of the games: painted with a filter that turns a picture into brush strokes, with a torn moving edge.
namespace q {
struct Poster {
    // where a picture stands (units): its dark card, the middle of its name and the size of that name
    struct Place { rez::Box box; float signY, signSize; };
    static constexpr int count = 6;
    static constexpr float change = 1.27f;      // seconds from one picture to the next in the video
    bool Start(rez::Gpu& gpu);
    void Draw(const rez::Canvas& c, const Place& at, int game, float clock) const;
    // the change of the picture in the library: the old one breaks like a page, its name fades. t 0 to 1, linear in time
    void Change(const rez::Canvas& c, const Place& at, int from, int to, float t, float clock, const Shatter& shatter) const;
    void Icon(const rez::Canvas& c, rez::Box box, int game) const;      // the small rounded tile of a row
    void Mark(const rez::Canvas& c, float x, float y, float size, int game) const;     // the sign without a tile, in the view while injecting

private:
    rez::Target painting[count];
    int shader = -1;
    void Paint(const rez::Canvas& c, rez::Box box, int game, float clock) const;        // below 0: the card alone
    void Sign(const rez::Canvas& c, const Place& at, int game, float opacity) const;       // emblem and name on the picture
};
} // namespace q
