// Manual destructive display test: run only after explicit user approval.
#include "TopologyV4Production.h"
#include "TopologyV4Windows.h"
#include "TopologyV4Plan.h"
#include "Display.h"
#include "Profile.h"
#include <objbase.h>
#include <iostream>
#include <algorithm>
#include <string>
int wmain(int argc,wchar_t** argv) {
 if(argc!=2 || std::wstring(argv[1])!=L"--i-understand-display-will-change") {std::wcerr<<L"Explicit test argument required; no changes made.\n";return 2;}
 std::wcout<<L"This changes the primary display to 1920x1440 at 200 Hz, then restores all displays and desktop icons. Close games first. Type YES to continue: ";std::wstring consent;std::getline(std::wcin,consent);if(consent!=L"YES"){std::wcerr<<L"Cancelled.\n";return 2;}
 if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))){std::wcerr<<L"COM initialization failed.\n";return 1;}
 auto profile=profiles::path();auto slash=profile.find_last_of(L"\\/");if(slash==std::wstring::npos){std::wcerr<<L"Profile path unavailable.\n";return 1;}auto root=profile.substr(0,slash);
 std::vector<std::wstring> userFiles;for(auto name:{L"NativeDisplayBeforeGaming.bin",L"NativeIconPositions.bin",L"NativeDisplayBeforeGaming.bin.gaming",L"DisplayBeforeGaming.json",L"NativeDisplayV4.bin",L"NativeIconsV4.bin",L"NativeJournalV4.bin",L"NativeFinalizeV4.bin"})userFiles.push_back(root+L"\\"+name);
 // Hold the same recursive mutex as production for the complete operation.
 topologyv4::SessionGuard outer(L"Local\\CS2LauncherDisplayV4",userFiles);if(outer.status()!=topologyv4::GuardStatus::Ready){std::wcerr<<L"Existing backup, inaccessible path, or launcher operation: test blocked.\n";return 1;}
 std::vector<topologyv4::Display> original;if(!topologyv4::enumerateWindows(original)){std::wcerr<<L"Cannot enumerate displays.\n";return 1;}auto primary=std::find_if(original.begin(),original.end(),[](const auto& d){return d.primary;});if(primary==original.end()||(primary->mode.dmPelsWidth==1920&&primary->mode.dmPelsHeight==1440&&primary->mode.dmDisplayFrequency==200)){std::wcerr<<L"Primary mode already equals requested test mode, or is missing.\n";return 1;}
 DEVMODEW mode{};launcher::RefreshStrategy strategy{};if(!launcher::selectPrimaryMode(1920,1440,200.0,mode,strategy)||mode.dmPelsWidth!=1920||mode.dmPelsHeight!=1440||mode.dmDisplayFrequency!=200){std::wcerr<<L"Exact 1920x1440 at 200 Hz unavailable.\n";return 1;}
 std::vector<topologyv4::Display> target;if(!topologyv4::makeGamingPlan(original,mode,target)){std::wcerr<<L"Monitor layout cannot be safely planned.\n";return 1;}
 std::wstring folder=root;
 std::wcout<<L"Recovery files will be stored in the normal launcher profile: "<<folder<<L"\n";
 std::vector<std::wstring> legacy(userFiles.begin(),userFiles.begin()+4);
 topologyv4::ProductionPaths p{L"Local\\CS2LauncherDisplayV4",root+L"\\NativeDisplayV4.bin",root+L"\\NativeIconsV4.bin",root+L"\\NativeJournalV4.bin",root+L"\\NativeFinalizeV4.bin",legacy};
 auto begin=topologyv4::productionBegin(p,target);bool began=begin.guard==topologyv4::GuardStatus::Ready&&begin.lifecycle==topologyv4::LifecycleResult::Success;
 if(!began)std::wcerr<<L"Switch failed; attempting conservative recovery. Error "<<begin.error<<L".\n";
 auto recover=topologyv4::productionRecover(p);bool ready=recover.guard==topologyv4::GuardStatus::Ready&&(recover.lifecycle==topologyv4::LifecycleResult::NoPendingRecovery||recover.lifecycle==topologyv4::LifecycleResult::RecoverySucceededResetRequired||recover.lifecycle==topologyv4::LifecycleResult::Success);
 if(!ready){std::wcerr<<L"Recovery blocked, preserve backup files in: "<<folder<<L" error "<<recover.error<<L"\n";return 1;}
 DWORD a=GetFileAttributesW(p.snapshot.c_str());if(a==INVALID_FILE_ATTRIBUTES){auto e=GetLastError();if(e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND){std::wcerr<<L"No snapshot remains; test did not complete. Files retained in: "<<folder<<L"\n";return 1;}std::wcerr<<L"Snapshot inaccessible; preserve folder: "<<folder<<L"\n";return 1;}
 auto reset=topologyv4::productionReset(p);if(reset.guard!=topologyv4::GuardStatus::Ready||reset.lifecycle!=topologyv4::LifecycleResult::RestoredSnapshotsRetained||reset.finalize!=topologyv4::FinalizeResult::Complete){std::wcerr<<L"Restore incomplete; preserve backup files in: "<<folder<<L" error "<<reset.error<<L"\n";return 1;}
 CoUninitialize();if(!began){std::wcerr<<L"Switch did not complete, but restore finished.\n";return 1;}std::wcout<<L"Switch and verified display/icon restore succeeded.\n";return 0;
}
