// The animations of the hang. The game has none for a shot from it, so the mod brings its own:
// files in animations\, which the build puts into the pack. tools\make_animations.ps1 has made them
// from parts of the game's, and Blender can change them.
//
//   hang   upside down on the web, with the front of the model to the enemy
//   shot   only the free arm. The other bones are not in it, so they go on with the hang
//
// Until 1.3 no data of the game was in the mod. It made these when it loaded, see hang_poses.cpp.

#pragma once

#include <reeot/reeot.hpp>

namespace hang_poses {

enum Pose { kBegin, kHang, kEnd, kPoseCount };  // in the order of the game's table

/** While the mod loads. @return False when one is missing, then the game's own stay. */
bool Load();

/** Returns what a hero plays in place of a pose of the game. Game thread. */
uint32_t GetPose(Pose pose);

/**
 * Returns the shot with the left arm, the right one holds the web.
 *
 * @param usual The one of the web swing, which says which hero it is.
 */
uint32_t GetShot(uint32_t usual);

}  // namespace hang_poses
