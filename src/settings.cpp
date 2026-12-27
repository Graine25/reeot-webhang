//--------------------------------------------------------------------------------------
// settings.cpp
//
// Connects the settings with their names in content/mod.toml. When a name is not there,
// the mod stops while it loads, and the log says which one it was.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "settings.h"

namespace web_hang::settings {

const reeot::Setting swing_speed("swing_speed");
const reeot::Setting fast_swing_speed("fast_swing_speed");
const reeot::Setting reel_speed("reel_speed");
const reeot::Setting hang_to_swing("hang_to_swing");
const reeot::Setting swing_to_hang("swing_to_hang");

}  // namespace web_hang::settings
