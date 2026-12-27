//--------------------------------------------------------------------------------------
// hero.h
//
// One hero of the game, as the move needs him. The rest of the mod uses this class, and does
// not have to know where things are in his memory.
//
// WHERE THINGS ARE
//      hero.h / hero.cpp   - This class
//      hero_layout.h       - Where things are in the memory of a hero
//      hero_functions.h    - Functions of the game that work on him
//      web_rope.h          - The web, which is an object of its own in the game
//
// EXAMPLE
//      In a hook that gets the state machine of a hero:
//
//              const hero::Hero hero(address);
//              if (hero.IsPressed(reeot::engine::Action::kJump)) {
//                hero.SetState(hero::kDoubleJump);
//              }
//
//      A Hero is only an address, so making one costs nothing. Make it anew in each hook
//      and never keep one: at the end of a level the address belongs to something else.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include <reeot/reeot.hpp>

namespace hero {

using reeot::Vector;

//--------------------------------------------------------------------------------------
// Name: enum State
// Desc: What a hero does, by the numbers of the game. These are the ones that touch the
//       hang, the game has many more.
//--------------------------------------------------------------------------------------
enum State : uint16_t {
  kJump = 8,
  kJumpOut = 9,       // Off a wall
  kDoubleJump = 11,
  kFall = 13,
  kHang = 24,         // Ours. It has a place in all tables of the game, but no code
  kZipLeap = 41,
  kSwingIn = 45,      // The web of a web swing goes out
  kSwing = 46,
  kSwingOut = 47,
  kCrawlIdle = 79,    // On a wall or a ceiling
  kCrawlMove = 80,
  kCrawlToJump = 83,  // He lets go of it
  kNoState = 0xFFFF,
};

//--------------------------------------------------------------------------------------
// Name: struct States
// Desc: The state now and the one that comes. They differ from SetState() until the game
//       has made the change, at its next step.
//--------------------------------------------------------------------------------------
struct States {
  uint16_t current = 0;
  uint16_t next = 0;
  bool IsChanging() const { return current != next; }
};

//--------------------------------------------------------------------------------------
// Name: class Hero
// Desc: One hero, by the address of his state machine.
//--------------------------------------------------------------------------------------
class Hero {
 public:
  explicit Hero(uint32_t address) : address_(address) {}

  /** The hero that a part for shooting belongs to. */
  static Hero GetShooting(uint32_t shooter);

  // Who he is and what he does
  States GetStates() const;
  void SetState(State state) const;
  uint32_t GetPlayer() const;  // 0 or 1
  /** The functions of a state come for three layers, and only the first one has states. */
  bool IsMainLayer() const;

  // What is possible now
  /** Whether the player controls him, and not a scene, an enemy or the end of his life. */
  bool IsFree() const;
  bool IsOnAutopilot() const;
  /** Whether the game lets him swing here, which it also does not in some scenes. */
  bool CanSwing() const;
  bool CanCrawl() const;

  // Buttons
  bool IsPressed(reeot::engine::Action action) const;  // Went down in this step
  bool IsHeld(reeot::engine::Action action) const;
  bool IsPressed(const reeot::Control& control) const;  // The same for one of the mod
  bool IsHeld(const reeot::Control& control) const;
  /**
   * Returns where the left stick points in the picture, in the plane across a direction.
   *
   * @return Its length is how far the stick is moved, up to 1.
   */
  Vector GetStick(const Vector& up) const;

  // Place and movement
  float GetHeight() const;  // From his place to the ground
  /** Turns him step by step. */
  void Turn(const Vector& front, const Vector& up, float speed, float seconds) const;
  /** Goes on with the turn that something else has asked for. */
  void GoOnTurning(float seconds) const;
  /** Lets the physics hang him up as in a swing, before the state begins. */
  void PrepareHang() const;
  void StopForces() const;
  void SetFallVelocity(const Vector& velocity) const;
  void AllowDoubleJump() const;

  // The web of the hang
  /** Shoots a web from his right hand, which holds until it is released. */
  void ShootWeb(const Vector& to) const;
  void ReleaseWeb() const;

  // Animations
  void PlayHangPose() const;
  /**
   * Puts the turned poses of hang_poses.h into his table of animations, or the game's own ones
   * back. The game goes on from one to the next by this table, and also uses it for a slow web
   * swing.
   */
  void SetHangPoses(bool are_turned) const;
  /** The same for the shot with the left arm. Only the hang has it, the web swing keeps its own. */
  void SetHangShot(bool is_on) const;

  // Shots and attacks
  /** Shoots webs at an enemy, as the button does elsewhere. */
  void ShootAtEnemies() const;
  void StopShooting() const;
  /** Lets him aim where the camera looks. */
  void AimWithCamera() const;
  /** The shot with the hand that does not hold the web, or 0 for the special shots of the game. */
  uint32_t GetSwingShot() const;
  /** Forgets presses, so that he does not attack after he has let go. */
  void ForgetAttacks() const;

  // The crawl of the game
  void StartCrawl(const reeot::engine::Hit& hit) const;
  /** Away from the surface that he crawls on. */
  Vector GetCrawlNormal() const;
  /** As with the button for a jump: he lets go, turns over and falls. */
  void DropFromCeiling() const;

  // The web swing of the game, see eot_BaseHeroSM_UpdateWebSwing
  /** Whether he has been slow for a while, below his web. The game turns him upside down then. */
  bool IsSwingSlow() const;
  Vector GetSwingAnchor() const;
  /** Makes the web of a web swing the one of the hang. */
  void TakeSwingWeb() const;
  /** Prepares a web swing on the web of the hang. The state has to follow. */
  void StartSwing(const Vector& anchor, float length) const;
  void ReleaseSwingWeb() const;

 private:
  // What is at a place in his state machine. The places are in hero_layout.h
  uint8_t& U8(uint32_t offset) const { return reeot::At<uint8_t>(address_ + offset); }
  reeot::BigU32& U32(uint32_t offset) const { return reeot::At<reeot::BigU32>(address_ + offset); }
  reeot::BigF32& F32(uint32_t offset) const { return reeot::At<reeot::BigF32>(address_ + offset); }
  reeot::BigVector& Vec(uint32_t offset) const {
    return reeot::At<reeot::BigVector>(address_ + offset);
  }

  uint32_t address_;  // Of his state machine, in the memory of the game
};

/** Metres a second for each second. The game keeps one value for the object whose code runs. */
void SetGravity(double gravity);

}  // namespace hero
