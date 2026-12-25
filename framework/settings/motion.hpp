#pragma once
#include "../headers/base.hpp"
// Seconds
namespace q::motion {
constexpr rez::Way hover{.18f, rez::ease::css};
constexpr float notice = .25f;                          // a notice comes and goes
constexpr float verify = 1.28f;                         // "Verifying account" until "Authentication complete"
constexpr float verified = .56f;                        // from there until the page breaks
constexpr float welcome = 2.66f, success = 3.21f;        // how long the notice of the sign-in and of the injection stays
constexpr float haze = .28f;                            // the view while injecting comes and goes
constexpr float inject = 3.44f;                         // from the click until it goes
constexpr float injected = .36f;                        // from there until the notice
constexpr float sending = .9f, sent = 2.2f;             // the link for a new password
}
