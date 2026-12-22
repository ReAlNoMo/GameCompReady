#pragma once
#include <windows.h>
#include <string>
namespace logview {
enum class Kind { Heading, Info, Success, Warning, Error };
// Parent owns the returned control. The caller must keep msftedit.dll loaded.
HWND create(HWND parent, HINSTANCE instance, int id, HFONT font);
void append(HWND edit, const std::wstring& text, Kind kind);
}
