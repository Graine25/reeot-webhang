//--------------------------------------------------------------------------------------
// hang.cpp
//
// The state of the hang: begin, each frame, end.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "hang.h"

#include "ceiling.h"
#include "controls.h"
#include "pendulum.h"
#include "transitions.h"
#include "tuning.h"

namespace web_hang {

using reeot::Dot;
using reeot::GetDirection;
using reeot::GetLength;
using reeot::Min;
using reeot::Vector;
using reeot::engine::Action;

namespace {

reeot::Array<Hang, 2> hangs;  // One for each player
bool is_mod_on = true;

}  // namespace

Hang& GetHang(const hero::Hero& hero) {
  return hangs[hero.GetPlayer()];
}

bool IsOn() {
  return is_mod_on;
}

void SetOn(bool is_on) {
  is_mod_on = is_on;
}

//--------------------------------------------------------------------------------------
// Name: EnterHang()
// Desc: Takes the hero over from the game:
//       1) Ends what he was doing. A shot in the air would slow him down
//       2) Turns the gravity and the forces of the game off. The pendulum has its own
//       3) Shows the pose, and the shot that fits it
//       4) Shoots the web, unless he has come with one
//--------------------------------------------------------------------------------------
void EnterHang(const hero::Hero& hero) {
  hero.StopShooting();

  Hang& hang = GetHang(hero);
  hang.velocity = reeot::engine::GetVelocity();
  hero::SetGravity(0.0);
  hero.StopForces();
  hero.AllowDoubleJump();  // for the jump off the web

  hero.PlayHangPose();
  hero.SetHangShot(true);

  if (!hang.has_web) {
    hero.ShootWeb(hang.anchor);
  }
  hang.has_web = false;
  hang.is_dropping = false;
}

//--------------------------------------------------------------------------------------
// Name: ExitHang()
// Desc: Gives the hero back to the game. Puts back his shot, his web and the gravity, and
//       hands his speed to the fall, so that he flies on.
//--------------------------------------------------------------------------------------
void ExitHang(const hero::Hero& hero) {
  hero.StopShooting();  // or it would slow down what comes next
  hero.SetHangShot(false);
  hero.ReleaseWeb();
  hero::SetGravity(kFallGravity);  // a crawl turns it off again by itself
  hero.SetFallVelocity(GetHang(hero).velocity);
}

//--------------------------------------------------------------------------------------
// Name: UpdateHang()
// Desc: One frame of the hang:
//       1) Lets go or jumps off, when a button asks for it
//       2) Lets go when he or the ceiling was moved, such as by a scene
//       3) Shoots webs
//       4) Changes the length of the web, and climbs onto the ceiling at the top
//       5) Swings him
//       6) Goes over to the web swing when he is fast enough
//       7) Turns him the way he swings
//--------------------------------------------------------------------------------------
void UpdateHang(const hero::Hero& hero, float seconds) {
  // The buttons do something else here, so the attacks must not remember them
  hero.ForgetAttacks();

  // Let go. The game turns the state into a fall and calls ExitHang() on the way
  if (!IsOn() || hero.IsOnAutopilot() || hero.IsPressed(controls::hang)) {
    hero.SetState(hero::kFall);
    return;
  }
  if (hero.IsPressed(Action::kJump)) {
    hero.SetState(hero::kDoubleJump);
    return;
  }

  // The time stands still in a pause. The test is also false for what is no number
  if (!(seconds > 0.0f)) {
    return;
  }
  seconds = Min(seconds, kLongestStep);

  // Something has moved him or the ceiling
  Hang& hang = GetHang(hero);
  const Vector place = reeot::engine::GetPosition();
  const Vector to_anchor = hang.anchor - place;
  if (reeot::Abs(GetLength(to_anchor) - hang.length) > kLostDistance || !IsHeld(hang)) {
    hero.SetState(hero::kFall);
    return;
  }

  if (hero.IsPressed(Action::kWebShot)) {
    hero.ShootAtEnemies();
    hang.shot = kShotTime;
  }

  // Up and down the web
  Reel(hero, hang, GetLength(to_anchor), seconds);
  if (hang.reel < 0.0f || hero.IsHeld(controls::up)) {
    const bool is_at_top = GetLength(to_anchor) < kLeastLength + kReach;
    if (hang.can_reel && is_at_top && TryCrawl(hero, place)) {
      return;
    }
  }

  // The physics of the game move him, the pendulum only says how fast
  const Vector velocity = Swing(hero, hang, to_anchor, reeot::engine::GetVelocity(), seconds);
  reeot::engine::SetVelocity(velocity);

  // Going up or down the web is no swing, so that part of the speed does not count
  const Vector along = GetDirection(to_anchor, {0.0f, 1.0f, 0.0f});
  const float speed = GetLength(velocity - along * Dot(velocity, along));
  if (TrySwing(hero, hang, speed)) {
    return;
  }

  Turn(hero, hang, to_anchor, seconds);
}

}  // namespace web_hang
