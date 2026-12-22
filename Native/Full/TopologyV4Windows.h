#pragma once
#include "DisplayTopologyV4.h"
namespace topologyv4 {
// These functions use real Windows display APIs and must not be called in tests
// except enumeration. stageDisplay and commitDisplay change machine state.
bool enumerateWindows(std::vector<Display>& displays);
LONG testDisplay(const Display& display);
LONG stageDisplay(const Display& display);
LONG commitDisplay();
}
