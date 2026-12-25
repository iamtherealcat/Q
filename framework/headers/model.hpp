#pragma once
#include "canvas.hpp"

// What the user has set and what the pages ask for. The pages only draw and report; ui/flow.cpp carries the wishes out.
namespace q {
enum Face { Body, BodyMedium, BodyStrong, Small, SmallMedium, Title, Lead, Round, RoundStrong, Heading,
            HeadingKey, LoginIntro, LoginEntry, LoginCaption, LoginDots, LoginLabel, LoginSwitch, LoginAction, NoticeText, InjectName, InjectWord, 
    PageHeading, PageLabel, RowName, RowState, GameTitle, GameState, TabName, CardHead, CardName, CardNote, CardValue, ActionName,   // library and details
    FaceCount };      // text roles, sizes in ui/fonts.cpp

enum class Page { Login, Library, Details };
enum class Form { SignIn, Key, Reset };
enum class Status { Undetected, Update, Detected };
struct Game { const char* name; Status status; const char* guard; };
inline constexpr Game games[]{{"Counter-Strike 2", Status::Undetected, "VAC Live"}, {"VALORANT", Status::Update, "Riot Vanguard"}, {"Apex Legends", Status::Undetected, "Easy Anti-Cheat"},
                              {"Rust", Status::Detected, "Easy Anti-Cheat"}, {"Minecraft", Status::Undetected, "None"}, {"Grand Theft Auto V", Status::Update, "BattlEye"}};
inline constexpr int gameCount = 6;

enum class Wish { None, Form, Verify, SendLink, Choose, Open, Back, Tab, Inject, Minimise, Close };
struct Model {
    Page page = Page::Login;
    Form form = Form::SignIn;
    std::string user, password, key, mail;
    bool readable = false;              // the password is shown
    int game = 0;                       // the row that is lit in the library
    int tab = 0;                        // of the details: overview, updates, settings
    int channel = 0;                    // release, beta, ...
    bool notify = true, minimise = false;
    Wish wish = Wish::None;
    int about = 0;                      // of the wish: the form, game or tab
    void Ask(Wish w, int what = 0) { wish = w, about = what; }
};
} // namespace q
