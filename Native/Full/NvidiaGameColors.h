#pragma once
#include "AmdGameColors.h"

namespace nvidiagamecolors {
bool detect(amdgamecolors::Values& defaults, amdgamecolors::Limits& limits);
bool inspect(amdgamecolors::Snapshot& current, amdgamecolors::Limits& limits);
// This operation can fail after modifying hardware. Persist the original snapshot before calling.
bool apply(const amdgamecolors::Snapshot& target);
}
