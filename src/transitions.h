//--------------------------------------------------------------------------------------
// transitions.h
//
// All ways into the hang and out of it. Each function first looks whether its change is
// possible now, and only then changes the state. So they can be called in every frame.
//
//      INTO THE HANG
//      TryHang()     - From a jump, a fall or a web swing, by the button
//      TryDrop()     - From a crawl on a ceiling, by the button. First he drops
//      UpdateDrop()  - Until he has turned over. Then he hangs
//      TryRelax()    - From a web swing that got slow, by itself
//
//      OUT OF THE HANG
//      TrySwing()    - Into a web swing, when he is fast and the trigger is held
//      TryCrawl()    - Onto the ceiling, at the top of the web
//      EndChange()   - Cleans up when something else came up on the way
//
//      Letting go and jumping off are one line each, in UpdateHang().
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include "hang.h"

namespace web_hang {

/** @return Whether the hang begins. */
bool TryHang(const hero::Hero& hero);

void TryDrop(const hero::Hero& hero);
void UpdateDrop(const hero::Hero& hero);

/** @return Whether the hang begins, on the web of the web swing. */
bool TryRelax(const hero::Hero& hero);

/**
 * @param speed Across the web.
 * @return Whether the web swing begins, on the web of the hang.
 */
bool TrySwing(const hero::Hero& hero, Hang& hang, float speed);

/** @return Whether he goes onto the ceiling. */
bool TryCrawl(const hero::Hero& hero, const reeot::Vector& place);

/** Lets a web go that waits for a hang or a web swing which does not come any more. */
void EndChange(const hero::Hero& hero);

}  // namespace web_hang
