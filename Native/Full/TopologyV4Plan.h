#pragma once
#include "DisplayTopologyV4.h"
namespace topologyv4 {
// Compute the gaming layout without changing Windows. Adjacent monitors retain
// their shared edge; ambiguous or overlapping layouts are rejected.
bool makeGamingPlan(const std::vector<Display>& current, const DEVMODEW& primaryMode, std::vector<Display>& target);
}
