// Web Hang, a move that the game does not have. In the air, a click of the left stick shoots a web
// straight up to the ceiling, and the hero hangs from it upside down. On a ceiling that he crawls
// on, it lets him down on a web.
//
//   left stick        swings him, slower than a web swing
//   right trigger     the same, faster
//   X, held           down the web
//   Y, held           up the web, and onto a ceiling that he can crawl on
//   B                 shoots webs at the enemy that the camera looks at
//   A                 jumps off
//   left stick click  lets go
//
// The game has all the parts: a pose for hanging, which it only shows in passing, the web, the
// shots and the way onto a surface. It also has a state 24 for heroes, with a place in all their
// tables but no code, so that is the state of the hang.
//
// Hang and web swing go over into each other by how fast he is:
//
//   with the stick alone    hangs upside down, at any speed
//   fast, with the trigger  the web swing of the game, on the same web
//   a web swing gets slow   the hang, on the same web
//
// Code that was replaced stays here as a comment that begins with "Until", with the reason. It
// shows what was tried, and how the game reacts to it.

#include "hang_poses.h"
#include "hero.h"

namespace {

namespace engine = reeot::engine;
namespace function = reeot::function;

using engine::Action;
using hero::Hero;
using reeot::Clamp;
using reeot::Dot;
using reeot::GetDirection;
using reeot::GetLength;
using reeot::Max;
using reeot::Min;
using reeot::Vector;

constexpr uint32_t kFlagsInAir = 4;
constexpr uint32_t kTakeOver = 0x47A11FBB;
constexpr double kFallGravity = -35.0;  // as in the game's own falls

// Marks of a surface.
constexpr uint32_t kSurfaceCrawl = 0x00280000;
constexpr uint32_t kSurfaceNoCrawl = 0x20010000;

constexpr float kWebLength = 80.0f;
constexpr float kEyeHeight = 1.0f;
constexpr float kLeastLength = 3.0f;  // from the ceiling to the place of the hero, below his head
constexpr float kRoom = 1.0f;         // from there to the ground
constexpr float kReach = 0.5f;        // how far below that he can already get onto the ceiling
constexpr float kFlat = -0.9f;

// Until 1.0 the hang was as fast as a web swing (15 to 22 metres a second) or faster:
//   constexpr float kGravity = 35.0f;
//   constexpr float kTopSpeed = 16.0f;      // the stick pushed with 22
//   constexpr float kTopSpeedFast = 27.0f;  // and with the trigger with 40
constexpr float kGravity = 16.0f;      // less than in a fall, for a slow pendulum
constexpr float kPush = 1.2f;          // of the stick, for each metre a second of the top speed
constexpr float kDragSteered = 0.25f;  // part of the speed that is lost in a second
constexpr float kDragFree = 1.6f;
constexpr float kFastRamp = 3.0f;      // from slow to fast and back, parts in a second
constexpr float kReelForce = 40.0f;    // how fast the speed along the web changes
constexpr float kLongestStep = 0.1f;   // seconds, after a pause
constexpr float kWebPull = 12.0f;      // speed at which the web corrects its length
constexpr float kLostDistance = 6.0f;  // somebody has moved him
constexpr float kSlack = 1.0f;         // how far the web goes on when something holds him back
constexpr float kHighest = 0.2f;       // how level the web can get, as the height for its length
constexpr float kTurnSpeed = 5.0f;     // radians a second
constexpr float kLeastSpeedToTurn = 1.5f;
constexpr float kShotTime = 0.4f;

// Between hang and web swing. Until 1.2 a hang became a web swing much earlier, and with the stick
// alone he already looked like one, which came too soon and too often:
//   constexpr float kLookShare = 0.65f;   // of the top speed with the stick, to look like a swing
//   constexpr float kSwingShare = 0.75f;  // of the top speed with the trigger, to become one
//   constexpr float kShortLook = 0.25f;
//   constexpr float kShortSwing = 0.32f;
//   constexpr float kRelaxShare = 0.6f;
//   constexpr float kSlowSpeed = 1.5f;  // he comes to rest when he has been slower than this
//   constexpr float kSlowTime = 0.8f;   // for so long. At each end of a swing he is slow for less
constexpr float kSwingShare = 0.95f;  // of the top speed with the trigger, to become a web swing
// On a short web he turns around before he gets that fast. There it is a part of the speed that a
// swing up to the level of the ceiling would need.
constexpr float kShortSwing = 0.7f;
constexpr float kRelaxShare = 0.5f;  // of the speed for a web swing, or it would go back and forth
constexpr float kLeastSwing = 4.5f;  // length of a web that is enough for a web swing
constexpr float kSteepWeb = 0.7f;    // a web swing only becomes a hang below its web

// The way down from a ceiling.
constexpr float kLevelCeiling = -0.94f;  // up to 20 degrees off, as the height of its direction
constexpr float kDropRoom = 6.0f;        // from there to the ground
constexpr float kUpright = 0.7f;         // when he has turned over far enough for the hang

const reeot::Setting kSwingSpeed("swing_speed");
const reeot::Setting kFastSwingSpeed("fast_swing_speed");
const reeot::Setting kReelSpeed("reel_speed");
const reeot::Setting kBuildUp("hang_to_swing");
const reeot::Setting kRelax("swing_to_hang");

struct Hang {
  Vector anchor;
  uint32_t object = engine::kNoObject;  // what the web is fixed to, if it is not the level
  float length = 0.0f;                  // of the web
  float reel = 0.0f;                    // speed down the web
  float fast = 0.0f;                    // how much of the trigger's speed he has, up to 1
  float shot = 0.0f;                    // seconds until he can turn again
  bool can_reel = false;                // both buttons were up since the hang began
  bool is_dropping = false;             // on his way down from a ceiling
  bool has_web = false;                 // it was there before the hang began
  bool becomes_swing = false;           // until the web swing has begun
  Vector velocity;
};

// One for each hero.
reeot::Array<Hang, 2> hangs;

// Whether the player has the mod switched on.
bool is_on = true;

Hang& GetHang(const Hero& hero) {
  return hangs[hero.GetPlayer()];
}

bool CanHangFrom(uint16_t state) {
  return state == hero::kJump || state == hero::kJumpOut || state == hero::kDoubleJump ||
         state == hero::kFall || state == hero::kZipLeap || state == hero::kSwingIn ||
         state == hero::kSwing || state == hero::kSwingOut;
}

bool IsCrawl(uint16_t state) {
  return state == hero::kCrawlIdle || state == hero::kCrawlMove;
}

bool FindCeiling(const Vector& place, engine::Hit& hit) {
  return engine::Raycast(place + Vector{0.0f, kEyeHeight, 0.0f}, {0.0f, kWebLength, 0.0f}, hit);
}

/** Starts the hang when the button asks for it and there is a ceiling. */
bool TryHang(const Hero& hero) {
  const hero::States states = hero.GetStates();
  if (!is_on || !CanHangFrom(states.current) || states.IsChanging() ||
      !hero.IsPressed(Action::kStick) || !hero.IsFree() || !hero.CanSwing()) {
    return false;
  }
  const Vector place = engine::GetPosition();
  engine::Hit hit;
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

/** Lets go of the ceiling that he crawls on, when the button asks for it and it is level enough. */
void TryDrop(const Hero& hero) {
  const hero::States states = hero.GetStates();
  if (!is_on || !IsCrawl(states.current) || states.IsChanging() ||
      !hero.IsPressed(Action::kStick) || !hero.IsFree() || !hero.CanSwing()) {
    return;
  }
  const Vector normal = hero.GetCrawlNormal();
  if (normal.y > kLevelCeiling) {
    return;
  }
  // His place is on the ceiling, so the rays begin a bit below it.
  const Vector below = engine::GetPosition() + normal;
  engine::Hit ceiling;
  engine::Hit ground;
  if (!engine::Raycast(below, {0.0f, 2.0f, 0.0f}, ceiling) ||
      (engine::Raycast(below, {0.0f, -kWebLength, 0.0f}, ground) &&
       ceiling.place.y - ground.place.y < kDropRoom)) {
    return;
  }
  GetHang(hero) = {
      .anchor = ceiling.place, .object = ceiling.object, .is_dropping = true, .has_web = true};
  hero.DropFromCeiling();
  hero.ShootWeb(ceiling.place);
}

/** The game turns him over while he drops. As soon as he is upright, the web holds him. */
void UpdateDrop(const Hero& hero) {
  Hang& hang = GetHang(hero);
  const float length = GetLength(hang.anchor - engine::GetPosition());
  if (!is_on || length < kLeastLength || engine::GetDirections().up.y < kUpright) {
    return;
  }
  hang.length = length;
  hang.reel = Max(-engine::GetVelocity().y, 0.0f);  // it stops him softly
  hero.PrepareHang();
  hero.SetState(hero::kHang);
}

/** Lets a web go that waits for a hang or a web swing, when something else came up. */
void EndChange(const Hero& hero) {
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

/** Returns the speed from which on a hang is a swing, for its top speed and the two shares. */
float GetSwingSpeed(const Hang& hang, float top_speed, float share, float short_share) {
  return Min(top_speed * share, reeot::Sqrt(2.0f * kGravity * hang.length) * short_share);
}

/** Goes over from a web swing to the hang, when the game has found that he got slow. */
bool TryRelax(const Hero& hero) {
  const hero::States states = hero.GetStates();
  if (!is_on || !kRelax.IsOn() || states.current != hero::kSwing || states.IsChanging() ||
      !hero.IsSwingSlow() || !hero.IsFree()) {
    return false;
  }
  const Vector anchor = hero.GetSwingAnchor();
  const Vector to_anchor = anchor - engine::GetPosition();
  const float length = GetLength(to_anchor);
  if (length < kLeastLength || length > kWebLength || to_anchor.y < length * kSteepWeb) {
    return false;
  }
  Hang hang = {.anchor = anchor, .length = length, .has_web = true};
  // The game already finds him slow at up to 7.5 metres a second.
  if (GetLength(engine::GetVelocity()) >
      GetSwingSpeed(hang, kFastSwingSpeed.GetFloat(), kSwingShare, kShortSwing) * kRelaxShare) {
    return false;
  }
  engine::Hit hit;
  if (engine::Raycast(anchor - Vector{0.0f, kReach, 0.0f}, {0.0f, 2.0f * kReach, 0.0f}, hit)) {
    hang.object = hit.object;
  }
  GetHang(hero) = hang;
  hero.TakeSwingWeb();
  hero.PrepareHang();
  hero.SetState(hero::kHang);
  return true;
}

/** Goes over from the hang to the web swing of the game, which ends when the trigger is let go. */
bool TrySwing(const Hero& hero, Hang& hang, float speed) {
  if (!kBuildUp.IsOn() || !hero.IsHeld(Action::kSwing) || hang.length < kLeastSwing ||
      speed < GetSwingSpeed(hang, kFastSwingSpeed.GetFloat(), kSwingShare, kShortSwing)) {
    return false;
  }
  hang.becomes_swing = true;
  hero.StartSwing(hang.anchor, hang.length);
  hero.SetState(hero::kSwing);
  return true;
}

// Until 1.2 he had the pose of a web swing in the hang, when the stick had swung him up and for
// each shot. Now he keeps the hang's own pose, and only his free arm shoots, see hang_poses.h:
//
//   /** Shows the pose of a web swing while he is fast or shoots, and the one of a hang at rest. */
//   void UpdateLook(const Hero& hero, Hang& hang, float speed, float seconds) {
//     hang.slow = speed < kSlowSpeed && hang.shot <= 0.0f ? hang.slow + seconds : 0.0f;
//     if (!hang.looks_like_swing) {
//       const float swing = GetSwingSpeed(hang, kSwingSpeed.GetFloat(), kLookShare, kShortLook);
//       if (hang.shot > 0.0f || (kBuildUp.IsOn() && speed > swing)) {
//         hang.looks_like_swing = true;
//         hero.PlaySwingPose();
//       }
//     } else if (hang.slow > kSlowTime) {
//       hang.looks_like_swing = false;
//       hero.PlayHangPose();
//     }
//   }

void EnterHang(const Hero& hero) {
  hero.StopShooting();  // a shot in the air slows him down
  Hang& hang = GetHang(hero);
  hang.velocity = engine::GetVelocity();
  hero::SetGravity(0.0);  // UpdateHang has its own
  hero.StopForces();
  hero.AllowDoubleJump();
  hero.PlayHangPose();
  hero.SetHangShot(true);
  // Until 1.0 each hang had a new web:
  //   hero.ShootWeb(hang.anchor);
  if (!hang.has_web) {
    hero.ShootWeb(hang.anchor);
  }
  hang.has_web = false;
  hang.is_dropping = false;
}

void ExitHang(const Hero& hero) {
  hero.StopShooting();  // or it would slow down what comes next
  hero.SetHangShot(false);
  hero.ReleaseWeb();
  // A crawl turns it off again.
  hero::SetGravity(kFallGravity);
  hero.SetFallVelocity(GetHang(hero).velocity);
}

/** Whether the object that holds the web is still where it was. */
bool IsHeld(const Hang& hang) {
  if (hang.object == engine::kNoObject) {
    return true;
  }
  engine::Hit hit;
  return engine::Raycast(hang.anchor - Vector{0.0f, kReach, 0.0f}, {0.0f, 2.0f * kReach, 0.0f},
                         hit) &&
         hit.object == hang.object;
}

/** Goes over to the crawl when the ceiling is one for it. */
bool TryCrawl(const Hero& hero, const Vector& place) {
  engine::Hit hit;
  if (!FindCeiling(place, hit) || hit.object != engine::kNoObject ||
      hit.place.y > GetHang(hero).anchor.y + kReach || (hit.surface & kSurfaceCrawl) == 0 ||
      (hit.surface & kSurfaceNoCrawl) != 0 || hit.normal.y > kFlat || !hero.CanCrawl()) {
    return false;
  }
  hero.StartCrawl(hit);
  return true;
}

/** Changes the length of the web by the two buttons, as far as there is room. */
void Reel(const Hero& hero, Hang& hang, float distance, float seconds) {
  const bool is_down = hero.IsHeld(Action::kLightAttack);
  const bool is_up = hero.IsHeld(Action::kHeavyAttack);
  hang.can_reel |= !is_down && !is_up;
  float speed = 0.0f;
  if (hang.can_reel && is_down != is_up) {
    speed = is_down ? kReelSpeed.GetFloat() : -kReelSpeed.GetFloat();
  }
  const float change = kReelForce * seconds;
  hang.reel += Clamp(speed - hang.reel, -change, change);
  // The web may reach to a bit above the ground, counted from where he is.
  const float longest = Max(Min(distance + hero.GetHeight() - kRoom, kWebLength), kLeastLength);
  float length = hang.length + hang.reel * seconds;
  if (hang.reel < 0.0f && length < Max(distance - kSlack, kLeastLength)) {
    length = Max(Min(hang.length, distance - kSlack), kLeastLength);
    hang.reel = 0.0f;
  } else if (hang.reel > 0.0f && length > distance + kSlack) {
    length = Min(hang.length, distance + kSlack);
    hang.reel = 0.0f;
  }
  if (length > longest) {
    length = longest;
    hang.reel = Min(hang.reel, 0.0f);
  }
  hang.length = length;
}

/** Makes one step of a pendulum and returns the velocity for the physics. */
Vector Swing(const Hero& hero, Hang& hang, const Vector& to_anchor, Vector velocity,
             float seconds) {
  const float distance = GetLength(to_anchor);
  const Vector along = GetDirection(to_anchor, {0.0f, 1.0f, 0.0f});
  const Vector stick = hero.GetStick(along);
  const bool is_steered = Dot(stick, stick) > 0.0f;

  const float wanted = hero.IsHeld(Action::kSwing) ? 1.0f : 0.0f;
  hang.fast += Clamp(wanted - hang.fast, -kFastRamp * seconds, kFastRamp * seconds);
  const float top_speed =
      reeot::Lerp(kSwingSpeed.GetFloat(), kFastSwingSpeed.GetFloat(), hang.fast);

  // The more level the web, the less he can push, or the stick would hold him up at the ceiling.
  const float push = top_speed * kPush * Clamp(along.y, 0.0f, 1.0f);
  const float speed_before = GetLength(velocity);
  velocity = velocity + (stick * push + Vector{0.0f, -kGravity, 0.0f}) * seconds;
  if (along.y < kHighest) {
    velocity.y = Min(velocity.y, 0.0f);  // not up to the ceiling and over it
  }
  velocity = velocity - along * Dot(velocity, along);
  velocity = velocity * reeot::Exp(-(is_steered ? kDragSteered : kDragFree) * seconds);
  // Only what the stick adds is limited. A hang that begins fast stays fast for a while.
  const float speed = GetLength(velocity);
  const float limit = Max(top_speed, speed_before * reeot::Exp(-kDragFree * seconds));
  if (speed > limit) {
    velocity = velocity * (limit / speed);
  }
  // The web itself: it holds him at its length, and moves him when that changes.
  const float most = Max(kWebPull, kReelSpeed.GetFloat() * 1.5f);
  hang.velocity = velocity + along * Clamp((distance - hang.length) / seconds, -most, most);
  return hang.velocity;
}

/** Turns him along the way he swings, with the web above him. */
void Turn(const Hero& hero, Hang& hang, const Vector& to_anchor, float seconds) {
  if (hang.shot > 0.0f) {
    hang.shot -= seconds;
    hero.GoOnTurning(seconds);  // the shot turns him to the enemy
    return;
  }
  const Vector up = GetDirection(to_anchor, {0.0f, 1.0f, 0.0f});
  const engine::Directions now = engine::GetDirections();
  const Vector way = {hang.velocity.x, 0.0f, hang.velocity.z};
  Vector front = GetLength(way) > kLeastSpeedToTurn ? way : now.front;
  front = front - up * Dot(front, up);
  if (GetLength(front) < 0.1f) {
    front = now.up - up * Dot(now.up, up);  // he looked along the web
  }
  hero.Turn(GetDirection(front, {0.0f, 0.0f, 1.0f}), up, kTurnSpeed, seconds);
}

void UpdateHang(const Hero& hero, float seconds) {
  hero.ForgetAttacks();
  if (!is_on || hero.IsOnAutopilot() || hero.IsPressed(Action::kStick)) {
    hero.SetState(hero::kFall);
    return;
  }
  if (hero.IsPressed(Action::kJump)) {
    hero.SetState(hero::kDoubleJump);
    return;
  }
  if (!(seconds > 0.0f)) {
    return;
  }
  seconds = Min(seconds, kLongestStep);
  Hang& hang = GetHang(hero);
  const Vector place = engine::GetPosition();
  const Vector to_anchor = hang.anchor - place;
  if (reeot::Abs(GetLength(to_anchor) - hang.length) > kLostDistance || !IsHeld(hang)) {
    hero.SetState(hero::kFall);  // he or the ceiling was moved
    return;
  }
  if (hero.IsPressed(Action::kWebShot)) {
    hero.ShootAtEnemies();
    hang.shot = kShotTime;
  }
  Reel(hero, hang, GetLength(to_anchor), seconds);
  if (hang.reel < 0.0f || hero.IsHeld(Action::kHeavyAttack)) {
    const bool is_at_top = GetLength(to_anchor) < kLeastLength + kReach;
    if (hang.can_reel && is_at_top && TryCrawl(hero, place)) {
      return;
    }
  }
  // Until 1.1 he stayed in the hang and in its pose at any speed:
  //   engine::SetVelocity(game, Swing(hero, hang, to_anchor, engine::GetVelocity(game), seconds));
  //   Turn(game, hero, hang, to_anchor, seconds);
  const Vector velocity = Swing(hero, hang, to_anchor, engine::GetVelocity(), seconds);
  engine::SetVelocity(velocity);
  const Vector along = GetDirection(to_anchor, {0.0f, 1.0f, 0.0f});
  const float speed = GetLength(velocity - along * Dot(velocity, along));  // without the reel
  if (TrySwing(hero, hang, speed)) {
    return;
  }
  // Until 1.2:
  //   UpdateLook(hero, hang, speed, seconds);
  Turn(hero, hang, to_anchor, seconds);
}

}  // namespace

// Until 1.4 a hook got the registers, not the arguments, see also hero.cpp:
//
//   REEOT_HOOK(CheckAirToCrawl, function::eot_BaseHeroSM_CheckAirToCrawl) {
//     if (TryHang(game, Hero(game, game.r(3)))) {
//       game.r(3) = 1;
//       return;
//     }
//     original(game);
//   }

// The hero is in the air and looks for a wall.
REEOT_HOOK(CheckAirToCrawl, function::eot_BaseHeroSM_CheckAirToCrawl, uint32_t,
           (uint32_t address)) {
  return TryHang(Hero(address)) ? 1 : original.Continue();
}

// After the state has done its step.
REEOT_HOOK(PostUpdateState, function::eot_BaseHeroSM_PostUpdateState, void,
           (uint32_t address, float seconds)) {
  const Hero hero(address);
  original.Continue();
  if (!hero.IsMainLayer()) {
    return;
  }
  hero.SetHangPoses(is_on);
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

// A state begins. Its own code runs between these two.
REEOT_HOOK(PreEnterState, function::eot_BaseHeroSM_PreEnterState, void,
           (uint32_t address, uint32_t before)) {
  if (before == hero::kHang) {
    ExitHang(Hero(address));
  }
  original.Continue();
}

REEOT_HOOK(PostEnterState, function::eot_BaseHeroSM_PostEnterState, void, (uint32_t address)) {
  const Hero hero(address);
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

// A scene can take the hero over at once, and then no state begins.
REEOT_HOOK(HandleMessage, function::eot_BaseHeroSM_HandleMessage, void,
           (uint32_t address, uint32_t message)) {
  const Hero hero(address);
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

// What the rest of the game knows about a state, as marks.
REEOT_HOOK(GetStateFlags, function::eot_BaseHeroSM_GetStateFlags, uint32_t,
           (uint32_t address, uint32_t state)) {
  return state == hero::kHang ? kFlagsInAir : original.Continue();
}

// Where a shot goes. The game aims level, which misses all enemies below a hero who hangs.
REEOT_HOOK(AimShot, function::eot_BaseHeroSM_UpdateAim, void, (uint32_t address)) {
  const Hero hero(address);
  original.Continue();
  if (hero.GetStates().current == hero::kHang) {
    hero.AimWithCamera();
  }
}

// Which animation a shot has, for the part of the hero that shoots. The game chooses by his state
// and does not know this one.
REEOT_HOOK(GetShotAnimation, function::eot_HeroWebShot_GetAnimation, uint32_t, (uint32_t shooter)) {
  // Until 1.1 there was no hook here, so the hang got the shot for all other states, the one from
  // the ground:
  //   original(game);
  // Until 1.2 this was the shot of a web swing with all of its bones, and he took its pose for it.
  // Now it is only the arm, see hang_poses.h. The game knows a shot by its place in the table, so
  // SetHangShot puts it there, or the end of a shot would not be noticed.
  const Hero hero = Hero::GetShooting(shooter);
  if (hero.GetStates().current == hero::kHang) {
    if (const uint32_t animation = hero.GetSwingShot()) {
      return animation;
    }
  }
  return original.Continue();
}

REEOT_ON(kReeotEventEnabled) {
  is_on = number != 0;
}

REEOT_START() {
  // Without the hooks a hero who hangs would stay in a state without code.
  reeot_keep_hooks();
  if (!hang_poses::Load()) {
    reeot::LogWarning("The animations of the hang can't be loaded, the game's own ones stay");
  }
}
