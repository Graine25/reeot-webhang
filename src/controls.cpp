//--------------------------------------------------------------------------------------
// controls.cpp
//
// Connects the controls with their names in content/mod.toml. When a name is not there,
// the mod stops while it loads, and the log says which one it was.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#include "controls.h"

namespace web_hang::controls {

const reeot::Control hang("hang");
const reeot::Control down("down");
const reeot::Control up("up");

}  // namespace web_hang::controls
