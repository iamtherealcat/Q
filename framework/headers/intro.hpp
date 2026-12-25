#pragma once
#include "parts.hpp"

// The start of the window: the big Q stands over the blurred page, goes out, and the page becomes sharp.
namespace q {
float IntroBlur(float t);               // radius in units of the blur over the whole window, t seconds after its first picture
float IntroVeil(float t);               // 0 to 1: how dark the window below is; draw black with this opacity over the blurred page
bool DrawIntro(rez::Canvas& c, Parts& p, float t);       // the big Q, on top of all; false when the intro is over
} // namespace q
