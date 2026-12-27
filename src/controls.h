//--------------------------------------------------------------------------------------
// controls.h
//
// The controls of the mod. The player finds them on the page Options > Controls >
// Configure Buttons, below those of the game, and chooses a key and a button for each.
//
// WHERE THEY ARE CONFIGURED
//      content/mod.toml  - Name, help and what they are at first: [[control]]
//      controls.cpp      - Connects them with the code
//      The player        - On the page. The choice is kept as mod.reeot_webhang.hang_key and
//                          mod.reeot_webhang.hang_button, and an update does not change it
//
// HOW TO ADD A CONTROL
//      1) Describe it in content/mod.toml. That alone makes the row on the page:
//
//              [[control]]
//              name = "spin"
//              label = "Hang: Spin"
//              key = "F"           # or "LMB", "Space", "none"
//              button = "up"       # or "a", "lb", "ls", "none"
//              help = "Turns him around while he hangs"
//
//      2) Name it here:            extern const reeot::Control spin;
//      3) Make it in controls.cpp: const reeot::Control spin("spin");
//      4) Ask for it:              if (hero.IsPressed(controls::spin)) { ... }
//
//      With action = "wall" in place of key and button, it has the key and the button of
//      that action of the game, until the player chooses others. This mod does so.
//
// WHAT IS NOT HERE
//      Swing, web shot, jump and the stick are the game's own. The player changes them in
//      the same place, and the code asks for them with reeot::engine::Action.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include <reeot/reeot.hpp>

namespace web_hang::controls {

extern const reeot::Control hang;  // Begins the hang, and lets go
extern const reeot::Control down;  // Held: down the web
extern const reeot::Control up;    // Held: up the web

}  // namespace web_hang::controls
