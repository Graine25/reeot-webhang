//--------------------------------------------------------------------------------------
// main.cpp
//
// Web Hang, a new move for both Spider-Men: in the air, a click of the left stick shoots
// a web to the ceiling and the hero hangs from it upside down.
//
// This file is where the mod starts. It also explains how the mod is put together, and
// how you make one of your own.
//
// CONTROLS, as they are at first
//      Left stick click  - Hangs him from a web. Again: lets go
//      Left stick        - Swings him
//      Right trigger     - Held: swings him faster, up to a real web swing
//      X                 - Held: down the web
//      Y                 - Held: up the web, and onto a ceiling that he can crawl on
//      B                 - Shoots webs at the enemy that the camera looks at
//      A                 - Jumps off
//
//      The player changes all of them on the page Options > Controls > Configure Buttons,
//      for the controller and for the keyboard. Web Hang, Hang: Down and Hang: Up are the
//      mod's own. content/mod.toml describes them, and controls.h explains how that works.
//
// HOW IT WORKS
//      A hero of the game is a state machine: jump, fall, web swing and so on, each with
//      a number. The game has a number 24 with a place in all of its tables, but without
//      any code. The mod gives that state its code, by hooks on the state machine.
//
//                     stick click                     fast, with the trigger
//          jump, fall ------------> hang (state 24) -------------------------> web swing
//          crawl      <------------                 <-------------------------
//                     lets go, or reaches the top     slow, below the web
//
// WHERE THINGS ARE, in the order of one frame
//      hooks.cpp        - Where the game calls the mod
//      transitions.cpp  - Into the hang and out of it
//      hang.cpp         - The state itself: begin, each frame, end
//      pendulum.cpp     - The web: its length, the swing, which way he looks
//      ceiling.cpp      - Rays that look for a ceiling
//      tuning.h         - All numbers that make up the feel of the move
//      settings.h       - What the player can set
//      controls.h       - Which keys and buttons the mod has
//      hero/            - One hero of the game: his data and the functions that work on it
//      animation/       - The animations that the mod brings along
//
// WHAT IT USES OF THE MODDING API, and where to see it
//      REEOT_HOOK             - Runs code in place of a function of the game. hooks.cpp
//      REEOT_START, REEOT_ON  - Once at the start, and at each event. Below
//      reeot_keep_hooks()     - The hooks stay when the mod is switched off. Below
//      reeot::Setting         - Reads a [[setting]] of mod.toml. settings.h
//      reeot::Control         - Asks for a [[control]] of mod.toml. controls.h
//      reeot::Function        - Calls a function of the game. hero/hero_functions.h
//      reeot::At, BigU32      - Reads and writes its memory. hero/hero_layout.h
//      reeot::Animation       - Loads a clip and gives it to the game. animation/
//      reeot::engine          - Buttons, places, speeds and rays. hang.cpp, ceiling.h
//      reeot::Vector, Clamp   - Mathematics. There is no standard library. pendulum.cpp
//      reeot::LogInfo         - A line in the log of the game, also LogWarning, LogDebug
//
//      All of it comes with one line: #include <reeot/reeot.hpp>
//
// HOW TO MAKE A MOD LIKE THIS
//      1) Copy this folder and give it a new id, here my_mod. It is in four places:
//              content/mod.toml              id = "my_mod" and logic = "my_mod.wasm"
//              CMakeLists.txt                reeot_add_mod(my_mod ...
//              animation/hang_poses.cpp      "animations/my_mod.pkz"
//      2) Say in content/mod.toml what the player can set. The comments there explain
//         every key.
//      3) Find the function of the game that you want to change. <reeot/functions.h> has
//         about 4500 of them by name.
//      4) Write a hook on it. This is a whole mod with code:
//
//              #include <reeot/reeot.hpp>
//
//              // After each step of a hero
//              REEOT_HOOK(AfterStep, reeot::function::eot_BaseHeroSM_PostUpdateState, void,
//                         (uint32_t hero, float seconds)) {
//                original.Continue();  // the game's own code. Without it, that does not run
//                reeot::LogDebug("The hero {:08X} took {} seconds", hero, seconds);
//              }
//
//      5) Build. The build compiles the code to WebAssembly and puts everything into one
//         .pkz, which is the package format of the game. PKZLib writes it, see CMakeLists.txt.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "animation/hang_poses.h"
#include "hang.h"

namespace web_hang {

//--------------------------------------------------------------------------------------
// Name: kReeotEventEnabled
// Desc: The player has switched the mod on or off, on the page Options > Mods. `number`
//       is 1 or 0. The hang looks at this in each frame, so a hero who hangs lets go.
//--------------------------------------------------------------------------------------
REEOT_ON(kReeotEventEnabled) {
  SetOn(number != 0);
}

//--------------------------------------------------------------------------------------
// Name: REEOT_START
// Desc: Runs once while the mod loads, before the first instruction of the game. Files,
//       settings and animations work here, functions of the game do not yet.
//
//       This file has to be the last one in CMakeLists.txt. The files are compiled as
//       one, and what comes before this is ready when it runs.
//--------------------------------------------------------------------------------------
REEOT_START() {
  // Usually the hooks of a mod leave when the player switches it off. A hero who hangs
  // would then stay in a state without code for good, so these hooks stay and go quiet.
  reeot_keep_hooks();

  if (!hang_poses::Load()) {
    reeot::LogWarning("The animations of the hang can't be loaded, the game's own ones stay");
  }
}

}  // namespace web_hang
