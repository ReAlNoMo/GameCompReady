#pragma once
#include <windows.h>
#include <string>
#include <vector>
namespace launcher {
struct MonitorInfo { std::wstring device; RECT bounds; RECT work; bool primary; };
std::vector<MonitorInfo> monitors();
bool currentPrimaryMode(DEVMODEW& mode, std::wstring& device);
enum class RefreshStrategy { NoCompatibleMode, SavedRefreshRate, DesktopRefreshRate, SupportedRefreshRate };
bool selectDisplayMode(const DEVMODEW& current, const std::vector<DEVMODEW>& modes, unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy);
bool selectPrimaryMode(unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy);
bool applyPrimaryMode(unsigned width, unsigned height, unsigned hz, LONG& result);
DEVMODEW prepareRestoreMode(const DEVMODEW& mode);
bool restoreMode(const std::wstring& device, const DEVMODEW& mode, LONG& result);
}
