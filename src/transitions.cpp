//--------------------------------------------------------------------------------------
// transitions.cpp
//
// All ways into the hang and out of it.
//
// Every way in ends with the same three steps:
//      1) Fill in the Hang of this hero
//      2) hero.PrepareHang()         - the physics have to know before the state begins
//      3) hero.SetState(hero::kHang) - the game then calls EnterHang(), through a hook
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "transitions.h"

#include "ceiling.h"
#include "controls.h"
#include "pendulum.h"
#include "settings.h"
#include "tuning.h"

namespace web_hang {

using reeot::GetLength;
using reeot::Max;
using reeot::Vector;
using reeot::engine::Action;

namespace {

/** Whether he is in the air, in a state that a web can catch. */
bool CanHangFrom(uint16_t state) {
  return state == hero::kJump || state == hero::kJumpOut || state == hero::kDoubleJump ||
         state == hero::kFall || state == hero::kZipLeap || state == hero::kSwingIn ||
         state == hero::kSwing || state == hero::kSwingOut;
}

bool IsCrawl(uint16_t state) {
  return state == hero::kCrawlIdle || state == hero::kCrawlMove;
}

}  // namespace

//--------------------------------------------------------------------------------------
// Name: TryHang()
// Desc: Hangs him from the ceiling above, when the button asks for it:
//       1) He has to be in the air, and nothing else may control him
//       2) There has to be a ceiling
//       3) Between ceiling and ground there has to be room for him
//--------------------------------------------------------------------------------------
bool TryHang(const hero::Hero& hero) {
  const hero::States states = hero.GetStates();
  if (!IsOn() || !CanHangFrom(states.current) || states.IsChanging() ||
      !hero.IsPressed(controls::hang) || !hero.IsFree() || !hero.CanSwing()) {
    return false;
  }

  const Vector place = reeot::engine::GetPosition();
  reeot::engine::Hit hit;
  if (!FindCeiling(place, hit) || hit.place.y - place.y + hero.GetHeight() < kLeastLength + kRoom) {
    return false;
  }

  GetHang(hero) = {.anchor = hit.place,
                   .object = hit.object,
                   .length = Max(hit.place.y - place.y, kLeastLength)};
  hero.PrepareHang();
  hero.SetState(hero::kHang);
  return true;
}

//--------------------------------------------------------------------------------------
// Name: TryDrop()
// Desc: Lets go of the ceiling that he crawls on, when the button asks for it. The
//       ceiling has to be level enough, with room below it.
//
//       He can't hang at once, because he still has his feet at the ceiling. The game
//       has a state in which he lets go and turns over, so that one runs first, and the
//       web is already there. UpdateDrop() does the rest.
//--------------------------------------------------------------------------------------
void TryDrop(const hero::Hero& hero) {
  const hero::States states = hero.GetStates();
  if (!IsOn() || !IsCrawl(states.current) || states.IsChanging() ||
      !hero.IsPressed(controls::hang) || !hero.IsFree() || !hero.CanSwing()) {
    return;
  }
  const Vector normal = hero.GetCrawlNormal();
  if (normal.y > kLevelCeiling) {
    return;
  }

  // His place is on the ceiling, so the rays begin a bit below it
  const Vector below = reeot::engine::GetPosition() + normal;
  reeot::engine::Hit ceiling;
  reeot::engine::Hit ground;
  if (!reeot::engine::Raycast(below, {0.0f, 2.0f, 0.0f}, ceiling) ||
      (reeot::engine::Raycast(below, {0.0f, -kWebLength, 0.0f}, ground) &&
       ceiling.place.y - ground.place.y < kDropRoom)) {
    return;
  }

  GetHang(hero) = {
      .anchor = ceiling.place, .object = ceiling.object, .is_dropping = true, .has_web = true};
  hero.DropFromCeiling();
  hero.ShootWeb(ceiling.place);
}

//--------------------------------------------------------------------------------------
// Name: UpdateDrop()
// Desc: The game turns him over while he drops. As soon as he is upright and far enough
//       from the ceiling, the web holds him.
//--------------------------------------------------------------------------------------
void UpdateDrop(const hero::Hero& hero) {
  Hang& hang = GetHang(hero);
  const float length = GetLength(hang.anchor - reeot::engine::GetPosition());
  if (!IsOn() || length < kLeastLength || reeot::engine::GetDirections().up.y < kUpright) {
    return;
  }
  hang.length = length;
  hang.reel = Max(-reeot::engine::GetVelocity().y, 0.0f);  // so the web stops him softly
  hero.PrepareHang();
  hero.SetState(hero::kHang);
}

//--------------------------------------------------------------------------------------
// Name: TryRelax()
// Desc: Goes over from a web swing to the hang, on the same web:
//       1) The game has to find him slow
//       2) The web has to be steep enough, so that he hangs below it
//       3) He has to be slower than what the mod calls slow. For the game he already is
//          at up to 7.5 metres a second
//       4) Finds out what the web holds on to. The web swing does not know it
//--------------------------------------------------------------------------------------
bool TryRelax(const hero::Hero& hero) {
  const hero::States states = hero.GetStates();
  if (!IsOn() || !settings::swing_to_hang.IsOn() || states.current != hero::kSwing ||
      states.IsChanging() || !hero.IsSwingSlow() || !hero.IsFree()) {
    return false;
  }

  const Vector anchor = hero.GetSwingAnchor();
  const Vector to_anchor = anchor - reeot::engine::GetPosition();
  const float length = GetLength(to_anchor);
  if (length < kLeastLength || length > kWebLength || to_anchor.y < length * kSteepWeb) {
    return false;
  }

  Hang hang = {.anchor = anchor, .length = length, .has_web = true};
  if (GetLength(reeot::engine::GetVelocity()) >
      GetSwingSpeed(hang, settings::fast_swing_speed.GetFloat(), kSwingShare, kShortSwing) *
          kRelaxShare) {
    return false;
  }

  reeot::engine::Hit hit;
  if (reeot::engine::Raycast(anchor - Vector{0.0f, kReach, 0.0f}, {0.0f, 2.0f * kReach, 0.0f},
                             hit)) {
    hang.object = hit.object;
  }

  GetHang(hero) = hang;
  hero.TakeSwingWeb();
  hero.PrepareHang();
  hero.SetState(hero::kHang);
  return true;
}

//--------------------------------------------------------------------------------------
// Name: TrySwing()
// Desc: Goes over from the hang to the web swing of the game, on the same web. From then
//       on it is a normal web swing, which ends when the trigger is let go.
//--------------------------------------------------------------------------------------
bool TrySwing(const hero::Hero& hero, Hang& hang, float speed) {
  if (!settings::hang_to_swing.IsOn() || !hero.IsHeld(Action::kSwing) ||
      hang.length < kLeastSwing ||
      speed < GetSwingSpeed(hang, settings::fast_swing_speed.GetFloat(), kSwingShare,
                            kShortSwing)) {
    return false;
  }
  hang.becomes_swing = true;
  hero.StartSwing(hang.anchor, hang.length);
  hero.SetState(hero::kSwing);
  return true;
}

//--------------------------------------------------------------------------------------
// Name: TryCrawl()
// Desc: Goes over to the crawl of the game, when the ceiling is made for that. It also
//       has to be about as high as the anchor: above him could be an opening.
//--------------------------------------------------------------------------------------
bool TryCrawl(const hero::Hero& hero, const Vector& place) {
  reeot::engine::Hit hit;
  if (!FindCeiling(place, hit) || hit.place.y > GetHang(hero).anchor.y + kReach ||
      !IsCrawlCeiling(hit) || !hero.CanCrawl()) {
    return false;
  }
  hero.StartCrawl(hit);
  return true;
}

void EndChange(const hero::Hero& hero) {
  Hang& hang = GetHang(hero);
  hang.is_dropping = false;
  if (hang.has_web) {
    hang.has_web = false;
    hero.ReleaseWeb();
  }
  if (hang.becomes_swing) {
    hang.becomes_swing = false;
    hero.ReleaseSwingWeb();
  }
}

}  // namespace web_hang
