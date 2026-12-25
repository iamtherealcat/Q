#pragma once
#include "../headers/base.hpp"
// A unit is a pixel of the reference video. It shows a screen of 2560 x 1440 at three quarters of its size, so the window has
// 960 x 608 pixels on the screen: the live program draws 1 / dot pixels per unit.
namespace q::layout {
constexpr float dot = .75f;
constexpr float width = 720, height = 456, radius = 6;
constexpr float header = 18;                            // the line of the window signs; the pieces of a page never fly over it
constexpr float grip = 26;                              // the window is dragged by this height, where nothing else lies
constexpr float panelWide = 230, panelNarrow = 118;     // the left panel: sign-in, library and details
constexpr float cardX = 5, cardY = 3.5f;                // the corner of its dark card, whose sizes are in widgets/dust.hpp
struct Mark { float x, y, size; };                      // the Q: middle and diameter of the ring
constexpr Mark logoWide{122.4f, 223.3f, 68}, logoNarrow{66.2f, 189.2f, 40.4f};
constexpr float minimiseX = 686.6f, closeX = 707.65f, signY = 9.08f, signReach = 2.85f, signWidth = .9f;
// what breaks: the page below the header, the form below the switch, the content below the tabs
constexpr rez::Box breakPage{0, header, width, height - header}, breakForm{304, 118, 346, 292}, breakTab{372, 136, 340, 256};
constexpr float piecePage = 36, pieceForm = 24, pieceTab = 18;          // width of a piece
}
