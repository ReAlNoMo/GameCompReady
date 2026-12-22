#pragma once
#include <windows.h>
#include <string>
namespace launcher {
struct SavedDisplayState { std::wstring device; DEVMODEW mode{}; };
using MonitorIdentityProvider = bool (*)(const std::wstring&, std::wstring&);
// Test seam; pass nullptr to restore the Windows provider.
void setMonitorIdentityProviderForTests(MonitorIdentityProvider provider);
enum class SaveDisplayResult { Saved, AlreadyExists, Error };
// Existing snapshots are never replaced. Caller must create the parent folder.
SaveDisplayResult saveDisplayState(const std::wstring& path, const SavedDisplayState& state, DWORD& error);
// After changing mode, save the resulting topology independently without replacing either snapshot.
SaveDisplayResult saveGamingTopology(const std::wstring& path, DWORD& error);
bool loadDisplayState(const std::wstring& path, SavedDisplayState& state, DWORD& error);
// Read-only validation of the saved mode, optional gaming topology and current displays.
bool validateDisplayRestore(const std::wstring& path, DWORD& error);
// Deletes the snapshot only after the saved mode has been successfully restored.
bool restoreDisplayState(const std::wstring& path, LONG& displayResult, DWORD& error);
}
