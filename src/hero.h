// What Web Hang needs to know about a hero of the game: where things are in his state machine, and
// the functions that work on it.

#pragma once

#include <reeot/reeot.hpp>

namespace hero {

using reeot::Vector;

enum State : uint16_t {
  kJump = 8,
  kJumpOut = 9,
  kDoubleJump = 11,
  kFall = 13,
  kHang = 24,  // it has a number and a place in all tables of the game, but no code
  kZipLeap = 41,
  kSwingIn = 45,
  kSwing = 46,
  kSwingOut = 47,
  kCrawlIdle = 79,
  kCrawlMove = 80,
  kCrawlToJump = 83,
  kNoState = 0xFFFF,
};

struct States {
  uint16_t current = 0;
  uint16_t next = 0;
  bool IsChanging() const { return current != next; }
};

/** One hero, by the address of his state machine. */
class Hero {
 public:
  explicit Hero(uint32_t address) : address_(address) {}

  States GetStates() const;
  void SetState(State state) const;

  /** Which of the two players. */
  uint32_t GetPlayer() const;

  /** The functions of a state come for three layers, and only the first one has states. */
  bool IsMainLayer() const;

  /** Whether the player controls him, and not a scene, an enemy or the end of his life. */
  bool IsFree() const;
  bool IsOnAutopilot() const;

  /** Whether the game lets him swing here, which it also does not in some scenes. */
  bool CanSwing() const;

  bool IsPressed(reeot::engine::Action action) const;
  bool IsHeld(reeot::engine::Action action) const;

  /**
   * Returns where the left stick points in the picture, in the plane across a direction.
   *
   * @return Its length is how far the stick is moved, up to 1.
   */
  Vector GetStick(const Vector& up) const;

  /** From his place to the ground. */
  float GetHeight() const;

  /** Turns him step by step. */
  void Turn(const Vector& front, const Vector& up, float speed, float seconds) const;
  /** Goes on with the turn that something else has asked for. */
  void GoOnTurning(float seconds) const;

  /** Shoots a web from his right hand, which holds until it is released. */
  void ShootWeb(const Vector& to) const;
  void ReleaseWeb() const;

  void PlayHangPose() const;

  /**
   * Puts the turned poses of hang_poses.h into his table of animations, or the game's own ones
   * back. The game goes on from one to the next by this table, and also uses it for a slow web
   * swing.
   */
  void SetHangPoses(bool are_turned) const;

  /** The same for the shot with the left arm. Only the hang has it, the web swing keeps its own. */
  void SetHangShot(bool is_on) const;

  /** Lets the physics hang him up as in a swing, before the state begins. */
  void PrepareHang() const;
  void StopForces() const;
  void SetFallVelocity(const Vector& velocity) const;
  void AllowDoubleJump() const;

  /** Forgets presses, so that he does not attack after he has let go. */
  void ForgetAttacks() const;

  /** Shoots webs at an enemy, as the button does elsewhere. */
  void ShootAtEnemies() const;
  void StopShooting() const;

  /** Lets him aim where the camera looks. */
  void AimWithCamera() const;

  bool CanCrawl() const;
  void StartCrawl(const reeot::engine::Hit& hit) const;

  // The web swing of the game, see eot_BaseHeroSM_UpdateWebSwing.

  /** Whether he has been slow for a while, below his web. The game turns him upside down then. */
  bool IsSwingSlow() const;
  Vector GetSwingAnchor() const;
  /** Makes the web of a web swing the one of the hang. */
  void TakeSwingWeb() const;
  /** Prepares a web swing on the web of the hang. The state has to follow. */
  void StartSwing(const Vector& anchor, float length) const;
  void ReleaseSwingWeb() const;
  // Until 1.2, for a hang that looked like a web swing:
  //   void PlaySwingPose() const;

  /** The hero that a part for shooting belongs to. */
  static Hero GetShooting(uint32_t shooter);
  /** The shot with the hand that does not hold the web, or 0 for the special shots of the game. */
  uint32_t GetSwingShot() const;

  /** Away from the surface that he crawls on. */
  Vector GetCrawlNormal() const;
  /** As with the button for a jump: he lets go, turns over and falls. */
  void DropFromCeiling() const;

 private:
  // What is at a place in his state machine.
  uint8_t& U8(uint32_t offset) const { return reeot::At<uint8_t>(address_ + offset); }
  reeot::BigU32& U32(uint32_t offset) const { return reeot::At<reeot::BigU32>(address_ + offset); }
  reeot::BigF32& F32(uint32_t offset) const { return reeot::At<reeot::BigF32>(address_ + offset); }
  reeot::BigVector& Vec(uint32_t offset) const {
    return reeot::At<reeot::BigVector>(address_ + offset);
  }

  uint32_t address_;
};

/** Metres a second for each second. The game keeps one value for the object whose code runs. */
void SetGravity(double gravity);

}  // namespace hero
