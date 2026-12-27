//--------------------------------------------------------------------------------------
// tuning.h
//
// All numbers that make up the feel of the move. The player can't set these. What he can
// set is in settings.h.
//
// UNITS
//      Lengths are metres, times are seconds, speeds are metres a second.
//      Directions have the length 1, so their y says how steep they are: 1 is straight
//      up, 0 is level, -1 is straight down.
//
// HOW TO CHANGE THE FEEL
//      A calmer pendulum   - Less kGravity
//      Swings out longer   - Less kDragFree
//      Reacts more to the stick - More kPush
//      A web swing sooner  - Less kSwingShare
//
//      Change one number, build, and swing with the stick alone, then with the trigger.
//      Most of these depend on each other.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

namespace web_hang {

//--------------------------------------------------------------------------------------
// The web
//--------------------------------------------------------------------------------------
constexpr float kWebLength = 80.0f;   // The longest one
constexpr float kLeastLength = 3.0f;  // From the ceiling to his place, which is below his head
constexpr float kEyeHeight = 1.0f;    // Rays to the ceiling begin so far above his place
constexpr float kRoom = 1.0f;         // Has to stay free between him and the ground
constexpr float kReach = 0.5f;        // So far below the top he can already get onto the ceiling
constexpr float kSlack = 1.0f;        // How far the web goes on when something holds him back
constexpr float kWebPull = 12.0f;     // Speed at which the web corrects its length
constexpr float kReelForce = 40.0f;   // How fast the speed along the web changes
constexpr float kLostDistance = 6.0f;  // Further off than this, something else has moved him

//--------------------------------------------------------------------------------------
// The pendulum
//--------------------------------------------------------------------------------------
constexpr float kGravity = 16.0f;       // Less than in a fall, for a slow pendulum
constexpr double kFallGravity = -35.0;  // That of the game's own falls, for when he lets go
constexpr float kPush = 1.2f;           // Of the stick, for each metre a second of the top speed
constexpr float kDragSteered = 0.25f;   // Part of the speed that is lost in a second
constexpr float kDragFree = 1.6f;       // The same without the stick
constexpr float kFastRamp = 3.0f;       // From slow to fast and back, parts in a second
constexpr float kHighest = 0.2f;        // How level the web can get
constexpr float kLongestStep = 0.1f;    // A longer frame, such as after a pause, counts as this

//--------------------------------------------------------------------------------------
// Which way he looks
//--------------------------------------------------------------------------------------
constexpr float kTurnSpeed = 5.0f;           // Radians a second
constexpr float kLeastSpeedToTurn = 1.5f;    // Slower than this, he keeps his direction
constexpr float kShotTime = 0.4f;            // So long a shot turns him to the enemy

//--------------------------------------------------------------------------------------
// Between hang and web swing
//
// The two change into each other by speed. The speed for a hang is clearly lower than the
// one for a web swing. With the same number for both he would go back and forth.
//--------------------------------------------------------------------------------------
constexpr float kSwingShare = 0.95f;  // Of the top speed with the trigger, to become a web swing
constexpr float kShortSwing = 0.7f;   // On a short web he turns around before he gets that fast.
                                      // There it is this part of the speed that a swing up to the
                                      // level of the ceiling would need
constexpr float kRelaxShare = 0.5f;   // Of the speed for a web swing, to become a hang again
constexpr float kLeastSwing = 4.5f;   // Length of a web that is enough for a web swing
constexpr float kSteepWeb = 0.7f;     // A web swing only becomes a hang below its web

//--------------------------------------------------------------------------------------
// The way down from a ceiling
//--------------------------------------------------------------------------------------
constexpr float kLevelCeiling = -0.94f;  // Direction of a ceiling to drop from, 20 degrees off
constexpr float kFlat = -0.9f;           // Direction of a ceiling to climb onto
constexpr float kDropRoom = 6.0f;        // From the ceiling to the ground
constexpr float kUpright = 0.7f;         // When he has turned over far enough for the hang

}  // namespace web_hang
