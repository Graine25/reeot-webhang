#include "hang_poses.h"

namespace hang_poses {

namespace {

using reeot::Animation;
using reeot::Array;
using reeot::At;
using reeot::BigU32;

// The build makes it from the files in animations\.
constexpr const char* kPackage = "animations/reeot_webhang.pkz";
constexpr const char* kPoseNames[] = {
    "WebHang_In",    // he turns over in half a second
    "WebHang_Loop",  // repeats
    "WebHang_Out",   // he turns back
};

struct Shot {
  const char* name;
  uint32_t usual;  // CRC of what the game plays in a web swing
  Animation animation;
};

Array<Animation, kPoseCount> poses;
Array<Shot, 2> shots = {{
    {"WebHang_Shot_Amazing", 0xCF8C8C59, {}},
    {"WebHang_Shot_2099", 0xC79371E3, {}},
}};
bool are_ready = false;

// Until 1.3 the mod had no animations of its own. It took these of the game when it loaded, and cut
// and turned them there. That made the look depend on code that ran on every PC, and nobody could
// open the result and change it. Now tools\make_animations.ps1 does the same once, into files.
//
// // The names have more than the 63 letters that a package keeps, so these are their CRCs.
// constexpr const char* kPoseNames[] = {
//     "0x1B87015C",  // SM_Web_Air_Idle#In, he turns over in half a second
//     "0xDB9DC9D5",  // SM_Web_Air_Idle#Anim, repeats
//     "0x5A047951",  // SM_Web_Air_Idle#Out, he turns back
// };
// constexpr const char* kRoot = "Ctrl_Master";  // the whole body hangs on it
// constexpr reeot::Vector kUp = {0.0f, 1.0f, 0.0f};
// constexpr float kHalfTurn = 180.0f;
//
// struct Shot {
//   const char* package;
//   const char* name;
//   uint32_t usual;  // CRC of what the game plays in a web swing
//   Animation animation;
// };
// std::array<Shot, 2> shots = {{
//     {"BaseAmazing", "0x70339264", 0xCF8C8C59, {}},  // SMA_WebShot_Web_SwingWebShot#Webshot_Left
//     {"Base2099", "0x9F4482EC", 0xC79371E3, {}},     // SM99_...
// }};
//
// bool Load() {
//   are_ready = true;
//   for (int pose = 0; pose < kPoseCount; ++pose) {
//     // He begins and ends upright, where the front of the model is his own.
//     const float from = pose == kBegin ? 0.0f : kHalfTurn;
//     const float to = pose == kEnd ? 0.0f : kHalfTurn;
//     are_ready &= poses[pose].Load("BaseHero", kPoseNames[pose]) &&
//                  poses[pose].TurnBone(kRoot, kUp, from, to);
//   }
//   for (Shot& shot : shots) {
//     are_ready &= shot.animation.Load(shot.package, shot.name) &&
//                  shot.animation.KeepBones(reeot::kLeftArm);
//   }
//   return are_ready;
// }

// The engine's table of handles, for each a count that has to be the same and the object.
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
