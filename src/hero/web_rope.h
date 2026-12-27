//--------------------------------------------------------------------------------------
// web_rope.h
//
// The web that one can see. In the game it is an object of its own with two ends. Only
// hero.cpp uses this file, in Hero::ShootWeb().
//
// HOW TO MAKE ONE
//      1) kInitWeb()           - Fills a WebData with what the game usually has
//      2) kInitWebEndOnBone()  - One end follows a bone of an object, here the hand
//      3) kInitWebEndAtPoint() - The other end stays at a place, here the ceiling
//      4) kCreateWeb()         - Returns the handle of the new web
//      5) kReleaseWeb()        - Lets it go. It falls and fades away
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include <reeot/reeot.hpp>

namespace hero {

//--------------------------------------------------------------------------------------
// Name: struct WebEnd, struct WebData
// Desc: What the game makes a web from. The mod fills in the few parts that have a name,
//       the game does the rest. The sizes have to be those of the game, as it writes into
//       these, so the compiler checks them.
//--------------------------------------------------------------------------------------
struct WebEnd {
  uint8_t data[68];
};

struct WebData {
  WebEnd hand;              // Where it begins
  WebEnd point;             // Where it holds on
  uint8_t first[148];
  uint8_t marks;            // See kWebKeepsSpeed
  uint8_t second[11];
  reeot::BigF32 fade_time;  // Seconds, after it was released
  uint8_t third[20];
};
static_assert(sizeof(WebData) == 320 && offsetof(WebData, fade_time) == 296);

constexpr uint8_t kWebKeepsSpeed = 2;
constexpr float kWebFade = 0.7f;

constexpr reeot::Function<void(WebData* web)> kInitWeb{reeot::function::eot_WebRopeData_Init};
constexpr reeot::Function<void(WebEnd* end, uint32_t object, uint32_t bone, uint32_t, uint32_t)>
    kInitWebEndOnBone{reeot::function::eot_PositionHelper_InitObject};
constexpr reeot::Function<void(WebEnd* end, const reeot::BigVector* place)> kInitWebEndAtPoint{
    reeot::function::eot_PositionHelper_InitPoint};
constexpr reeot::Function<uint32_t(const WebData* web)> kCreateWeb{
    reeot::function::eot_WebRope_Create};
constexpr reeot::Function<void(uint32_t web)> kReleaseWeb{reeot::function::eot_WebRope_Kill};

}  // namespace hero
