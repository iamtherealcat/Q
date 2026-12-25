#pragma once
#include "gpu.hpp"
#include "canvas.hpp"

// The liquid metal: the Q and the headings. A small procedural studio is mirrored in a rounded surface and drifts over it.
namespace q {
struct Metal {
    int logo = -1, heading = -1;
    bool Start(rez::Gpu& gpu);
    // (x, y) the middle of the ring, size: outer diameter of the ring in units
    void Logo(const rez::Canvas& c, float x, float y, float size, float clock, float opacity = 1) const;
    void Opening(const rez::Canvas& c, float x, float y, float size, float t, float opacity = 1) const;     // the same with the faster light of the intro
    // y as Canvas::Text: the middle of the capitals; returns the width
    float Text(const rez::Canvas& c, float x, float y, std::string_view text, int face, float clock) const;
private:
    struct Letters;
    std::shared_ptr<Letters> letters;
};
} // namespace q
