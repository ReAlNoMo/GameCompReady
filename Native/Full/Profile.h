#pragma once
#include <string>
#include <vector>
#include <map>
#include <array>
namespace profiles {
struct GameColor { bool enabled=false; std::array<int,5> values{}; };
struct Profile { std::wstring name=L"Standard"; std::vector<std::wstring> apps{L"CS2"}; bool applyResolution=true; std::map<std::wstring,bool> applyResolutions{}; std::map<std::wstring,GameColor> gameColors{}, nvidiaGameColors{}; std::wstring audioOutput{}; };
// CS2 keeps the legacy boolean authoritative for older callers.
inline bool resolutionEnabled(const Profile& p,const std::wstring& game){if(game==L"CS2")return p.applyResolution;auto it=p.applyResolutions.find(game);return it!=p.applyResolutions.end() && it->second;}
inline void setResolutionEnabled(Profile& p,const std::wstring& game,bool enabled){p.applyResolutions[game]=enabled;if(game==L"CS2")p.applyResolution=enabled;}
struct Settings { bool exitAfterLaunch=false,automaticUpdates=false; std::wstring active=L"Standard", language=L"de", minimize=L"Taskbar", monitor, corner=L"TopLeft", detectedAt; std::map<std::wstring,std::wstring> programs; std::vector<Profile> profiles{Profile{}}; };
// Native settings are separate from the PowerShell installation. A missing native file is imported once from the legacy file.
bool load(Settings& settings, std::wstring& error);
bool save(const Settings& settings, std::wstring& error);
// Only saved profiles travel between installations. Import leaves the output unchanged on failure.
bool exportAll(const std::wstring& filename, const Settings& settings, std::wstring& error);
bool importAll(const std::wstring& filename, std::vector<Profile>& imported, std::wstring& error);
std::wstring path();
}
