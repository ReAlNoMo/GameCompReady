#pragma once
#include <windows.h>
#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace updates {
using Version=std::array<unsigned,3>;
struct Release {
 Version version{};
 std::wstring digest;
 uint64_t size=0;
};
enum class Status { Current,Available,Manual,Failed };
struct Check { Status status=Status::Failed; Release release; };
inline constexpr wchar_t releasesPage[]=L"https://github.com/ReAlNoMo/GameCompReady/releases/latest";

std::optional<Version> parseVersion(const std::wstring& text);
std::wstring versionText(const Version& version);
Check parseRelease(const std::string& json,const Version& installed);
Check check();
bool publisherConfigured();
std::optional<std::wstring> stage(const Release& release);
bool launchInstaller(const std::wstring& staged,const Release& release,bool english);
void signalReady(const std::wstring& eventName);
bool verifyPayload(const std::wstring& path,const Release& release);
bool runInstaller(DWORD parentId,const std::wstring& staged,const Release& release,bool english,const std::wstring& handoff);
bool validStageName(const std::wstring& name);
void discard(const std::wstring& staged);
#ifdef GCR_UPDATE_TESTING
bool testInstall(const std::wstring& target,const std::wstring& candidate);
#endif
}
