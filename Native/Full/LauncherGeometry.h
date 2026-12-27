#pragma once
#include <windows.h>
#include <cstddef>
#include <string>
#include <vector>
namespace geometry {
struct Monitor { std::wstring id; RECT work{}; bool primary=false; unsigned dpi=96; };
// Selects configured monitor, falling back to primary, then the first available.
// Returns monitors.size() when the inventory is empty.
std::size_t select(const std::vector<Monitor>& monitors, const std::wstring& preferred);
inline constexpr int defaultLogicalWidth=1070;
// Fits into the work area, leaving the taskbar accessible.
RECT calculate(const Monitor& monitor, bool right, int logicalWidth=defaultLogicalWidth);
}
