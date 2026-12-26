#include "Display.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
namespace launcher {
static BOOL CALLBACK collect(HMONITOR monitor, HDC, LPRECT, LPARAM data) {
    MONITORINFOEXW info{}; info.cbSize = sizeof(info);
    if (GetMonitorInfoW(monitor, &info))
        reinterpret_cast<std::vector<MonitorInfo>*>(data)->push_back({info.szDevice, info.rcMonitor, info.rcWork, (info.dwFlags & MONITORINFOF_PRIMARY) != 0});
    return TRUE;
}
std::vector<MonitorInfo> monitors() {
    std::vector<MonitorInfo> result;
    EnumDisplayMonitors(nullptr, nullptr, collect, reinterpret_cast<LPARAM>(&result));
    return result;
}
std::wstring primaryDisplayAdapterName() {
    for (DWORD index=0;;++index) {
        DISPLAY_DEVICEW adapter{};
        adapter.cb=sizeof(adapter);
        if (!EnumDisplayDevicesW(nullptr,index,&adapter,0)) return {};
        constexpr DWORD required=DISPLAY_DEVICE_ATTACHED_TO_DESKTOP|DISPLAY_DEVICE_PRIMARY_DEVICE;
        if ((adapter.StateFlags&required)==required && !(adapter.StateFlags&DISPLAY_DEVICE_MIRRORING_DRIVER))
            return adapter.DeviceString;
    }
}
bool currentPrimaryMode(DEVMODEW& mode, std::wstring& device) {
    for (const auto& monitor : monitors()) if (monitor.primary) {
        device = monitor.device; mode = {}; mode.dmSize = sizeof(mode);
        return EnumDisplaySettingsW(device.c_str(), ENUM_CURRENT_SETTINGS, &mode) != 0;
    }
    return false;
}
bool selectDisplayMode(const DEVMODEW& current, const std::vector<DEVMODEW>& modes, unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy) {
    std::vector<DEVMODEW> matches;
    for (const auto& m : modes) if (m.dmPelsWidth==width && m.dmPelsHeight==height && m.dmDisplayFrequency>1 && m.dmBitsPerPel==current.dmBitsPerPel && m.dmDisplayFlags==current.dmDisplayFlags && m.dmDisplayOrientation==current.dmDisplayOrientation) matches.push_back(m);
    if(current.dmPelsWidth==width && current.dmPelsHeight==height && current.dmDisplayFrequency>1) matches.push_back(current);
    strategy=RefreshStrategy::NoCompatibleMode;
    if(matches.empty()) return false;
    if(std::isfinite(savedHertz) && savedHertz>1) {
        double distance=std::numeric_limits<double>::infinity();
        for(const auto& m:matches) { double d=std::abs(static_cast<double>(m.dmDisplayFrequency)-savedHertz); if(d<=1 && d<distance) {selected=m;distance=d;} }
        if(std::isfinite(distance)) {strategy=RefreshStrategy::SavedRefreshRate;return true;}
    }
    for(const auto& m:matches) if(m.dmDisplayFrequency==current.dmDisplayFrequency) {selected=m;strategy=RefreshStrategy::DesktopRefreshRate;return true;}
    double reference=std::isfinite(savedHertz) && savedHertz>1 ? savedHertz : current.dmDisplayFrequency;
    bool found=false; for(const auto& m:matches) if(m.dmDisplayFrequency<=reference && (!found || m.dmDisplayFrequency>selected.dmDisplayFrequency)) {selected=m;found=true;}
    if(!found) {selected=matches.front(); for(const auto& m:matches) if(m.dmDisplayFrequency<selected.dmDisplayFrequency) selected=m;}
    strategy=RefreshStrategy::SupportedRefreshRate; return true;
}
PrimaryModeSupport selectTestedDisplayMode(const DEVMODEW& current, std::vector<DEVMODEW> modes,
    unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy,
    const std::function<LONG(const DEVMODEW&)>& test) {
    bool unavailable=modes.empty();
    while(selectDisplayMode(current,modes,width,height,savedHertz,selected,strategy)){
        if(current.dmPelsWidth==width&&current.dmPelsHeight==height&&
           current.dmDisplayFrequency==selected.dmDisplayFrequency)return PrimaryModeSupport::Supported;
        auto candidate=prepareRestoreMode(selected);
        candidate.dmPosition=current.dmPosition;
        const LONG result=test(candidate);
        if(result==DISP_CHANGE_SUCCESSFUL){selected=candidate;return PrimaryModeSupport::Supported;}
        if(result!=DISP_CHANGE_BADMODE)unavailable=true;
        modes.erase(std::remove_if(modes.begin(),modes.end(),[&](const DEVMODEW& next){
            return next.dmPelsWidth==width&&next.dmPelsHeight==height&&
                next.dmDisplayFrequency==candidate.dmDisplayFrequency;
        }),modes.end());
    }
    return unavailable?PrimaryModeSupport::Unavailable:PrimaryModeSupport::Unsupported;
}
PrimaryModeSupport checkPrimaryMode(unsigned width, unsigned height, double savedHertz,
    DEVMODEW& selected, RefreshStrategy& strategy, std::wstring* primaryDevice) {
    DEVMODEW current{}; std::wstring device;
    if(!currentPrimaryMode(current,device)){strategy=RefreshStrategy::NoCompatibleMode;return PrimaryModeSupport::Unavailable;}
    if(primaryDevice)*primaryDevice=device;
    std::vector<DEVMODEW> modes; DEVMODEW candidate{}; candidate.dmSize=sizeof(candidate);
    for(DWORD i=0;EnumDisplaySettingsW(device.c_str(),i,&candidate);++i) {modes.push_back(candidate);candidate={};candidate.dmSize=sizeof(candidate);}
    return selectTestedDisplayMode(current,std::move(modes),width,height,savedHertz,selected,strategy,[&](const DEVMODEW& checked){
        auto mode=checked;
        return ChangeDisplaySettingsExW(device.c_str(),&mode,nullptr,CDS_TEST,nullptr);
    });
}
bool selectPrimaryMode(unsigned width, unsigned height, double savedHertz, DEVMODEW& selected, RefreshStrategy& strategy) {
    return checkPrimaryMode(width,height,savedHertz,selected,strategy)==PrimaryModeSupport::Supported;
}
bool applyPrimaryMode(unsigned width, unsigned height, unsigned hz, LONG& result) {
    DEVMODEW current{}; std::wstring device;
    if (!currentPrimaryMode(current, device)) { result = DISP_CHANGE_FAILED; return false; }
    DEVMODEW candidate{}; candidate.dmSize = sizeof(candidate);
    for (DWORD i = 0; EnumDisplaySettingsW(device.c_str(), i, &candidate); ++i) {
        if (candidate.dmPelsWidth == width && candidate.dmPelsHeight == height && candidate.dmDisplayFrequency == hz && candidate.dmBitsPerPel == current.dmBitsPerPel && candidate.dmDisplayFlags == current.dmDisplayFlags && candidate.dmDisplayOrientation == current.dmDisplayOrientation) {
            candidate.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY | DM_BITSPERPEL;
            result = ChangeDisplaySettingsExW(device.c_str(), &candidate, nullptr, CDS_TEST, nullptr);
            if (result != DISP_CHANGE_SUCCESSFUL) return false;
            result = ChangeDisplaySettingsExW(device.c_str(), &candidate, nullptr, 0, nullptr);
            return result == DISP_CHANGE_SUCCESSFUL;
        }
        candidate = {}; candidate.dmSize = sizeof(candidate);
    }
    result = DISP_CHANGE_BADMODE; return false;
}
DEVMODEW prepareRestoreMode(const DEVMODEW& mode) {
    auto copy=mode;
    copy.dmSize=sizeof(copy); copy.dmDriverExtra=0;
    copy.dmFields=DM_POSITION | DM_DISPLAYORIENTATION | DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFLAGS | DM_DISPLAYFREQUENCY;
    return copy;
}
bool restoreMode(const std::wstring& device, const DEVMODEW& mode, LONG& result) {
    auto copy = prepareRestoreMode(mode);
    result = ChangeDisplaySettingsExW(device.c_str(), &copy, nullptr, CDS_TEST, nullptr);
    if (result != DISP_CHANGE_SUCCESSFUL) return false;
    result = ChangeDisplaySettingsExW(device.c_str(), &copy, nullptr, 0, nullptr);
    return result == DISP_CHANGE_SUCCESSFUL;
}
}
