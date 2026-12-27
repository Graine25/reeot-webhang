//--------------------------------------------------------------------------------------
// hooks.cpp
//
// Where the game calls the mod. A hook runs in place of a function of the game. Each one
// here only decides whether the call is for the mod, the work is done in other files.
//
//      CheckAirToCrawl   - In the air, before the game looks for a wall
//      PostUpdateState   - After each step of a hero
//      PreEnterState     - One state ends
//      PostEnterState    - Another one has begun
//      HandleMessage     - A scene takes the hero over
//      GetStateFlags     - The game asks what kind of state this is
//      AimShot           - The game says where a shot goes
//      GetShotAnimation  - The game says how a shot looks
//
// HOW TO WRITE A HOOK
//      REEOT_HOOK(Name, address, result, (parameters)) { ... }
//
//      Name        - Any name that you do not use twice
//      address     - Of the function, from <reeot/functions.h>
//      result      - What it returns, or void
//      parameters  - As the game has them, from the first one up to the last one you need
//
//      In the body, original.Continue() runs the function of the game. You decide about
//      the order, and whether it runs at all:
//
//              // First the game, then the mod
//              original.Continue();
//              DoMore();
//
//              // In place of the game, but only for some calls
//              return is_mine ? my_result : original.Continue();
//
//      A hook runs as often as its function, so first find out whether the call is yours.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "hang.h"
#include "transitions.h"

namespace web_hang {

namespace function = reeot::function;

namespace {

constexpr uint32_t kFlagsInAir = 4;       // What the game says about a jump
constexpr uint32_t kTakeOver = 0x47A11FBB;  // Message: a scene takes the hero

}  // namespace

//--------------------------------------------------------------------------------------
// Name: CheckAirToCrawl
// Desc: The hero is in the air, and the game looks for a wall that he can take hold of.
//       With a click of the stick that would win against the hang, so the hang goes
//       first. The result 1 tells the game that the state changes.
//--------------------------------------------------------------------------------------
REEOT_HOOK(CheckAirToCrawl, function::eot_BaseHeroSM_CheckAirToCrawl, uint32_t,
           (uint32_t address)) {
  return TryHang(hero::Hero(address)) ? 1 : original.Continue();
}

//--------------------------------------------------------------------------------------
// Name: PostUpdateState
// Desc: The state of the hero has done its step. This is the heart of the mod: it runs
//       the hang, or looks whether one begins.
//--------------------------------------------------------------------------------------
REEOT_HOOK(PostUpdateState, function::eot_BaseHeroSM_PostUpdateState, void,
           (uint32_t address, float seconds)) {
  const hero::Hero hero(address);
  original.Continue();
  if (!hero.IsMainLayer()) {
    return;
  }

  // The game fills its table of animations again with every new hero
  hero.SetHangPoses(IsOn());

  const hero::States states = hero.GetStates();
  if (states.current == hero::kHang) {
    if (!states.IsChanging()) {
      UpdateHang(hero, seconds);
    }
  } else if (GetHang(hero).is_dropping) {
    if (states.current == hero::kCrawlToJump && !states.IsChanging()) {
      UpdateDrop(hero);
    }
  } else if (!TryRelax(hero) && !TryHang(hero)) {
    TryDrop(hero);
  }
}

//--------------------------------------------------------------------------------------
// Name: PreEnterState, PostEnterState
// Desc: The state changes. The game first calls the one, then the code of the new state,
//       then the other. So the hang ends in the first one and begins in the second one.
//--------------------------------------------------------------------------------------
REEOT_HOOK(PreEnterState, function::eot_BaseHeroSM_PreEnterState, void,
           (uint32_t address, uint32_t before)) {
  if (before == hero::kHang) {
    ExitHang(hero::Hero(address));
  }
  original.Continue();
}

REEOT_HOOK(PostEnterState, function::eot_BaseHeroSM_PostEnterState, void, (uint32_t address)) {
  const hero::Hero hero(address);
  original.Continue();
  const uint16_t state = hero.GetStates().current;
  if (state == hero::kHang) {
    EnterHang(hero);
  } else if (state == hero::kSwing) {
    GetHang(hero).becomes_swing = false;  // the web is the game's now
  } else if (state != hero::kCrawlToJump) {
    EndChange(hero);
  }
}

//--------------------------------------------------------------------------------------
// Name: HandleMessage
// Desc: A scene can take the hero over at once. Then no state begins, and the two hooks
//       above do not run, so the hang has to end here.
//--------------------------------------------------------------------------------------
REEOT_HOOK(HandleMessage, function::eot_BaseHeroSM_HandleMessage, void,
           (uint32_t address, uint32_t message)) {
  const hero::Hero hero(address);
  original.Continue();
  if (message != kTakeOver) {
    return;
  }
  const hero::States states = hero.GetStates();
  if (states.current == hero::kHang && states.next == hero::kNoState) {
    ExitHang(hero);
  }
  EndChange(hero);
}

//--------------------------------------------------------------------------------------
// Name: GetStateFlags
// Desc: Other parts of the game ask what kind of state this is, such as the camera and
//       the enemies. For them a hero who hangs is in the air.
//--------------------------------------------------------------------------------------
REEOT_HOOK(GetStateFlags, function::eot_BaseHeroSM_GetStateFlags, uint32_t,
           (uint32_t address, uint32_t state)) {
  return state == hero::kHang ? kFlagsInAir : original.Continue();
}

//--------------------------------------------------------------------------------------
// Name: AimShot
// Desc: Where a shot goes. The game aims level, which misses all enemies below a hero
//       who hangs.
//--------------------------------------------------------------------------------------
REEOT_HOOK(AimShot, function::eot_BaseHeroSM_UpdateAim, void, (uint32_t address)) {
  const hero::Hero hero(address);
  original.Continue();
  if (hero.GetStates().current == hero::kHang) {
    hero.AimWithCamera();
  }
}

//--------------------------------------------------------------------------------------
// Name: GetShotAnimation
// Desc: Which animation a shot has. The game chooses it by the state and does not know
//       this one, so it would take the shot from the ground.
//
//       The animation has to come out of the hero's own table, where SetHangShot() has
//       put it. The game looks there to find out when a shot is over.
//--------------------------------------------------------------------------------------
REEOT_HOOK(GetShotAnimation, function::eot_HeroWebShot_GetAnimation, uint32_t,
           (uint32_t shooter)) {
  const hero::Hero hero = hero::Hero::GetShooting(shooter);
  if (hero.GetStates().current == hero::kHang) {
    if (const uint32_t animation = hero.GetSwingShot()) {
      return animation;
    }
  }
  return original.Continue();
}

}  // namespace web_hang
