#pragma once
#include <windows.h>
#include <string>
#include <vector>
namespace launcher {
struct SavedWindowPosition { HWND window{}; DWORD pid{}, thread{}; std::wstring monitor; RECT monitorRect{}, rectangle{}; bool maximized{}; };
struct WindowRestoreResult { unsigned restored{}, skipped{}, failed{}; };
std::vector<SavedWindowPosition> captureSecondaryWindowPositions();
WindowRestoreResult restoreSecondaryWindowPositions(const std::vector<SavedWindowPosition>& windows);
}
