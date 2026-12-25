#pragma once
#include "shape.hpp"

// The icons of the cards, traced on a grid of 22 units: draw them with Symbol(x, y, shape, colour, glyph::size)
namespace q::glyph {
extern const rez::Shape layers, box, crown, tick, minus, gear, back, download, bell;
inline constexpr float size = 22;
}
