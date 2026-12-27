// Until 1.4 the mod was a DLL, so it ran on Windows only. Each function got the registers of the
// game as `game`, and what the game had to read was put on its stack by hand:
//
//   const GameFunction<void(uint32_t, uint32_t)> kInitWebEndAtPoint{
//       function::eot_PositionHelper_InitPoint};
//
//   void Hero::ShootWeb(const Vector& to) const {
//     StackFrame frame(game_);
//     const auto web = frame.Push<WebData>();
//     const auto end = frame.Push(GuestVector(to));
//     kInitWebEndAtPoint(game_, web.GetAddress() + kWebEnd, end);
//     game_.U32(At(kWeb)) = kCreateWeb(game_, web);
//   }
//
// Now it is WebAssembly, and its memory is that of the game. A variable is where the game can read
// it, as long as it is made of the Big types.

#include "hero.h"

#include "hang_poses.h"

namespace hero {

namespace {

namespace engine = reeot::engine;
namespace function = reeot::function;

using reeot::Array;
using reeot::At;
using reeot::BigU32;
using reeot::BigVector;
using reeot::Function;

// The state machine of a hero.
constexpr uint32_t kLayer = 19;
constexpr uint32_t kSlots = 20;  // pointer to the current state and the next one
constexpr uint32_t kPlayer = 36;
constexpr uint32_t kShooter = 60;  // the part that shoots webs at enemies
constexpr uint32_t kAnimations = 280;
constexpr uint32_t kAnimationTable = 684;
constexpr uint32_t kAim = 784;
constexpr uint32_t kCrawlNormal = 868;
constexpr uint32_t kHandle = 1236;
constexpr uint32_t kInputMask = 1240;
constexpr uint32_t kHandBone = 1972;  // where the webs of the right hand begin
constexpr uint32_t kFallVelocity = 2292;
constexpr uint32_t kPhysicContexts = 2368;
constexpr uint32_t kHeight = 2408;
constexpr uint32_t kWalkMode = 8580;
constexpr uint32_t kWalkNormal = 4;
constexpr uint32_t kTurn = 8588;  // turns him towards a direction, step by step
constexpr uint32_t kTurnSpeedFront = kTurn + 132;
constexpr uint32_t kTurnSpeedUp = kTurn + 136;
constexpr uint32_t kWeb = 10024;  // a web that the game cleans up when the hero goes
constexpr uint32_t kShotAttack = 10344;
// The web swing. Its web is made and cleaned up apart from the one above.
constexpr uint32_t kSwingLength = 9296;
constexpr uint32_t kSwingPivot = 9328;   // what the physics use
constexpr uint32_t kSwingAnchor = 9340;  // what the pose uses, the same place
constexpr uint32_t kSwingTarget = 9464;
constexpr uint32_t kSwingObject = 9476;
constexpr uint32_t kSwingPhase = 9552;
constexpr uint32_t kSwingBlend = 9556;
constexpr uint32_t kSwingTargetWay = 9560;
constexpr uint32_t kSwingFrom = 9572;
constexpr uint32_t kSwingWeb = 10020;
constexpr uint32_t kSwingFlags = 14468;
constexpr uint8_t kHasSwingPhysics = 1;
constexpr uint32_t kSwingMarks = 14470;
constexpr uint8_t kIsSwingSlow = 2;
constexpr uint8_t kIsLeftHand = 0x20;  // holds the web
constexpr float kHandHeight = 2.1f;    // of the hand that holds the web, as the game counts it

// The part that shoots.
constexpr uint32_t kShooterHero = 36;
constexpr uint32_t kShooterKind = 40;  // 2 and 3 are special shots
constexpr uint32_t kSwingShots = 72;   // animations, one for each hand that holds the web
// How long each of ten buttons is held, and the presses that the attacks have not used yet.
constexpr uint32_t kAttackHeld = 10588;
constexpr uint32_t kAttackHeldSize = 40;
constexpr uint32_t kAttackPresses = 13444;
constexpr uint32_t kAttackPressesSize = 12;
constexpr uint32_t kIsStunned = 13812;
constexpr uint32_t kIsFrozen = 14436;
constexpr uint32_t kJumpFlags = 14454;
constexpr uint8_t kCanDoubleJump = 4;
constexpr uint32_t kPhysicFlags = 14455;
constexpr uint8_t kPhysicForces = 0xA0;
constexpr uint32_t kDeathFlags = 14462;
constexpr uint8_t kIsDying = 0x80;
constexpr uint32_t kNodeFlags = 14463;
constexpr uint8_t kIsHeldByNode = 0x10;
constexpr uint32_t kExternalControl = 14464;
constexpr uint32_t kAutopilotFlags = 14510;
constexpr uint8_t kIsOnAutopilot = 0x40;
constexpr uint32_t kHangingContext = 2;  // as in a swing

// The pose begins upright with both hands on the web, turns over, and goes on by itself.
constexpr uint32_t kHangAnimation = 0xC8;
constexpr uint32_t kAnimationSet = 0xE754006A;
constexpr uint32_t kTellsEnd = 0x10;
constexpr double kBlendTime = 0.15;

constexpr uint32_t kSwingAbility = 0x883D8798;
constexpr uint32_t kAbilityLock = 0x883CA104;
constexpr uint32_t kCameras = 0x883EBD74;  // one for each player
constexpr uint32_t kCameraSize = 204;

constexpr uint32_t kAbilityCrawl = 31;
constexpr uint32_t kAbilityStrongShot = 36;
constexpr uint32_t kAbilityStrongestShot = 37;
constexpr uint32_t kPlainShot = 75;  // the stronger ones follow

constexpr uint32_t kSurfaceFloor = 0x00400000;
constexpr uint32_t kCrawlOnFloor = 2;

constexpr double kWebFade = 0.7;
constexpr float kLeastStick = 0.1f;

constexpr Function<void(uint32_t, uint32_t)> kSetNextState{function::eot_BaseHeroSM_SetNextState};
constexpr Function<void(uint32_t, const BigVector*, const BigVector*, uint32_t, uint32_t)>
    kStartCrawl{function::eot_BaseHeroSM_StartTransitToCrawl};
constexpr Function<void(uint32_t)> kInitSwingPhysics{function::eot_BaseHeroSM_InitSwingPhysics};
constexpr Function<void(uint32_t)> kStartCrawlToJump{function::eot_BaseHeroSM_StartCrawlToJump};
constexpr Function<uint32_t(uint32_t, const BigVector*)> kGetCrawlType{
    function::eot_BaseHeroSM_GetCrawlType};
constexpr Function<bool(uint32_t)> kIsAbilityUnlocked{function::eot_IsAbilityUnlocked};
constexpr Function<void(uint32_t, const BigVector*, const BigVector*)> kSetTurn{
    function::eot_OrientationHelper_SetTarget};
constexpr Function<void(uint32_t, double, uint32_t)> kUpdateTurn{
    function::eot_OrientationHelper_Update};
constexpr Function<void(double)> kSetOwnGravity{function::eot_SetOwnGravity};
constexpr Function<void(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, double, double, double,
                        double, uint32_t)>
    kPlayAnimation{function::eot_AnimTreeHelper_Play};
constexpr Function<void(uint32_t)> kReleaseWeb{function::eot_WebRope_Kill};

constexpr Function<void(BigVector* way, uint32_t, const BigVector* plane, reeot::BigF32* amount)>
    kGetStickDirection{function::eot_BaseHeroSM_GetStickDirection};
constexpr Function<void(uint32_t)> kUpdateHeight{function::eot_BaseHeroSM_UpdateHeight};
constexpr Function<void(uint32_t)> kStartShot{function::eot_HeroWebShot_Start};
constexpr Function<void(uint32_t, uint32_t)> kStopShot{function::eot_HeroWebShot_Stop};
constexpr Function<void(uint32_t, Array<BigVector, 3>*, uint32_t)> kGetCameraDirections{
    function::eot_Camera_GetDirections};

/** What the game makes a web from: both ends, and marks. */
struct WebEnd {
  uint8_t data[68];
};
struct WebData {
  WebEnd hand;
  WebEnd point;
  uint8_t first[148];
  uint8_t marks;
  uint8_t second[11];
  reeot::BigF32 fade_time;
  uint8_t third[20];
};
static_assert(sizeof(WebData) == 320 && offsetof(WebData, fade_time) == 296);
constexpr uint8_t kWebKeepsSpeed = 2;

constexpr Function<void(WebData*)> kInitWeb{function::eot_WebRopeData_Init};
constexpr Function<void(WebEnd*, uint32_t, uint32_t, uint32_t, uint32_t)> kInitWebEndOnBone{
    function::eot_PositionHelper_InitObject};
constexpr Function<void(WebEnd*, const BigVector*)> kInitWebEndAtPoint{
    function::eot_PositionHelper_InitPoint};
constexpr Function<uint32_t(const WebData*)> kCreateWeb{function::eot_WebRope_Create};

}  // namespace

void SetGravity(double gravity) {
  kSetOwnGravity(gravity);
}

States Hero::GetStates() const {
  const uint32_t slot = U32(kSlots);
  if (slot == 0) {
    return {kNoState, kNoState};  // messages come before his first state
  }
  return {At<reeot::BigU16>(slot), At<reeot::BigU16>(slot + 2)};
}

void Hero::SetState(State state) const {
  kSetNextState(address_, state);
}

uint32_t Hero::GetPlayer() const {
  return U32(kPlayer) & 1;
}

bool Hero::IsMainLayer() const {
  return U8(kLayer) == 0;
}

bool Hero::IsOnAutopilot() const {
  return (U8(kAutopilotFlags) & kIsOnAutopilot) != 0;
}

bool Hero::IsFree() const {
  return U32(kIsStunned) == 0 && U32(kIsFrozen) == 0 && U32(kExternalControl) == 0 &&
         U32(kWalkMode) == kWalkNormal && (U8(kDeathFlags) & kIsDying) == 0 &&
         (U8(kNodeFlags) & kIsHeldByNode) == 0 && !IsOnAutopilot();
}

bool Hero::CanSwing() const {
  const uint8_t ability = At<uint8_t>(kSwingAbility);
  const uint8_t needed = At<BigU32>(kAbilityLock) == 0 ? 1 : 124;
  return (ability & 2) == 0 && (ability & needed) != 0;
}

bool Hero::IsPressed(engine::Action action) const {
  return engine::IsPressed(action, U32(kInputMask));
}

bool Hero::IsHeld(engine::Action action) const {
  return engine::GetInput(action, U32(kInputMask)) > 0.1f;
}

Vector Hero::GetStick(const Vector& up) const {
  if (IsOnAutopilot()) {
    return {};  // it would point along his path
  }
  BigVector way = Vector();
  const BigVector plane = up;
  reeot::BigF32 amount = 0.0f;
  kGetStickDirection(&way, address_, &plane, &amount);
  const float moved = amount;
  return moved >= kLeastStick ? Vector(way) * reeot::Min(moved, 1.0f) : Vector();
}

float Hero::GetHeight() const {
  kUpdateHeight(address_);
  return F32(kHeight);
}

void Hero::Turn(const Vector& front, const Vector& up, float speed, float seconds) const {
  const BigVector to_front = front;
  const BigVector to_up = up;
  kSetTurn(address_ + kTurn, &to_front, &to_up);
  F32(kTurnSpeedFront) = speed;
  F32(kTurnSpeedUp) = speed;
  GoOnTurning(seconds);
}

void Hero::GoOnTurning(float seconds) const {
  kUpdateTurn(address_ + kTurn, seconds, engine::kSelf);
}

void Hero::ShootWeb(const Vector& to) const {
  WebData web = {};
  const BigVector end = to;
  kInitWeb(&web);
  web.marks |= kWebKeepsSpeed;
  web.fade_time = float(kWebFade);
  kInitWebEndOnBone(&web.hand, U32(kHandle), U32(kHandBone), 0, 2);
  kInitWebEndAtPoint(&web.point, &end);
  kReleaseWeb(U32(kWeb));
  U32(kWeb) = kCreateWeb(&web);
  U8(kSwingMarks) &= uint8_t(~kIsLeftHand);
}

void Hero::ReleaseWeb() const {
  kReleaseWeb(U32(kWeb));
  U32(kWeb) = engine::kNoObject;
}

void Hero::PlayHangPose() const {
  const uint32_t pose = At<BigU32>(U32(kAnimationTable) + kHangAnimation);
  kPlayAnimation(address_ + kAnimations, kAnimationSet, pose, kTellsEnd, 2, kBlendTime, 0.0, 1.0,
                 1.0, 3);
}

// Until 1.2, the pose of a web swing for a fast hang and for each shot. It moves the whole body, so
// he came down from his web for every shot. 8 looked like a mark for a loop, but it holds the last
// picture, a loop has 1:
//
//   constexpr uint32_t kSwingLeftAnimation = 46 * 4;
//   constexpr uint32_t kSwingRightAnimation = 49 * 4;
//   constexpr uint32_t kRepeats = 8;
//   constexpr double kSwingBlendTime = 0.25;
//
//   void Hero::PlaySwingPose() const {
//     const bool is_left = (game_.U8(At(kSwingMarks)) & kIsLeftHand) != 0;
//     const uint32_t pose = game_.U32(game_.U32(At(kAnimationTable)) +
//                                     (is_left ? kSwingLeftAnimation : kSwingRightAnimation));
//     kPlayAnimation(game_, At(kAnimations), kAnimationSet, pose, kTellsEnd | kRepeats, 2u,
//                    kSwingBlendTime, 0.0, 1.0, 1.0, 3u);
//   }

namespace {

/** What is in the table of a hero without the mod. The game fills it again with every new hero. */
struct Originals {
  Array<uint32_t, hang_poses::kPoseCount> poses = {};
  uint32_t shot = 0;
};
Array<Originals, 2> originals;

/** Puts a new animation in a place, or back what was there. */
void Exchange(BigU32& place, uint32_t& original, uint32_t replacement, bool is_on) {
  if (replacement == kReeotNoAnimation) {
    return;
  }
  if (is_on && place != replacement) {
    original = place;
    place = replacement;
  } else if (!is_on && place == replacement) {
    place = original;
  }
}

}  // namespace

void Hero::SetHangPoses(bool are_turned) const {
  const uint32_t table = U32(kAnimationTable);
  if (table == 0) {
    return;
  }
  Array<uint32_t, hang_poses::kPoseCount>& usual = originals[GetPlayer()].poses;
  for (uint32_t i = 0; i < usual.GetSize(); ++i) {
    Exchange(At<BigU32>(table + kHangAnimation + i * 4), usual[i],
             hang_poses::GetPose(hang_poses::Pose(i)), are_turned);
  }
}

void Hero::SetHangShot(bool is_on) const {
  uint32_t& usual = originals[GetPlayer()].shot;
  BigU32& place = U32(kShooter + kSwingShots);
  Exchange(place, usual, hang_poses::GetShot(is_on ? uint32_t(place) : usual), is_on);
}

bool Hero::IsSwingSlow() const {
  return (U8(kSwingMarks) & kIsSwingSlow) != 0;
}

Vector Hero::GetSwingAnchor() const {
  return Vec(kSwingAnchor);
}

void Hero::TakeSwingWeb() const {
  ReleaseWeb();
  U32(kWeb) = uint32_t(U32(kSwingWeb));
  U32(kSwingWeb) = engine::kNoObject;
  U8(kSwingFlags) &= uint8_t(~kHasSwingPhysics);
}

void Hero::StartSwing(const Vector& anchor, float length) const {
  ReleaseSwingWeb();
  U32(kSwingWeb) = uint32_t(U32(kWeb));
  U32(kWeb) = engine::kNoObject;
  // All that the game fills in when it has found a place for a web, and in its state 45.
  F32(kSwingLength) = length - kHandHeight;
  constexpr uint32_t kPlaces[] = {kSwingPivot, kSwingAnchor, kSwingTarget, kSwingFrom};
  for (const uint32_t place : kPlaces) {
    Vec(place) = anchor;
  }
  Vec(kSwingTargetWay) = Vector();
  U32(kSwingObject) = engine::kNoObject;
  F32(kSwingBlend) = 0.0f;
  U32(kSwingPhase) = 1;
  kInitSwingPhysics(address_);
}

void Hero::ReleaseSwingWeb() const {
  kReleaseWeb(U32(kSwingWeb));
  U32(kSwingWeb) = engine::kNoObject;
  U8(kSwingFlags) &= uint8_t(~kHasSwingPhysics);
}

Hero Hero::GetShooting(uint32_t shooter) {
  return Hero(At<BigU32>(shooter + kShooterHero));
}

uint32_t Hero::GetSwingShot() const {
  const uint32_t kind = U32(kShooter + kShooterKind);
  if (kind == 2 || kind == 3) {
    return 0;
  }
  const bool is_left = (U8(kSwingMarks) & kIsLeftHand) != 0;
  return U32(kShooter + kSwingShots + (is_left ? 4 : 0));
}

void Hero::PrepareHang() const {
  At<BigU32>(U32(kPhysicContexts) + kHang * 4) = kHangingContext;
}

void Hero::StopForces() const {
  U8(kPhysicFlags) &= uint8_t(~kPhysicForces);
}

void Hero::SetFallVelocity(const Vector& velocity) const {
  Vec(kFallVelocity) = velocity;
}

void Hero::AllowDoubleJump() const {
  U8(kJumpFlags) |= kCanDoubleJump;
}

void Hero::ForgetAttacks() const {
  __builtin_memset(&U8(kAttackHeld), 0, kAttackHeldSize);
  __builtin_memset(&U8(kAttackPresses), 0, kAttackPressesSize);
}

void Hero::ShootAtEnemies() const {
  uint32_t shot = kPlainShot;
  if (kIsAbilityUnlocked(kAbilityStrongestShot)) {
    shot += 2;
  } else if (kIsAbilityUnlocked(kAbilityStrongShot)) {
    shot += 1;
  }
  U32(kShotAttack) = shot;
  kStartShot(address_ + kShooter);
}

void Hero::StopShooting() const {
  kStopShot(address_ + kShooter, 1);
}

void Hero::AimWithCamera() const {
  Array<BigVector, 3> directions = {};
  const uint32_t camera = At<BigU32>(kCameras + kCameraSize * GetPlayer());
  kGetCameraDirections(camera, &directions, 0);
  const Vector front = reeot::GetDirection(directions[2], {});
  if (reeot::Dot(front, front) > 0.0f) {
    Vec(kAim) = front;
  }
}

bool Hero::CanCrawl() const {
  return kIsAbilityUnlocked(kAbilityCrawl);
}

void Hero::StartCrawl(const engine::Hit& hit) const {
  const BigVector position = hit.place;
  const BigVector normal = hit.normal;
  const uint32_t type =
      (hit.surface & kSurfaceFloor) != 0 ? kCrawlOnFloor : kGetCrawlType(hit.surface, &normal);
  kStartCrawl(address_, &position, &normal, type, 0);
}

Vector Hero::GetCrawlNormal() const {
  return Vec(kCrawlNormal);
}

void Hero::DropFromCeiling() const {
  kStartCrawlToJump(address_);
}

}  // namespace hero
