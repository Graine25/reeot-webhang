//--------------------------------------------------------------------------------------
// pendulum.h
//
// How the web moves the hero. All of these work on a Hang, change it, and leave the
// decision what happens next to hang.cpp.
//
//      Reel()           - Changes the length of the web by the two buttons
//      Swing()          - One step of the pendulum
//      Turn()           - Turns him the way he swings
//      GetSwingSpeed()  - From which speed on a hang is a web swing
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include "hang.h"

namespace web_hang {

/**
 * Changes the length of the web, as far as there is room.
 *
 * @param distance From him to the anchor. When something is in his way, it is not the length
 *                 of the web.
 */
void Reel(const hero::Hero& hero, Hang& hang, float distance, float seconds);

/**
 * Makes one step of the pendulum.
 *
 * @param to_anchor From him to the anchor.
 * @param velocity That he has now.
 * @return The velocity for the physics of the game. The hang keeps it too.
 */
reeot::Vector Swing(const hero::Hero& hero, Hang& hang, const reeot::Vector& to_anchor,
                    reeot::Vector velocity, float seconds);

/** Turns him the way he swings, with the web above him. */
void Turn(const hero::Hero& hero, Hang& hang, const reeot::Vector& to_anchor, float seconds);

/**
 * Returns the speed from which on a hang is a web swing.
 *
 * @param top_speed That the player can reach.
 * @param share Of the top speed, for a long web.
 * @param short_share Of the speed that brings him up to the ceiling, for a short web.
 */
float GetSwingSpeed(const Hang& hang, float top_speed, float share, float short_share);

}  // namespace web_hang
