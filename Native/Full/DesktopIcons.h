#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
namespace launcher {
struct DesktopIconPosition { std::wstring name; POINT point; };
bool findFreeIconSlot(const RECT& work,POINT origin,POINT spacing,const std::vector<DesktopIconPosition>& icons,size_t exclude,POINT& target);
// Position snapshots can only be restored when automatic icon arrangement is off.
bool iconArrangementAllowed(DWORD folderFlags);
bool desktopIconPositionsMatch(const std::vector<DesktopIconPosition>& expected, const std::vector<DesktopIconPosition>& actual);
// Call from an initialized STA. Names must be unique; no desktop mutation.
bool readDesktopIcons(std::vector<DesktopIconPosition>& icons, long& error);
// Position restore rejects missing/duplicate names before changing any positions.
bool restoreDesktopIcons(const std::vector<DesktopIconPosition>& icons, long& error);
bool placeShortcutOnPrimary(const std::wstring& name,const std::wstring& path,long& error);
namespace detail {
// Captures the initial view and refreshes it once if the saved item set differs.
HRESULT prepareDesktopIconRestore(
    const std::vector<DesktopIconPosition>& expected,
    std::vector<DesktopIconPosition>& current,
    const std::function<HRESULT(std::vector<DesktopIconPosition>&)>& capture,
    const std::function<HRESULT()>& refresh);
}
}
namespace launcher {
// Snapshot path must be in an existing user-writable directory; never replaces a file.
bool saveDesktopIcons(const std::wstring& path, const std::vector<DesktopIconPosition>& icons, unsigned long& error);
bool loadDesktopIcons(const std::wstring& path, std::vector<DesktopIconPosition>& icons, unsigned long& error);
// Caller owns a regular-file HANDLE held without write/delete sharing.
bool loadDesktopIconsHandle(HANDLE file, std::vector<DesktopIconPosition>& icons, unsigned long& error);
}
