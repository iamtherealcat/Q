#include "../headers/intro.hpp"

// Measured in the video, frame by frame at 59.94 pictures a second: nothing moves, only the big Q comes and goes over the blurred page.
namespace q {
namespace {
constexpr float frame = 1 / 59.94f;
constexpr float ringX = 358.9f, ringY = 231.9f, ringSize = 234.5f;
// the first picture is drawn at t = one frame, so every moment lies one frame after its number in the video
constexpr float comes = .3f * frame, coming = 19.5f * frame;           // opacity, smoothstep
constexpr float goes = 205.9f * frame, going = 8.7f * frame;
constexpr float sharpens = 202.5f * frame, sharpening = 38 * frame;     // the blur, quadratic towards 0
constexpr float fullBlur = 36.8f;                                       // sigma in units
constexpr float ends = sharpens + sharpening;
} // namespace

float IntroBlur(float t) {
    const float left = 1 - rez::unit((t - sharpens) / sharpening);
    return fullBlur * left * left;
}
float IntroVeil(float) { return 0; }                                    // the page is blurred, not darkened
bool DrawIntro(rez::Canvas& c, Parts& p, float t) {
    const float seen = rez::smooth((t - comes) / coming) * (1 - rez::smooth((t - goes) / going));
    if (seen > 0) p.metal.Opening(c, ringX, ringY, ringSize, t, seen);
    return t < ends;
}
} // namespace q
