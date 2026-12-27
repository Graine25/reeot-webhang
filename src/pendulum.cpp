//--------------------------------------------------------------------------------------
// pendulum.cpp
//
// How the web moves the hero.
//
// The web is no rope with links but only a length. In each frame the hero gets a velocity
// that keeps him on a sphere around the anchor. That can't break or stretch, and it is
// the same at 30 and at 144 frames a second, because every change is multiplied by the
// seconds that have passed.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "pendulum.h"

#include "controls.h"
#include "settings.h"
#include "tuning.h"

namespace web_hang {

using reeot::Clamp;
using reeot::Dot;
using reeot::GetDirection;
using reeot::GetLength;
using reeot::Max;
using reeot::Min;
using reeot::Vector;
using reeot::engine::Action;

float GetSwingSpeed(const Hang& hang, float top_speed, float share, float short_share) {
  // The root is the speed at the lowest point that carries him up to the anchor's level
  return Min(top_speed * share, reeot::Sqrt(2.0f * kGravity * hang.length) * short_share);
}

//--------------------------------------------------------------------------------------
// Name: Reel()
// Desc: Changes the length of the web:
//       1) Finds the speed that the buttons ask for
//       2) Goes over to it softly
//       3) Stops where something is in his way, at the ground, and at the top
//--------------------------------------------------------------------------------------
void Reel(const hero::Hero& hero, Hang& hang, float distance, float seconds) {
  const bool is_down = hero.IsHeld(controls::down);
  const bool is_up = hero.IsHeld(controls::up);

  // A button that he still holds from an attack in the air must not move him
  hang.can_reel |= !is_down && !is_up;

  float speed = 0.0f;
  if (hang.can_reel && is_down != is_up) {
    speed = is_down ? settings::reel_speed.GetFloat() : -settings::reel_speed.GetFloat();
  }
  const float change = kReelForce * seconds;
  hang.reel += Clamp(speed - hang.reel, -change, change);

  // The web may reach to a bit above the ground, counted from where he is
  const float longest = Max(Min(distance + hero.GetHeight() - kRoom, kWebLength), kLeastLength);
  float length = hang.length + hang.reel * seconds;

  if (hang.reel < 0.0f && length < Max(distance - kSlack, kLeastLength)) {
    // On the way up something holds him back, or he is at the top
    length = Max(Min(hang.length, distance - kSlack), kLeastLength);
    hang.reel = 0.0f;
  } else if (hang.reel > 0.0f && length > distance + kSlack) {
    // On the way down he stands on something
    length = Min(hang.length, distance + kSlack);
    hang.reel = 0.0f;
  }
  if (length > longest) {
    length = longest;
    hang.reel = Min(hang.reel, 0.0f);
  }
  hang.length = length;
}

//--------------------------------------------------------------------------------------
// Name: Swing()
// Desc: Makes one step of the pendulum:
//       1) Finds the top speed. The trigger raises it bit by bit
//       2) Adds the push of the stick and the gravity
//       3) Takes away what goes along the web, so he stays on his circle
//       4) Brakes him, less while he steers
//       5) Limits the speed
//       6) Pulls him to the length of the web
//--------------------------------------------------------------------------------------
Vector Swing(const hero::Hero& hero, Hang& hang, const Vector& to_anchor, Vector velocity,
             float seconds) {
  const float distance = GetLength(to_anchor);
  const Vector along = GetDirection(to_anchor, {0.0f, 1.0f, 0.0f});
  const Vector stick = hero.GetStick(along);
  const bool is_steered = Dot(stick, stick) > 0.0f;

  const float wanted = hero.IsHeld(Action::kSwing) ? 1.0f : 0.0f;
  hang.fast += Clamp(wanted - hang.fast, -kFastRamp * seconds, kFastRamp * seconds);
  const float top_speed = reeot::Lerp(settings::swing_speed.GetFloat(),
                                      settings::fast_swing_speed.GetFloat(), hang.fast);

  // The more level the web, the less he can push. Else the stick would hold him up at the
  // ceiling
  const float push = top_speed * kPush * Clamp(along.y, 0.0f, 1.0f);
  const float speed_before = GetLength(velocity);
  velocity = velocity + (stick * push + Vector{0.0f, -kGravity, 0.0f}) * seconds;
  if (along.y < kHighest) {
    velocity.y = Min(velocity.y, 0.0f);  // not up to the ceiling and over it
  }
  velocity = velocity - along * Dot(velocity, along);
  velocity = velocity * reeot::Exp(-(is_steered ? kDragSteered : kDragFree) * seconds);

  // Only what the stick adds is limited. A hang that begins fast stays fast for a while
  const float speed = GetLength(velocity);
  const float limit = Max(top_speed, speed_before * reeot::Exp(-kDragFree * seconds));
  if (speed > limit) {
    velocity = velocity * (limit / speed);
  }

  // The web itself: it holds him at its length, and moves him when that changes
  const float most = Max(kWebPull, settings::reel_speed.GetFloat() * 1.5f);
  hang.velocity = velocity + along * Clamp((distance - hang.length) / seconds, -most, most);
  return hang.velocity;
}

//--------------------------------------------------------------------------------------
// Name: Turn()
// Desc: Turns him the way he swings. The game turns him step by step, this only says
//       where to. While a shot goes out, the shot says it instead.
//--------------------------------------------------------------------------------------
void Turn(const hero::Hero& hero, Hang& hang, const Vector& to_anchor, float seconds) {
  if (hang.shot > 0.0f) {
    hang.shot -= seconds;
    hero.GoOnTurning(seconds);  // to the enemy
    return;
  }

  const Vector up = GetDirection(to_anchor, {0.0f, 1.0f, 0.0f});
  const reeot::engine::Directions now = reeot::engine::GetDirections();

  // At the ends of a swing he is slow for a moment, and would turn back and forth
  const Vector way = {hang.velocity.x, 0.0f, hang.velocity.z};
  Vector front = GetLength(way) > kLeastSpeedToTurn ? way : now.front;

  // His front has to be across the web
  front = front - up * Dot(front, up);
  if (GetLength(front) < 0.1f) {
    front = now.up - up * Dot(now.up, up);  // he looked along the web
  }
  hero.Turn(GetDirection(front, {0.0f, 0.0f, 1.0f}), up, kTurnSpeed, seconds);
}

}  // namespace web_hang
