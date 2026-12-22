#pragma once
#include <string>
#include <vector>
#include <map>
namespace profiles {
struct Profile { std::wstring name=L"Standard"; std::vector<std::wstring> apps{L"CS2"}; bool applyResolution=true; };
struct Settings { std::wstring active=L"Standard", language=L"de", minimize=L"Taskbar", monitor, corner=L"TopLeft", detectedAt; std::map<std::wstring,std::wstring> programs; std::vector<Profile> profiles{Profile{}}; };
// Native settings are separate from the PowerShell installation. A missing native file is imported once from the legacy file.
bool load(Settings& settings, std::wstring& error);
bool save(const Settings& settings, std::wstring& error);
std::wstring path();
}
