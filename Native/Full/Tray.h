#pragma once
#include <windows.h>
#include <string>
namespace tray {
constexpr UINT CallbackMessage = WM_APP + 73;
enum class Action { None, Restore, Exit };
bool add(HWND window, HICON icon, const std::wstring& tooltip);
void remove(HWND window);
// Call from the window procedure for CallbackMessage. Menu labels follow the active UI language.
Action handle(HWND window, LPARAM event, const std::wstring& restoreLabel, const std::wstring& exitLabel);
}
