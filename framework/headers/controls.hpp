#pragma once
#include "canvas.hpp"
#include "shape.hpp"

// The controls that the sign-in page, the library and the details share.
namespace q {
// How a panel looks right now: opacities of white. The outline is as strong as `line` at the upper edge and gone at the lower one
struct Glow {
    float line = .075f;
    float ground = .008f, groundEnd = .004f;    // the fill at the upper and at the lower edge
    float streak = 0;                   // two opposite streaks of light on the outline
    float turn = 0;                     // where they are: 0 the middle of the upper and the lower edge, 1 once around, clockwise
};
void Panel(const rez::Canvas& c, rez::Box b, float radius, const Glow& glow);
// lit: 0 at rest, 1 the pointer is on it; chosen: 0 to 1, a focused field or the selected row. Both may be on their way
Glow Lit(float lit, float chosen);
// The cards of the details come with streaks that wander along the outline and fade: age in seconds since the page came
Glow Arriving(float age);
inline void LitFrame(const rez::Canvas& c, rez::Box b, float lit, float chosen, float radius = 6) { Panel(c, b, radius, Lit(lit, chosen)); }
// the same with its own hover state, kept under `id`; returns true while the pointer is on it
bool LitPanel(const rez::Canvas& c, ImGuiID id, rez::Box b, bool chosen, float radius = 6);

// The white main button: grey under the pointer, a little smaller while it is held. icon: before the text, or behind it (`after`)
bool MainButton(const rez::Canvas& c, ImGuiID id, rez::Box b, std::string_view text, const rez::Shape& icon, int face, bool after = false, float lift = 0);     // lift: of the text, whose lines the original rounds to whole pixels
bool Toggle(const rez::Canvas& c, ImGuiID id, float x, float y, bool& on);       // (x, y): the upper left corner
inline constexpr float toggleW = 36, toggleH = 20;
// A choice from a list that opens below. Returns true when `value` changed. `value` and the names must outlive the frame
bool DropDown(const rez::Canvas& c, ImGuiID id, rez::Box b, int& value, const char* const* names, int count, int face);

// Icons on a grid of 16 units: draw them with Symbol(x, y, shape, colour, 16) for the size they have in the original
namespace icon {
extern const rez::Shape arrow, play, user, lock, key, mail, eye, eyeOff, tick, chevronDown, chevronRight, back;
inline constexpr float size = 16;
}
} // namespace q
