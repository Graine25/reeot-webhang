//--------------------------------------------------------------------------------------
// settings.h
//
// What the player can set, on the page Options > Mods > Web Hang.
//
// HOW TO ADD A SETTING
//      1) Describe it in content/mod.toml. That alone makes the row in the menu:
//
//              [[setting]]
//              name = "web_length"
//              default = 80.0
//              min = 10.0
//              max = 80.0
//              unit = "m"
//              help = "How far up he can reach a ceiling"
//
//      2) Name it here:           extern const reeot::Setting web_length;
//      3) Make it in settings.cpp: const reeot::Setting web_length("web_length");
//      4) Read it where it counts: settings::web_length.GetFloat()
//
//      The value is always the newest one. The player can move the slider while the game
//      is paused, and the move changes at once.
//
// HOW TO READ ONE
//      IsOn()      - A switch, for default = true or false
//      GetFloat()  - A number
//      GetText()   - A text or a choice. It needs room: char buffer[32]; GetText(buffer)
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include <reeot/reeot.hpp>

namespace web_hang::settings {

extern const reeot::Setting swing_speed;       // Top speed with the stick, metres a second
extern const reeot::Setting fast_swing_speed;  // The same while the trigger is held
extern const reeot::Setting reel_speed;        // Up and down the web, metres a second
extern const reeot::Setting hang_to_swing;     // Whether a fast hang becomes a web swing
extern const reeot::Setting swing_to_hang;     // Whether a slow web swing becomes a hang

}  // namespace web_hang::settings
