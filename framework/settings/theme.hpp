#pragma once
#include "../headers/base.hpp"
namespace q::theme {
constexpr ImU32 back = rez::hex(0x101010), text = rez::hex(0xf4f4f4), quiet = rez::hex(0xa0a0a0);
constexpr ImU32 sign = rez::hex(0xc4c4c4);              // minimise and close
constexpr float hazeBlur = 4.54f, hazeVeil = .34f;       // the page behind the view while injecting: sigma in units, black over it
}
