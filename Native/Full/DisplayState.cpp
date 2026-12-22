#include "DisplayState.h"
#include "Display.h"
#include <cstdint>
#include <cstring>
namespace launcher {
namespace {
struct Data { char magic[8]; uint32_t version; wchar_t device[32]; DWORD width, height, hz, bits, flags, orientation; LONG x,y; DWORD monitorCount; wchar_t monitors[16][32]; wchar_t identity[16][512]; RECT bounds[16]; };
bool valid(const Data& d) { return !std::memcmp(d.magic, "CS2DISP", 8) && d.version == 3 && d.monitorCount > 0 && d.monitorCount <= 16 && d.device[0] && d.device[31] == 0 && d.width >= 320 && d.width <= 16384 && d.height >= 200 && d.height <= 16384 && d.hz >= 1 && d.hz <= 10000 && d.bits > 0 && d.bits <= 64 && d.orientation <= 3; }
bool windowsIdentity(const std::wstring& screen, std::wstring& identity) {
 DISPLAY_DEVICEW device{}; device.cb=sizeof(device);
 for(DWORD i=0;EnumDisplayDevicesW(screen.c_str(),i,&device,EDD_GET_DEVICE_INTERFACE_NAME);++i){
  if((device.StateFlags & DISPLAY_DEVICE_ACTIVE) && device.DeviceID[0]) { identity=device.DeviceID; return true; }
  device={}; device.cb=sizeof(device);
 }
 return false;
}
MonitorIdentityProvider identityProvider=windowsIdentity;
}
void setMonitorIdentityProviderForTests(MonitorIdentityProvider provider) { identityProvider=provider?provider:windowsIdentity; }
SaveDisplayResult saveDisplayState(const std::wstring& path, const SavedDisplayState& s, DWORD& error) {
 Data d{}; std::memcpy(d.magic, "CS2DISP", 8); d.version = 3;
 if (s.device.empty() || s.device.size() >= 32) { error = ERROR_INVALID_DATA; return SaveDisplayResult::Error; }
 std::memcpy(d.device, s.device.c_str(), (s.device.size()+1)*sizeof(wchar_t));
 d.width=s.mode.dmPelsWidth; d.height=s.mode.dmPelsHeight; d.hz=s.mode.dmDisplayFrequency; d.bits=s.mode.dmBitsPerPel; d.flags=s.mode.dmDisplayFlags; d.orientation=s.mode.dmDisplayOrientation; d.x=s.mode.dmPosition.x; d.y=s.mode.dmPosition.y;
 auto screens=monitors();
 if (screens.empty() || screens.size()>16) { error=ERROR_INVALID_MONITOR_HANDLE; return SaveDisplayResult::Error; }
 bool primaryMatches=false; d.monitorCount=static_cast<DWORD>(screens.size());
 for (size_t i=0;i<screens.size();++i) {
     if (screens[i].device.empty() || screens[i].device.size()>=32) { error=ERROR_INVALID_DATA; return SaveDisplayResult::Error; }
     std::memcpy(d.monitors[i],screens[i].device.c_str(),(screens[i].device.size()+1)*sizeof(wchar_t));
     std::wstring identity; if(!identityProvider(screens[i].device,identity) || identity.empty() || identity.size()>=512) { error=ERROR_INVALID_MONITOR_HANDLE; return SaveDisplayResult::Error; }
     std::memcpy(d.identity[i],identity.c_str(),(identity.size()+1)*sizeof(wchar_t)); d.bounds[i]=screens[i].bounds;
     if (screens[i].primary && _wcsicmp(screens[i].device.c_str(),s.device.c_str())==0) primaryMatches=true;
 }
 if (!primaryMatches || !valid(d)) { error=ERROR_INVALID_DATA; return SaveDisplayResult::Error; }
 HANDLE file=CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
 if (file == INVALID_HANDLE_VALUE) { error=GetLastError(); return error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS ? SaveDisplayResult::AlreadyExists : SaveDisplayResult::Error; }
 DWORD written=0; bool ok=WriteFile(file,&d,sizeof(d),&written,nullptr) && written==sizeof(d) && FlushFileBuffers(file); error=ok ? ERROR_SUCCESS : GetLastError(); CloseHandle(file);
 if (!ok) { DeleteFileW(path.c_str()); return SaveDisplayResult::Error; } return SaveDisplayResult::Saved;
}
bool loadDisplayState(const std::wstring& path, SavedDisplayState& s, DWORD& error) {
 HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr); if(file==INVALID_HANDLE_VALUE){ error=GetLastError(); return false; }
 LARGE_INTEGER length{}; Data d{}; DWORD read=0; bool ok=GetFileSizeEx(file,&length) && length.QuadPart==sizeof(d) && ReadFile(file,&d,sizeof(d),&read,nullptr) && read==sizeof(d); CloseHandle(file);
 if(!ok || !valid(d)){error=ERROR_INVALID_DATA; return false;}
 for (DWORD i=0;i<d.monitorCount;++i) if (!d.monitors[i][0] || d.monitors[i][31] || !d.identity[i][0] || d.identity[i][511]) { error=ERROR_INVALID_DATA; return false; }
 s.device=d.device; s.mode={}; s.mode.dmSize=sizeof(s.mode); s.mode.dmPelsWidth=d.width; s.mode.dmPelsHeight=d.height; s.mode.dmDisplayFrequency=d.hz; s.mode.dmBitsPerPel=d.bits; s.mode.dmDisplayFlags=d.flags; s.mode.dmDisplayOrientation=d.orientation; s.mode.dmPosition.x=d.x; s.mode.dmPosition.y=d.y; error=ERROR_SUCCESS; return true;
}
SaveDisplayResult saveGamingTopology(const std::wstring& path, DWORD& error) {
 SavedDisplayState original; if(!loadDisplayState(path,original,error)) return SaveDisplayResult::Error;
 SavedDisplayState gaming; if(!currentPrimaryMode(gaming.mode,gaming.device) || _wcsicmp(gaming.device.c_str(),original.device.c_str())!=0) {error=ERROR_INVALID_MONITOR_HANDLE;return SaveDisplayResult::Error;}
 return saveDisplayState(path+L".gaming",gaming,error);
}
bool validateDisplayRestore(const std::wstring& path, DWORD& error) {
 SavedDisplayState saved; if(!loadDisplayState(path,saved,error)) return false;
 DEVMODEW current{}; std::wstring device; if(!currentPrimaryMode(current,device) || _wcsicmp(device.c_str(),saved.device.c_str()) != 0) { error=ERROR_INVALID_MONITOR_HANDLE; return false; }
  HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE){ error=GetLastError(); return false; }
 Data d{}; DWORD read=0; bool readOk=ReadFile(file,&d,sizeof(d),&read,nullptr) && read==sizeof(d); CloseHandle(file);
 // A missing post-change snapshot is possible after a crash. Retain the strict
 // original topology check in that case; never trust a malformed sidecar.
 Data expected=d; const auto gamingPath=path+L".gaming";
 DWORD attr=GetFileAttributesW(gamingPath.c_str());
 if(attr!=INVALID_FILE_ATTRIBUTES) {
  file=CreateFileW(gamingPath.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(file==INVALID_HANDLE_VALUE){error=GetLastError();return false;}
  LARGE_INTEGER length{}; DWORD n=0; bool ok=GetFileSizeEx(file,&length) && length.QuadPart==sizeof(expected) && ReadFile(file,&expected,sizeof(expected),&n,nullptr) && n==sizeof(expected); CloseHandle(file);
  if(!ok || !valid(expected) || expected.monitorCount!=d.monitorCount || _wcsicmp(expected.device,d.device)!=0){error=ERROR_INVALID_DATA;return false;}
  for(DWORD i=0;i<d.monitorCount;++i){bool matched=false;for(DWORD j=0;j<expected.monitorCount;++j) if(d.monitors[i][31]==0 && d.identity[i][511]==0 && expected.monitors[j][31]==0 && expected.identity[j][511]==0 && _wcsicmp(d.monitors[i],expected.monitors[j])==0 && _wcsicmp(d.identity[i],expected.identity[j])==0){matched=true;break;} if(!matched){error=ERROR_INVALID_DATA;return false;}}
 }
 auto screens=monitors(); if(!readOk || !valid(d) || screens.size()!=d.monitorCount){error=ERROR_INVALID_MONITOR_HANDLE; return false;}
 for(const auto& screen:screens) {
  bool found=false; std::wstring identity;
  if(!identityProvider(screen.device,identity) || identity.empty()) {error=ERROR_INVALID_MONITOR_HANDLE; return false;}
  for(DWORD i=0;i<expected.monitorCount;++i) if(expected.monitors[i][31]==0 && expected.identity[i][511]==0 && _wcsicmp(screen.device.c_str(),expected.monitors[i])==0 && _wcsicmp(identity.c_str(),expected.identity[i])==0) {
   // Primary dimensions are expected to differ during gaming; secondary geometry must remain unchanged.
   if(!screen.primary && !EqualRect(&screen.bounds,&expected.bounds[i])) {error=ERROR_INVALID_MONITOR_HANDLE; return false;}
   found=true; break;
  }
  if(!found){error=ERROR_INVALID_MONITOR_HANDLE; return false;}
 }
 error=ERROR_SUCCESS; return true;
}
bool restoreDisplayState(const std::wstring& path, LONG& result, DWORD& error) {
 if(!validateDisplayRestore(path,error)) return false;
 SavedDisplayState saved; if(!loadDisplayState(path,saved,error)) return false;
 const auto gamingPath=path+L".gaming";
 const DWORD attr=GetFileAttributesW(gamingPath.c_str());
 if(!restoreMode(saved.device,saved.mode,result)){error=ERROR_GEN_FAILURE; return false;}
 if(attr!=INVALID_FILE_ATTRIBUTES && !DeleteFileW(gamingPath.c_str())) {error=GetLastError(); return false;}
 // Keep the original until all auxiliary cleanup has succeeded.
 if(!DeleteFileW(path.c_str())){error=GetLastError(); return false;}
 error=ERROR_SUCCESS; return true;
}
}

