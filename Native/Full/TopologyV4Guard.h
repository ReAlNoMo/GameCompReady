#pragma once
#include <windows.h>
#include <string>
#include <vector>
namespace topologyv4 {
enum class GuardStatus { Ready, Busy, Abandoned, LegacyPresent, FileAccessError, MutexError };
// Holds a named mutex for the full lifetime. Construct in the same thread that
// will perform the operation; never proceed after an abandoned acquisition.
class SessionGuard {
public:
 SessionGuard(const std::wstring& name,const std::vector<std::wstring>& incompatiblePaths);
 ~SessionGuard();
 SessionGuard(const SessionGuard&)=delete; SessionGuard& operator=(const SessionGuard&)=delete;
 GuardStatus status() const { return status_; }
private:
 HANDLE mutex_=nullptr; bool held_=false; GuardStatus status_=GuardStatus::MutexError;
};
}
