//--------------------------------------------------------------------------------------
// hang_poses.cpp
//
// Loads the animations of the mod and finds the right one for a hero.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "hang_poses.h"

namespace hang_poses {

namespace {

using reeot::Animation;
using reeot::Array;
using reeot::At;
using reeot::BigU32;

// The build makes this package from the files in the folder animations
constexpr const char* kPackage = "animations/reeot_webhang.pkz";

constexpr const char* kPoseNames[] = {
    "WebHang_In",    // He turns over in half a second
    "WebHang_Loop",  // Repeats
    "WebHang_Out",   // He turns back
};

//--------------------------------------------------------------------------------------
// Name: struct Shot
// Desc: The shot of one hero. The two heroes have different ones in the game, and that
//       is how the mod tells them apart.
//--------------------------------------------------------------------------------------
struct Shot {
  const char* name;
  uint32_t usual;  // CRC of the name of what the game plays in a web swing
  Animation animation;
};

Array<Animation, kPoseCount> poses;
Array<Shot, 2> shots = {{
    {"WebHang_Shot_Amazing", 0xCF8C8C59, {}},
    {"WebHang_Shot_2099", 0xC79371E3, {}},
}};
bool are_ready = false;

// The engine's table of handles. Each entry has a count, which has to be the same as in
// the handle, and the address of the object
constexpr uint32_t kHandles = 0x82501B2C;
constexpr uint32_t kHandleLimit = 0x6000;
constexpr uint32_t kResourceName = 4;

/** Returns the CRC of what a handle stands for, or 0. */
uint32_t GetName(uint32_t handle) {
  if ((handle >> 16) >= kHandleLimit) {
    return 0;
  }
  const uint32_t place = kHandles + (handle >> 16) * 8;
  const uint32_t resource = At<BigU32>(place + 4);
  if (At<BigU32>(place) != (handle & 0xFFFF) || resource == 0) {
    return 0;
  }
  return At<BigU32>(resource + kResourceName);
}

}  // namespace

bool Load() {
  are_ready = true;
  for (int pose = 0; pose < kPoseCount; ++pose) {
    are_ready &= poses[pose].Load(kPackage, kPoseNames[pose]);
  }
  for (Shot& shot : shots) {
    are_ready &= shot.animation.Load(kPackage, shot.name);
  }
  return are_ready;
}

uint32_t GetPose(Pose pose) {
  return are_ready ? poses[pose].GetHandle() : kReeotNoAnimation;
}

uint32_t GetShot(uint32_t usual) {
  const uint32_t name = GetName(usual);
  for (const Shot& shot : shots) {
    if (are_ready && shot.usual == name) {
      return shot.animation.GetHandle();
    }
  }
  return kReeotNoAnimation;
}

}  // namespace hang_poses
