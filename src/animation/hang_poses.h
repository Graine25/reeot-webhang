//--------------------------------------------------------------------------------------
// hang_poses.h
//
// The animations that the mod brings along. The game has none for a shot from the hang.
//
//      WebHang_In, _Loop, _Out  - Upside down on the web, with the front of the model to
//                                 the enemy
//      WebHang_Shot_*           - A shot with the free arm, one for each hero. The other
//                                 bones are not in it, so they go on with the hang
//
// HOW TO CHANGE ONE
//      1) Open its .glb from the folder animations in Blender
//      2) Change it, and export it under the same name
//      3) Build. The tool pkzanim, which is a part of PKZLib, turns all of them into one
//         package of the game: animations/reeot_webhang.pkz in the pack
//
// HOW TO ADD ONE
//      1) Take one out of the game, as tools/make_animations.ps1 does, or copy a .glb with
//         its .anim.json, and give it a new name
//      2) Load it, and give the handle to the game:
//
//              reeot::Animation wave;
//              wave.Load("animations/reeot_webhang.pkz", "MyMod_Wave");  // in REEOT_START
//              ...
//              uint32_t handle = wave.GetHandle();                       // in a hook
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include <reeot/reeot.hpp>

namespace hang_poses {

/** In the order of the game's table. */
enum Pose {
  kBegin,  // He turns over
  kHang,   // Repeats
  kEnd,    // He turns back
  kPoseCount
};

/** While the mod loads. @return False when one is missing, then the game's own stay. */
bool Load();

/** Returns what a hero plays in place of a pose of the game. Not while the mod loads. */
uint32_t GetPose(Pose pose);

/**
 * Returns the shot with the left arm, the right one holds the web.
 *
 * @param usual The one of the web swing, which says which hero it is.
 */
uint32_t GetShot(uint32_t usual);

}  // namespace hang_poses
