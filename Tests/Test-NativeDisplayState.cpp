#include "../Native/Full/DisplayState.h"
#include "../Native/Full/Display.h"
#include <cassert>
#include <iostream>
namespace launcher {
bool changed = false;
int restoreCalls = 0;
bool moved = false;
bool replaced = false;
bool fakeIdentity(const std::wstring& screen, std::wstring& id) { id=screen+(replaced?L"-replacement":L"-original"); return true; }
std::vector<MonitorInfo> monitors() { if (changed) return {{L"test", {}, {}, true}}; return {{L"test", {}, {}, true}, {L"other", {moved?11L:10L,0,20,20}, {}, false}}; }
bool currentPrimaryMode(DEVMODEW& m, std::wstring& d) { d=L"test"; m.dmPelsWidth=1920;m.dmPelsHeight=1440;m.dmDisplayFrequency=200;m.dmBitsPerPel=32;return true; }
bool restoreMode(const std::wstring&, const DEVMODEW&, LONG& result) { ++restoreCalls;result=DISP_CHANGE_SUCCESSFUL; return true; }
}
int main() {
 launcher::setMonitorIdentityProviderForTests(launcher::fakeIdentity);
 wchar_t dir[MAX_PATH]{}; assert(GetTempPathW(MAX_PATH,dir)); wchar_t path[MAX_PATH]{}; assert(GetTempFileNameW(dir,L"c2d",0,path)); assert(DeleteFileW(path));
 launcher::SavedDisplayState initial; initial.device=L"test"; initial.mode.dmPelsWidth=2560; initial.mode.dmPelsHeight=1440; initial.mode.dmDisplayFrequency=200; initial.mode.dmBitsPerPel=32;
 DWORD error=0; assert(launcher::saveDisplayState(path,initial,error)==launcher::SaveDisplayResult::Saved);
 assert(launcher::validateDisplayRestore(path,error)); assert(launcher::restoreCalls==0);
 initial.mode.dmPelsWidth=1920; assert(launcher::saveDisplayState(path,initial,error)==launcher::SaveDisplayResult::AlreadyExists);
 launcher::SavedDisplayState saved; assert(launcher::loadDisplayState(path,saved,error)); assert(saved.mode.dmPelsWidth==2560);
 LONG result=0; launcher::changed=true; assert(!launcher::restoreDisplayState(path,result,error)); assert(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES); launcher::changed=false;
 launcher::replaced=true; assert(!launcher::validateDisplayRestore(path,error)); assert(!launcher::restoreDisplayState(path,result,error)); assert(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES); launcher::replaced=false;
 // Crash during sidecar write must never authorize restore or delete the original.
 auto sidecar=std::wstring(path)+L".gaming"; HANDLE corrupt=CreateFileW(sidecar.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr); assert(corrupt!=INVALID_HANDLE_VALUE); DWORD written=0; assert(WriteFile(corrupt,"bad",3,&written,nullptr)); CloseHandle(corrupt);
 assert(!launcher::validateDisplayRestore(path,error)); assert(!launcher::restoreDisplayState(path,result,error)); assert(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES); assert(DeleteFileW(sidecar.c_str()));
 launcher::moved=true; assert(!launcher::restoreDisplayState(path,result,error)); assert(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES);
 assert(launcher::saveGamingTopology(path,error)==launcher::SaveDisplayResult::Saved);
 assert(launcher::validateDisplayRestore(path,error)); assert(launcher::restoreCalls==0);
 assert(launcher::saveGamingTopology(path,error)==launcher::SaveDisplayResult::AlreadyExists);
 launcher::moved=false; assert(!launcher::restoreDisplayState(path,result,error)); launcher::moved=true;
 assert(launcher::restoreDisplayState(path,result,error)); assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
 assert(GetFileAttributesW((std::wstring(path)+L".gaming").c_str())==INVALID_FILE_ATTRIBUTES);
 assert(!launcher::validateDisplayRestore(path,error)); assert(launcher::restoreCalls==1);
 std::cout << "Snapshot create, no-overwrite, load and simulated restore passed\n";
}


