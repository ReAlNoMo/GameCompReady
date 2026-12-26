#pragma once
#include <windows.h>
#include <string>

namespace profilesavedialog {
// Returns IDYES to save, IDNO to discard, or IDCANCEL to keep editing.
int show(HWND owner,bool english,const std::wstring& profileName);
}
