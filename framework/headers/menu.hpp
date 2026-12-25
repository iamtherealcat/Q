#pragma once
#include "host.hpp"
#include "parts.hpp"

namespace q {
void Fonts(rez::FontSet& set);

struct Menu : Parts {
    float x = 0, y = 0, scale = 1 / layoutDot;          // place in pixels at 100 %, pixels per unit
    static constexpr float layoutDot = .75f;
    bool close = false, minimised = false;              // asked for by the signs; whoever shows the window carries it out and clears it
    bool Start(rez::Gpu& gpu);
    void Before(rez::Gpu& gpu, const rez::Context& ctx);
    void Draw(rez::Canvas& stage);
    void Over(rez::Canvas& stage);
    rez::Box Window() const;                            // pixels at 100 %
    void Intro() { intro = 0; }                         // plays the intro from its first picture
    bool Busy() const;                                  // something runs that takes no input meanwhile
    // window x y | scale s | clock t | page login/library/details | form 0-2 | game n | tab n | skip (ends what is running)
    // user text | password text | key text | mail text (put into the field; without a text: empty)
    // intro [t] | verify | send | open | back | inject: as if clicked; choose n
    // go login/library/details | goform 0-2 | gotab 0-2: breaks the way there
    // break page/form/tab t [to]: this change stands still at t seconds; break run: it goes on
    // seed n: the cracks of the next change | notice text...
    void Command(const std::vector<std::string>& words);

private:
    enum class Part { None, Page, Form, Tab };
    struct Change {                                     // the old side of what breaks; the new one is the model
        Part part = Part::None;
        float t = 0;
        bool still = false;
        Page page = Page::Login;
        Form form = Form::SignIn;
        int game = 0, tab = 0, seed = 1;
    };
    struct Notice {
        std::string text;
        bool on = false, busy = false;
        float t = 0, age = 0, left = 0;                 // 0 to 1, seconds since it came, seconds until it goes
    };
    enum class Task { None, Verify, Verified, Send, Inject, Injected };
    rez::Gpu* gpu = nullptr;
    ImVec2 grip{};
    Change change;
    Notice notice;
    Task task = Task::None;
    float age = 0;                                      // of the task
    float haze = 0, injecting = 0;                      // the view while injecting: 0 to 1, its age
    float intro = -1;                                   // seconds since its first picture, below 0: none
    int seed = 1;
    float dot = 1;                                      // pixels of the target per pixel at 100 %

    void Advance(float dt);
    void Carry(Wish wish, int about);                   // what a click asks for
    void Say(const char* text, bool busy, float stay);
    void Begin(Task next) { task = next, age = 0; }
    void Break(Part part);                              // from what is shown now; change the model afterwards
    void Finish();
    void DrawPage(rez::Canvas& c, Page page, Form form, int game, int tab);
    void DrawContent(rez::Canvas& c, Page page, Form form, int game, int tab);
    void Signs(const rez::Canvas& c);
    void DrawSigns(const rez::Canvas& c) const;
    void Blur(const rez::Canvas& c, float sigma, float veil, float amount) const;
};
} // namespace q
