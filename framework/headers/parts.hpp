#pragma once
#include "model.hpp"
#include "metal.hpp"
#include "dust.hpp"
#include "shatter.hpp"
#include "poster.hpp"

// What the pages share, and the pages themselves. Each draws in units with the corner of the window as origin.
namespace q {
struct Parts {
    Model model;
    Metal metal;
    Dust dust;
    Shatter shatter;
    Poster poster;
    float clock = 0;                    // seconds since the window appeared
};
// ui/login.cpp
void DrawSwitch(rez::Canvas& c, Parts& p, Form form);            // Sign in | License key, stays while the form below breaks
void DrawForm(rez::Canvas& c, Parts& p, Form form);              // all below the switch
// ui/library.cpp
void DrawLibrary(rez::Canvas& c, Parts& p);
// ui/details.cpp: everything but the content below the tabs, and that content
void DrawDetails(rez::Canvas& c, Parts& p, int game);
void DrawTab(rez::Canvas& c, Parts& p, int game, int tab);
// ui/overlay.cpp: the notice at the upper edge (t: 0 hidden to 1 shown; busy: turning ring, else a check mark), the view while injecting
void DrawNotice(rez::Canvas& c, Parts& p, std::string_view text, float t, bool busy, float age);
void DrawInjecting(rez::Canvas& c, Parts& p, int game, float t, float age);
} // namespace q
