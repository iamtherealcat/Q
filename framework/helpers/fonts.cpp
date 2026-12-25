#include "../headers/menu.hpp"
#include "../data/ids.h"
#include "../data/pages_ids.h"
namespace q {
namespace {
// the original counts a font by its line height in whole pixels of the screen, a menu by its em in units
constexpr float Em(float pixels) { return pixels * .75f / 1.21f; }             // Inter
constexpr float RoundEm(float pixels) { return pixels * .75f / 1.364f; }       // Nunito
}
void Fonts(rez::FontSet& f) {
    f.gamma = .62f;
    f.Add(Body, FONT_TEXT_400, 11), f.Add(BodyMedium, FONT_TEXT_500, 11), f.Add(BodyStrong, FONT_TEXT_600, 11);
    f.Add(Small, FONT_TEXT_400, 9.5f), f.Add(SmallMedium, FONT_TEXT_500, 9.5f);
    f.Add(Title, FONT_TEXT_700, 20), f.Add(Lead, FONT_TEXT_600, 13);
    f.Add(Round, FONT_ROUND_800, 11), f.Add(RoundStrong, FONT_ROUND_900, 14);
    // sign-in, notices, injecting
    f.Add(Heading, FONT_ROUND_900_72, RoundEm(72)), f.Add(HeadingKey, FONT_ROUND_900_42, RoundEm(42));
    f.Add(LoginIntro, FONT_DISPLAY_500, Em(19)), f.Add(LoginEntry, FONT_DISPLAY_500_16, Em(16.5f)), f.Add(LoginCaption, FONT_DISPLAY_400_16, Em(16));
    f.Add(LoginDots, FONT_TEXT_400, 10.33f);            // its asterisk is as wide as the pitch of the dots
    f.Add(LoginLabel, FONT_ROUND_900_18, RoundEm(18)), f.Add(LoginSwitch, FONT_ROUND_900_17, RoundEm(17)), f.Add(LoginAction, FONT_ROUND_900_26, RoundEm(26));
    f.Add(NoticeText, FONT_DISPLAY_600, Em(16.85f)), f.Add(InjectName, FONT_DISPLAY_600, Em(22.7f)), f.Add(InjectWord, FONT_DISPLAY_500, Em(16.6f));
    // library and details
    f.Add(PageHeading, FONT_DISPLAY_650_36, Em(35.75f)), f.Add(PageLabel, FONT_DISPLAY_600_23, Em(23.25f)), f.Add(RowName, FONT_ROW_500, Em(16.75f)), f.Add(RowState, FONT_DISPLAY_500_13, Em(13.5f));
    f.Add(GameTitle, FONT_DISPLAY_600_32, Em(32)), f.Add(GameState, FONT_DISPLAY_500, Em(15)), f.Add(TabName, FONT_DISPLAY_500, Em(13.8f)), f.Add(ActionName, FONT_DISPLAY_500_16, Em(16.5f));
    f.Add(CardHead, FONT_DISPLAY_600, Em(21)), f.Add(CardName, FONT_DISPLAY_600_18, Em(18)), f.Add(CardNote, FONT_NOTE_400, Em(14.75f)), f.Add(CardValue, FONT_DISPLAY_500_18, Em(18));
}
} // namespace q
