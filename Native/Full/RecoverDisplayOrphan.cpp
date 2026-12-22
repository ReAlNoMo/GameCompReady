#include "TopologyV4Production.h"
#include "Profile.h"
#include <iostream>

static bool absent(const std::wstring& path) {
 if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) return false;
 DWORD error=GetLastError(); return error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND;
}
int wmain(int argc,wchar_t** argv) {
 if(argc!=2 || std::wstring(argv[1])!=L"--recover-unchanged-display-only") { std::wcerr<<L"Explicit recovery argument required.\n"; return 2; }
 auto profile=profiles::path(); auto pos=profile.find_last_of(L"\\/"); if(pos==std::wstring::npos)return 1; auto root=profile.substr(0,pos);
 std::vector<std::wstring> legacy{root+L"\\NativeDisplayBeforeGaming.bin",root+L"\\NativeIconPositions.bin",root+L"\\NativeDisplayBeforeGaming.bin.gaming",root+L"\\DisplayBeforeGaming.json"};
 topologyv4::ProductionPaths p{L"Local\\CS2LauncherDisplayV4",root+L"\\NativeDisplayV4.bin",root+L"\\NativeIconsV4.bin",root+L"\\NativeJournalV4.bin",root+L"\\NativeFinalizeV4.bin",legacy};
 topologyv4::SessionGuard guard(p.mutex,legacy); if(guard.status()!=topologyv4::GuardStatus::Ready){std::wcerr<<L"Recovery blocked by lock or legacy backup.\n";return 1;}
 if(!absent(p.icons)||!absent(p.journal)||!absent(p.marker)||GetFileAttributesW(p.snapshot.c_str())==INVALID_FILE_ATTRIBUTES){std::wcerr<<L"State is not display-only; preserved.\n";return 1;}
 auto result=topologyv4::productionRecover(p);
 if(result.guard!=topologyv4::GuardStatus::Ready || result.lifecycle!=topologyv4::LifecycleResult::Success || !absent(p.snapshot)){std::wcerr<<L"Recovery blocked; snapshot preserved. Windows error "<<result.error<<L".\n";return 1;}
 std::wcout<<L"Unchanged display-only snapshot safely cleared; display was not changed.\n";return 0;
}
