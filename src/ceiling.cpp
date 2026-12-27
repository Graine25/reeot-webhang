//--------------------------------------------------------------------------------------
// ceiling.cpp
//
// Looks at the ceiling, with rays through the level.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "ceiling.h"

#include "tuning.h"

namespace web_hang {

using reeot::Vector;

namespace {

// Marks of a surface, as the levels of the game have them
constexpr uint32_t kSurfaceCrawl = 0x00280000;    // Made for crawling
constexpr uint32_t kSurfaceNoCrawl = 0x20010000;  // Never, even with the mark above

}  // namespace

bool FindCeiling(const Vector& place, reeot::engine::Hit& hit) {
  return reeot::engine::Raycast(place + Vector{0.0f, kEyeHeight, 0.0f}, {0.0f, kWebLength, 0.0f},
                                hit);
}

//--------------------------------------------------------------------------------------
// Name: IsHeld()
// Desc: A web can hold on to something that moves or breaks, such as a platform. This
//       looks from just below the anchor to just above it, whether that is still there.
//--------------------------------------------------------------------------------------
bool IsHeld(const Hang& hang) {
  if (hang.object == reeot::engine::kNoObject) {
    return true;
  }
  reeot::engine::Hit hit;
  return reeot::engine::Raycast(hang.anchor - Vector{0.0f, kReach, 0.0f},
                                {0.0f, 2.0f * kReach, 0.0f}, hit) &&
         hit.object == hang.object;
}

bool IsCrawlCeiling(const reeot::engine::Hit& hit) {
  return hit.object == reeot::engine::kNoObject && (hit.surface & kSurfaceCrawl) != 0 &&
         (hit.surface & kSurfaceNoCrawl) == 0 && hit.normal.y <= kFlat;
}

}  // namespace web_hang
