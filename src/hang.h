//--------------------------------------------------------------------------------------
// hang.h
//
// The state of the hang: what the mod remembers about it, and its three functions, one
// for its begin, one for each frame and one for its end.
//
// HOW TO GIVE THE GAME A NEW STATE
//      1) Take a number that the game has in its tables but does not use. Here that is
//         hero::kHang.
//      2) Go into it with hero.SetState(). The game changes the state at its next step.
//      3) Write Enter, Update and Exit for it, as below, and call them from hooks on the
//         state machine. hooks.cpp shows which ones.
//      4) What Enter changes for longer, Exit has to put back. A scene or a hit can end the
//         state at any time.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include "hero/hero.h"

namespace web_hang {

//--------------------------------------------------------------------------------------
// Name: struct Hang
// Desc: One hang from its web. Everything here belongs to the mod, the game does not
//       know it.
//--------------------------------------------------------------------------------------
struct Hang {
  reeot::Vector anchor;                        // Where the web holds on to the ceiling
  uint32_t object = reeot::engine::kNoObject;  // What it holds on to, if not the level itself
  float length = 0.0f;                         // Of the web
  float reel = 0.0f;                           // Speed down the web, up is negative
  float fast = 0.0f;                           // How much of the trigger's speed he has, 0 to 1
  float shot = 0.0f;                           // Seconds until he can turn by himself again
  bool can_reel = false;                       // Both buttons were up since the hang began
  bool is_dropping = false;                    // On his way down from a ceiling
  bool has_web = false;                        // The web was there before the hang began
  bool becomes_swing = false;                  // Until the web swing has begun
  reeot::Vector velocity;                      // That he keeps when he lets go
};

/** The hang of a hero. Each of the two players has one, also while nobody hangs. */
Hang& GetHang(const hero::Hero& hero);

/** Whether the player has the mod switched on. */
bool IsOn();
void SetOn(bool is_on);

//--------------------------------------------------------------------------------------
// The state. hooks.cpp calls these.
//      EnterHang()   - Once, when the state has begun
//      UpdateHang()  - In each frame while he hangs
//      ExitHang()    - Once, before the next state begins, whichever it is
//--------------------------------------------------------------------------------------
void EnterHang(const hero::Hero& hero);
void UpdateHang(const hero::Hero& hero, float seconds);
void ExitHang(const hero::Hero& hero);

}  // namespace web_hang
