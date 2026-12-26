#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
namespace launcher {
struct MonitorInfo { std::wstring device; RECT bounds; RECT work; bool primary; };
std::vector<MonitorInfo> monitors();
std::wstring primaryDisplayAdapterName();
bool currentPrimaryMode(DEVMODEW& mode, std::wstring& device);
enum class RefreshStrategy { NoCompatibleMode, SavedRefreshRate, DesktopRefreshRate, SupportedRefreshRate };
enum class PrimaryModeSupport { Supported, Unsupported, Unavailable };
bool selectDisplayMode(const DEVMODEW& current, const std::vector<DEVMODEW>& modes, unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy);
bool selectPrimaryMode(unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy);
PrimaryModeSupport selectTestedDisplayMode(const DEVMODEW& current, std::vector<DEVMODEW> modes,
    unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy,
    const std::function<LONG(const DEVMODEW&)>& test);
PrimaryModeSupport checkPrimaryMode(unsigned width, unsigned height, double savedHertz,
    DEVMODEW& selected, RefreshStrategy& strategy, std::wstring* primaryDevice=nullptr);
bool applyPrimaryMode(unsigned width, unsigned height, unsigned hz, LONG& result);
DEVMODEW prepareRestoreMode(const DEVMODEW& mode);
bool restoreMode(const std::wstring& device, const DEVMODEW& mode, LONG& result);
}
