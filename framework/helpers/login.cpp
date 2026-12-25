#include "../headers/parts.hpp"
#include "../settings/theme.hpp"
#include "../headers/controls.hpp"

// The sign-in page: the switch, and one of three forms below it. Places are units of the window.
namespace q {
using rez::Box, rez::Canvas, rez::Clip;
namespace {
constexpr float middle = 477;                           // of the form
constexpr Box switchBox{367.6f, 65, 214.4f, 32}, pill{369.6f, 66.85f, 103.5f, 28.25f};
constexpr float pillKey = 476.4f;                       // the left edge of the pill on the right side
constexpr rez::Way pillWay{.31f, {1 / 3.f, 0, 2 / 3.f, 1}};         // the middle of the way comes after half of the time
constexpr Box field{312.75f, 225.9f, 328.5f, 34.4f}, action{312.75f, 367.9f, 328.5f, 38.25f};
constexpr float passwordDown = 68.5f, keyDown = 24.8f;  // the lower fields against the first one
constexpr float labelUp = 8.3f, labelUpKey = 10.2f, iconX = 19.25f, entryX = 34.7f, eyeX = 312.75f, entryY = 16.9f, hintUp = 1.2f;         // against the corner of a field
constexpr float headingY = 147, introY = 181.8f, linkY = 343.7f, helpY = 302.3f;
constexpr ImU32 intro = rez::hex(0xb7b7b7), hint = rez::hex(0xaeaeae), link = rez::hex(0xaaaaaa), value = rez::hex(0xececec), sign = rez::hex(0xc4c4c4);
constexpr float dotPitch = 5.26f, dotRadius = 1.47f;
constexpr float corner = 7.4f;
constexpr size_t longest = 64;
constexpr float letterIn = .18f;                        // seconds until a new letter is fully there
constexpr rez::Way hintWay{.2f, rez::ease::css}, caretWay{.08f, rez::ease::cssOut}, stateWay{.2f, rez::ease::css};

struct Entry {
    const char* name; const char* label; const char* hint;
    const rez::Shape* icon;
    std::string* text;
    float down = 0;
    bool secret = false;
    float above = labelUp;
};
int Next(std::string_view s, int at) {
    unsigned c = 0;
    return at + std::max(1, ImTextCharFromUtf8(&c, s.data() + at, s.data() + s.size()));
}

void StartTyping(const Canvas& c, ImGuiID typing) {
    ImGuiContext& g = *ImGui::GetCurrentContext();
    g.NavNextActivateId = typing, g.NavNextActivateFlags = ImGuiActivateFlags_PreferInput;
    c.Set(c.Id("clicked"), 1);
}

// The letters are ours (each one fades in, dots stand for a password), ImGui edits the text below them unseen
void DrawEntry(const Canvas& form, Parts& p, const Entry& e) {
    const Canvas c = form.At(field.x, field.y + e.down).In(e.name);
    const Box all{0, 0, field.w, field.h};
    const ImGuiID id = c.Id("text");
    ImGui::PushID(int(id));
    const ImGuiID typing = ImGui::GetID("##field");
    ImGui::PopID();
    const bool focused = c.live && ImGui::GetActiveID() == typing;
    const float glow = c.Go(c.Id("focus"), focused, stateWay);
    if (e.secret) {
        const Box spot = Box::Around({eyeX, entryY}, 24, 24);
        if (c.Over(spot) && ImGui::IsMouseClicked(0)) c.Set(c.Id("typing on"), focused);
        if (c.Click(c.Id("eye"), spot)) {
            p.model.readable = !p.model.readable;
            if (c.Get(c.Id("typing on"))) StartTyping(c, typing);           // the click took it away
        }
        const float lit = c.Go(c.Id("eye lit"), c.Hot(spot), stateWay), open = c.Go(c.Id("eye open"), p.model.readable, stateWay);
        const ImU32 tone = rez::mix(rez::hex(0xcdcdcd), rez::white, lit);
        c.Symbol(eyeX, entryY, icon::eye, rez::alpha(tone, 1 - open), icon::size);
        c.Symbol(eyeX, entryY, icon::eyeOff, rez::alpha(tone, open), icon::size);
    }
    LitFrame(c, all, c.Go(c.Id("lit"), c.Hot(all), stateWay), glow, corner);
    c.Text(middle - field.x, -e.above, e.label, rez::white, LoginLabel, .5f);
    c.Symbol(iconX, entryY, *e.icon, rez::mix(sign, rez::white, glow), icon::size);

    const Box room{entryX, 4, (e.secret ? eyeX - 14 : field.w - 10) - entryX, field.h - 8};
    std::string& text = *e.text;
    {
        const Clip k(c, {room.x - 1, 0, room.w + 2, field.h});
        // a click anywhere in the frame starts typing, one on the letters also places the caret
        if (c.Hot(all) && ImGui::GetMouseCursor() == ImGuiMouseCursor_Arrow) ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
        if (c.Press(all)) StartTyping(c, typing);
        k.Field(id, room, text, {}, rez::none, rez::none, e.secret && !p.model.readable ? LoginDots : LoginEntry,
                e.secret && !p.model.readable ? ImGuiInputTextFlags_Password : 0, int(longest));

        ImGuiInputTextState* state = focused ? ImGui::GetInputTextState(typing) : nullptr;
        if (state && c.Get(c.Id("clicked"))) {          // focus by a click selects nothing
            if (state->HasSelection()) state->ClearSelection();
            c.Set(c.Id("clicked"), 0);
        }

        const float shown = c.Go(c.Id("readable"), e.secret ? p.model.readable : true, stateWay);
        // the place before the letter that begins at this byte
        const auto place = [&](int byte, int count) {
            const float wide = byte ? k.Width(std::string_view(text).substr(0, size_t(byte)), LoginEntry) : 0;
            return rez::lerp(dotPitch * float(count) + (count ? .4f : 0), wide, shown);
        };
        const float scroll = state ? state->Scroll.x / c.z : 0, left = room.x - scroll, y = entryY;
        const int size = int(text.size());
        const int cursor = state ? std::min(state->GetCursorPos(), size) : -1;
        const int from = state && state->HasSelection() ? std::min(std::min(state->GetSelectionStart(), state->GetSelectionEnd()), size) : 0;
        const int to = state && state->HasSelection() ? std::min(std::max(state->GetSelectionStart(), state->GetSelectionEnd()), size) : 0;
        const float empty = k.Go(k.Id("hint"), text.empty(), hintWay);
        k.Text(room.x, y - (e.secret ? hintUp : 0), e.hint, rez::alpha(hint, empty), LoginEntry);

        float caret = 0, start = 0, end = 0;
        int count = 0;
        struct Letter { int at, next; float x, there; };
        Letter letters[longest + 1];
        int n = 0;
        for (int at = 0; at <= size; count++) {
            const bool real = at < size;
            const float x = place(at, count);
            if (at == cursor) caret = x;
            if (at == from) start = x;
            if (at == to) end = x;
            if (!real) break;
            const int next = Next(text, at);
            const float there = k.Tween(k.Id("letter", count), true, letterIn);
            if (n <= int(longest)) letters[n++] = {at, next, x, there};
            at = next;
        }
        for (int i = count; i <= int(longest); i++) k.Set(k.Id("letter", i), 0);
        if (to > from) k.Fill({left + start, y - 6, end - start, 12}, rez::alpha(rez::white, .22f), 1.5f);
        for (int i = 0; i < n; i++) {
            const Letter& l = letters[i];
            if (shown > 0) {
                // with its pair spacing to the letter before
                const std::string_view own = std::string_view(text).substr(size_t(l.at), size_t(l.next - l.at));
                const float right = k.Width(std::string_view(text).substr(0, size_t(l.next)), LoginEntry);
                k.Glide(true, false).Text(left + (shown < 1 ? l.x : right - k.Width(own, LoginEntry)), y, own, rez::alpha(value, l.there * shown), LoginEntry);
            }
            if (shown < 1) k.Disc(left + 2.45f + (i ? l.x - .4f * (1 - shown) : 0), y + .7f, dotRadius, rez::alpha(rez::white, l.there * (1 - shown)));
        }
        if (state) {
            const ImGuiID glide = k.Id("caret");
            if (!k.Get(k.Id("caret was"))) k.Put(glide, caret);
            const float x = left + k.Go(glide, caret, caretWay) + (cursor ? rez::lerp(-.8f, .5f, shown) : -.4f);
            const bool on = state->CursorAnim <= 0 || std::fmod(state->CursorAnim, 1.2f) <= .8f;
            const float seen = k.Go(k.Id("blink"), on, {.1f, rez::ease::css});
            k.Fill({x, y - 5.2f, .95f, 11.6f}, rez::alpha(rez::hex(0xc8c8c8), seen));
        }
        k.Set(k.Id("caret was"), state != nullptr);
    }
}
bool DrawAction(const Canvas& c, const char* text) {
    return MainButton(c, c.Id("action"), action, text, icon::arrow, LoginAction, true);      // the enter key: ui/flow.cpp
}
void DrawHead(const Canvas& c, Parts& p, const char* title, int face, const char* line) {
    const float wide = c.Width(title, face);
    p.metal.Text(c, middle - wide / 2, headingY, title, face, p.clock);
    c.Text(middle, introY, line, intro, LoginIntro, .5f);
}
} // namespace

void DrawSwitch(Canvas& stage, Parts& p, Form form) {
    const Canvas c = stage.In("switch");
    const bool key = form == Form::Key;
    const Box left{switchBox.x, switchBox.y, switchBox.w / 2, switchBox.h}, right = left.Move(left.w, 0);
    // from the page for a lost password both sides lead away
    if (c.Click(c.Id("sign in"), left) && form != Form::SignIn) p.model.Ask(Wish::Form, int(Form::SignIn));
    if (c.Click(c.Id("key"), right) && !key) p.model.Ask(Wish::Form, int(Form::Key));
    Panel(c, switchBox, switchBox.h / 2, {.1f, .045f, .045f});
    const float t = c.Go(c.Id("pill"), key, pillWay);
    const Box now{rez::lerp(pill.x, pillKey, t), pill.y, pill.w, pill.h};
    const float centre[]{pill.Center().x, pillKey + pill.w / 2};
    const char* const names[]{"Sign in", "License key"};
    const auto words = [&](const Canvas& w, bool dark) {
        for (int i = 0; i < 2; i++) {
            const float lit = dark ? 1 : c.Go(c.Id("lit", i), c.Hot(i ? right : left), stateWay);
            w.Text(centre[i], 81.6f, names[i], dark ? rez::hex(0x080808) : rez::mix(rez::hex(0xf0f0f0), rez::white, lit), LoginSwitch, .5f);
        }
    };
    words(c, false);
    c.Fill(now, rez::white, now.h / 2);
    // under the pill the same words are dark: they change exactly along its edge
    const Clip k(c, {now.x + 2, now.y, now.w - 4, now.h});
    words(k, true);
}

void DrawForm(Canvas& stage, Parts& p, Form form) {
    const Canvas c = stage.In("form").In(int(form));
    Model& m = p.model;
    if (form == Form::SignIn) {
        DrawHead(c, p, "Get back in", Heading, "Sign in to your Une account to continue.");
        DrawEntry(c, p, {"user", "Username", "Your username", &icon::user, &m.user});
        DrawEntry(c, p, {"password", "Password", "Your password", &icon::lock, &m.password, passwordDown, true});
        const char* lost = "Forgot password?";
        const float wide = c.Width(lost, LoginCaption), end = field.Right() + .2f;
        const Box spot{end - wide - 4, linkY - 9, wide + 8, 18};
        if (c.Click(c.Id("lost"), spot)) {
            if (m.mail.empty()) m.mail = m.user;
            m.Ask(Wish::Form, int(Form::Reset));
        }
        c.Text(end, linkY, lost, rez::mix(link, rez::white, c.Go(c.Id("lost lit"), c.Hot(spot), stateWay)), LoginCaption, 1);
        if (DrawAction(c, "Continue")) m.Ask(Wish::Verify);
    } else if (form == Form::Key) {
        DrawHead(c, p, "Your key. Your access.", HeadingKey, "Activate your license to continue to Une.");
        DrawEntry(c, p, {"key", "License key", "Enter your license key", &icon::key, &m.key, keyDown, false, labelUpKey});
        c.Text(field.x + .1f, helpY, "Use the key supplied with your subscription.", link, LoginCaption);
        if (DrawAction(c, "Continue")) m.Ask(Wish::Verify);
    } else {
        DrawHead(c, p, "Reset password", Heading, "Enter your email to recover your account.");
        DrawEntry(c, p, {"mail", "Email address", "Your email address", &icon::mail, &m.mail});
        if (DrawAction(c, "Send reset link")) m.Ask(Wish::SendLink);
    }
}
} // namespace q
