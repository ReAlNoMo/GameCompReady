#pragma once
#include <windows.h>
#include <string>
#include <vector>
namespace launcher {
struct WindowPlacementResult { unsigned found = 0, changed = 0, failed = 0; };
WindowPlacementResult moveVisibleWindowsToPrimary(const std::vector<std::wstring>& executables);
WindowPlacementResult hideSteamWindows();
RECT primaryWindowBounds(const RECT& existing, const RECT& workArea);
}
