//--------------------------------------------------------------------------------------
// ceiling.h
//
// Looks at the ceiling, with rays through the level.
//
// HOW TO CAST A RAY
//      reeot::engine::Hit hit;
//      if (reeot::engine::Raycast(from, way, hit)) {
//        // hit.place    - Where it has hit something
//        // hit.normal   - Away from the surface, so it points down at a ceiling
//        // hit.object   - What it was, or kNoObject for the level itself
//        // hit.surface  - Marks of the surface, such as whether he can crawl on it
//      }
//
//      `way` goes from the start to the end of the ray, so its length counts:
//      {0, 80, 0} looks 80 metres straight up.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include "hang.h"

namespace web_hang {

/**
 * Finds the ceiling above a place.
 *
 * @param hit What it has found. Unchanged when there is none.
 * @return Whether there is one that a web can reach.
 */
bool FindCeiling(const reeot::Vector& place, reeot::engine::Hit& hit);

/** Whether what holds the web is still where it was. The level itself always is. */
bool IsHeld(const Hang& hang);

/** Whether the hero could crawl on a surface that hangs above him. */
bool IsCrawlCeiling(const reeot::engine::Hit& hit);

}  // namespace web_hang
