#pragma once
#include <windows.h>
#include "Profile.h"
namespace settingsdialog {
// accepted changes returned via settings and autostart; the caller must apply autostart.
bool show(HWND owner, profiles::Settings& settings, bool& autostart, void (*exportDiagnostics)(HWND) = nullptr, bool* checkUpdates = nullptr);
}
