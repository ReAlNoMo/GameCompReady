#include "Diagnostics.h"
#include <windows.h>
#include <winternl.h>
#include <wbemidl.h>
#include <oleauto.h>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <regex>
namespace diagnostics {
static std::wstring quote(const std::wstring& text) { std::wostringstream o; o<<L'"'; for(wchar_t c:text) { switch(c){case L'"':o<<L"\\\"";break;case L'\\':o<<L"\\\\";break;case L'\n':o<<L"\\n";break;case L'\r':o<<L"\\r";break;case L'\t':o<<L"\\t";break;default:if(c<32)o<<L"\\u"<<std::hex<<std::setw(4)<<std::setfill(L'0')<<static_cast<int>(c)<<std::dec;else o<<c;} } o<<L'"';return o.str(); }
static std::wstring safeId(const std::wstring& v) { std::wstring s; for(auto c:v)if((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'_'||c==L'-'||c==L'.')s+=c; return s.substr(0,80); }
static std::wstring safeCode(const std::wstring& v) { std::wstring s; for(auto c:v){if((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'_'||c==L'-'||c==L'.')s+=c;else if(c==L' '&&!s.empty()&&s.back()!=L'_')s+=L'_'; if(s.size()>=120)break;}return s; }
static std::wstring allowedComponent(const std::wstring& s) {static const wchar_t* const allowed[]={L"Runner",L"CS2",L"Steam",L"Faceit",L"AntiCheat",L"Discord",L"Dorion",L"Vesktop",L"TS3",L"TS6",L"DMT",L"ISLC",L"PUBG",L"Apex",L"COD",L"Overwatch",L"Valorant",L"Siege",L"CrossFire",L"Riot",L"Ubisoft",L"Display",L"Launcher",L"Other"};for(auto x:allowed)if(s==x)return s;return L"Other";}
static bool numberedDisplayCode(const std::wstring& s) { for(const wchar_t* prefix : {L"Display_guard_failure_",L"Display_lifecycle_failure_",L"Display_finalize_failure_"}) { std::wstring p(prefix); if(s.rfind(p,0)==0 && s.size()>p.size() && s.size()<=p.size()+3) { for(size_t n=p.size();n<s.size();++n) if(s[n]<L'0'||s[n]>L'9') return false; return true; } } return false; }
static bool acceptedCode(const std::wstring& value) {
 if(numberedDisplayCode(value))return true;
 static const wchar_t* const codes[]={
  L"Other", L"UserDataMissing", L"NoVideoConfig",
  L"AmbiguousSteamUsers", L"VideoConfigUnreadable", L"InvalidVideoConfig",
  L"Launcher_started", L"Launch_completed", L"Launch_failed",
  L"Display_preparation_started", L"Display_preparation_skipped", L"Display_preparation_succeeded",
  L"Display_preparation_failed", L"Display_restore_succeeded", L"Display_restore_failed",
  L"Display_guard_failure", L"Display_lifecycle_failure", L"Display_finalize_failure",
  L"Missing_runtime_dependency", L"FACEIT_with_CS2_requires_Anti-Cheat", L"Steam_or_CS2_is_missing_from_inventory",
  L"Already_running", L"Could_not_start", L"Start_requested",
  L"Process_detected", L"Start_requested_but_process_not_confirmed", L"Not_found_in_inventory",
  L"Steam_unavailable", L"Anti-Cheat_unavailable", L"Waiting_for_Anti-Cheat_process",
  L"Anti-Cheat_process_not_detected_CS2_not_started", L"Anti-Cheat_process_detected", L"Checking_Anti-Cheat_readiness",
  L"Anti-Cheat_readiness_confirmed", L"Anti-Cheat_readiness_not_confirmed_CS2_not_started", L"CS2_is_running_and_Anti-Cheat_is_not_running_close_CS2_before_starting_Anti-Cheat",
  L"Game_preparation_failed_CS2_not_started", L"Waiting_for_game_window", L"Game_window_not_ready_before_timeout",
  L"Game_window_ready", L"Above_normal_priority_set", L"Could_not_confirm_above_normal_priority",
  L"High_priority_set", L"Could_not_confirm_high_priority", L"High_priority_verified_after_launch",
  L"High_priority_restored_after_launch", L"Could_not_schedule_high_priority_checks",
  L"High_priority_restored_after_returning_to_the_game", L"High_priority_verified_after_returning_to_the_game",
  L"Update_failed", L"Only_one_game_can_be_selected_per_profile", L"Game_is_not_installed_or_its_executable_is_unavailable",
  L"Required_launcher_is_not_installed_or_unavailable", L"Required_launcher_process_not_detected_game_not_started", L"Game_preparation_failed_game_not_started",
  L"Could_not_start_game", L"Game_process_detected", L"Game_process_not_detected_before_timeout",
  L"Discord_window_check_unavailable_CS2_not_started", L"Waiting_for_Discord_window", L"Discord_window_not_ready_CS2_not_started",
  L"Discord_window_ready",
 };
 for(const auto* code:codes)if(value==code)return true;
 return false;
}
static std::wstring allowedCode(const std::wstring& value){
 auto normalized=safeCode(value);
 return acceptedCode(normalized)?normalized:L"Other";
}
static std::wstring utcNow(){SYSTEMTIME t{};GetSystemTime(&t);wchar_t out[32]{};swprintf(out,32,L"%04u-%02u-%02uT%02u:%02u:%02uZ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);return out;}
bool appendEvent(const std::wstring& filename,const Event& event,unsigned long* error) {
 auto line=L"{\"utc\":\""+utcNow()+L"\",\"component\":\""+allowedComponent(event.component)+L"\",\"code\":\""+allowedCode(event.code)+L"\",\"systemError\":"+std::to_wstring(event.systemError)+L"}\n";
 std::string bytes(line.begin(),line.end());
 HANDLE f=CreateFileW(filename.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE){if(error)*error=GetLastError();return false;}
 OVERLAPPED lock{};if(!LockFileEx(f,LOCKFILE_EXCLUSIVE_LOCK,0,MAXDWORD,MAXDWORD,&lock)){if(error)*error=GetLastError();CloseHandle(f);return false;}
 LARGE_INTEGER length{},start{};bool ok=GetFileSizeEx(f,&length)!=FALSE;
 if(ok && (length.QuadPart<0 || length.QuadPart+static_cast<LONGLONG>(bytes.size())>262144)) {ok=SetFilePointerEx(f,start,nullptr,FILE_BEGIN)&&SetEndOfFile(f);length.QuadPart=0;}
 if(ok)ok=SetFilePointerEx(f,length,nullptr,FILE_BEGIN)!=FALSE;
 DWORD written=0;if(ok)ok=WriteFile(f,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&written==bytes.size()&&FlushFileBuffers(f);
 DWORD e=ok?ERROR_SUCCESS:GetLastError();UnlockFileEx(f,0,MAXDWORD,MAXDWORD,&lock);CloseHandle(f);if(error)*error=e;return ok;
}
std::vector<Event> readPersistentEvents(const std::wstring& filename) {
 std::vector<Event> result; HANDLE f=CreateFileW(filename.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE)return result;
 OVERLAPPED lock{};if(!LockFileEx(f,0,0,MAXDWORD,MAXDWORD,&lock)){CloseHandle(f);return result;}
 LARGE_INTEGER length{};if(!GetFileSizeEx(f,&length)||length.QuadPart<0||length.QuadPart>262144){UnlockFileEx(f,0,MAXDWORD,MAXDWORD,&lock);CloseHandle(f);return result;}
 std::string data(static_cast<size_t>(length.QuadPart),'\0');DWORD read=0;bool ok=data.empty()|| (ReadFile(f,data.data(),static_cast<DWORD>(data.size()),&read,nullptr)&&read==data.size());UnlockFileEx(f,0,MAXDWORD,MAXDWORD,&lock);CloseHandle(f);if(!ok)return result;
 const std::regex pattern(R"rx(^\{"utc":"([0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z)","component":"([A-Za-z0-9]+)","code":"([A-Za-z0-9_-]+)","systemError":([0-9]{1,10})\}$)rx");
 std::istringstream input(data);std::string line;while(std::getline(input,line)){std::smatch m;if(!std::regex_match(line,m,pattern))continue;try{unsigned long long e=std::stoull(m[4].str());if(e>MAXDWORD)continue;auto wide=[](const std::string& s){return std::wstring(s.begin(),s.end());};auto component=wide(m[2].str()),code=wide(m[3].str());if(allowedComponent(component)!=component || !acceptedCode(code))continue;result.push_back({component,code,static_cast<unsigned long>(e),wide(m[1].str())});}catch(...) {}}
 return result;
}
static std::wstring environment(const wchar_t* name) { DWORD n=GetEnvironmentVariableW(name,nullptr,0);if(!n)return {};std::wstring value(n,L'\0');if(!GetEnvironmentVariableW(name,value.data(),n))return {};value.resize(wcslen(value.c_str()));return value; }
static bool under(const std::wstring& path,const std::wstring& root) { return !root.empty() && path.size()>root.size() && _wcsnicmp(path.c_str(),root.c_str(),root.size())==0 && (path[root.size()]==L'\\'||path[root.size()]==L'/'); }
static std::wstring category(const std::wstring& path) { if(path.empty())return L"unknown";if(under(path,environment(L"LOCALAPPDATA")))return L"local_app_data";if(under(path,environment(L"APPDATA")))return L"roaming_app_data";if(under(path,environment(L"ProgramFiles"))||under(path,environment(L"ProgramFiles(x86)")))return L"program_files";if(under(path,environment(L"USERPROFILE")))return L"user_profile";if(path.rfind(L"\\\\",0)==0)return L"network";return L"other"; }
static std::wstring version(const std::wstring& path) {DWORD unused=0;DWORD size=GetFileVersionInfoSizeW(path.c_str(),&unused);if(!size)return L"unavailable";std::vector<BYTE> bytes(size);if(!GetFileVersionInfoW(path.c_str(),0,size,bytes.data()))return L"unavailable";VS_FIXEDFILEINFO* info=nullptr;UINT length=0;if(!VerQueryValueW(bytes.data(),L"\\",reinterpret_cast<void**>(&info),&length)||length<sizeof(*info)||info->dwSignature!=0xfeef04bd)return L"unavailable";return std::to_wstring(HIWORD(info->dwFileVersionMS))+L"."+std::to_wstring(LOWORD(info->dwFileVersionMS))+L"."+std::to_wstring(HIWORD(info->dwFileVersionLS))+L"."+std::to_wstring(LOWORD(info->dwFileVersionLS)); }
static std::wstring winVersion(){ typedef LONG (WINAPI* Fn)(PRTL_OSVERSIONINFOW); Fn fn=nullptr; auto proc=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion"); static_assert(sizeof(fn)==sizeof(proc)); std::memcpy(&fn,&proc,sizeof(fn)); RTL_OSVERSIONINFOW v{};v.dwOSVersionInfoSize=sizeof(v); if(!fn||fn(&v)!=0)return L"unknown";return std::to_wstring(v.dwMajorVersion)+L"."+std::to_wstring(v.dwMinorVersion)+L"."+std::to_wstring(v.dwBuildNumber); }
static std::wstring registryText(HKEY key,const wchar_t* path,const wchar_t* name) {wchar_t b[1024]{};DWORD bytes=sizeof(b);if(RegGetValueW(key,path,name,RRF_RT_REG_SZ,nullptr,b,&bytes)!=ERROR_SUCCESS)return L"unavailable";return b;}
static int registryDword(const wchar_t* path,const wchar_t* name){DWORD v=0,bytes=sizeof(v);if(RegGetValueW(HKEY_LOCAL_MACHINE,path,name,RRF_RT_REG_DWORD,nullptr,&v,&bytes)!=ERROR_SUCCESS)return -1;return static_cast<int>(v);}
static int secureBoot(){DWORD v=0,bytes=sizeof(v);if(RegGetValueW(HKEY_LOCAL_MACHINE,L"SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State",L"UEFISecureBootEnabled",RRF_RT_REG_DWORD,nullptr,&v,&bytes)!=ERROR_SUCCESS)return -1;return v?1:0;}
static std::wstring serviceStatus(){SC_HANDLE manager=OpenSCManagerW(nullptr,nullptr,SC_MANAGER_CONNECT);if(!manager)return L"unavailable";SC_HANDLE svc=OpenServiceW(manager,L"FACEITService",SERVICE_QUERY_STATUS);if(!svc){CloseServiceHandle(manager);return L"unavailable";}SERVICE_STATUS_PROCESS s{};DWORD n=0;bool ok=QueryServiceStatusEx(svc,SC_STATUS_PROCESS_INFO,reinterpret_cast<BYTE*>(&s),sizeof(s),&n)!=FALSE;CloseServiceHandle(svc);CloseServiceHandle(manager);return !ok?L"unavailable":s.dwCurrentState==SERVICE_RUNNING?L"running":L"not running";}
// Called only for an explicitly requested export. Fail closed to unknown.
static int hvciRunning(){
 HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);bool uninit=SUCCEEDED(init);if(FAILED(init)&&init!=RPC_E_CHANGED_MODE)return -1;
 HRESULT security=CoInitializeSecurity(nullptr,-1,nullptr,nullptr,RPC_C_AUTHN_LEVEL_DEFAULT,RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE,nullptr);
 if(FAILED(security)&&security!=RPC_E_TOO_LATE){if(uninit)CoUninitialize();return -1;}
 IWbemLocator* locator=nullptr;IWbemServices* services=nullptr;IEnumWbemClassObject* enumerator=nullptr;IWbemClassObject* object=nullptr;int result=-1;
 HRESULT hr=CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_IWbemLocator,reinterpret_cast<void**>(&locator));
 BSTR ns=SysAllocString(L"ROOT\\Microsoft\\Windows\\DeviceGuard");
 if(SUCCEEDED(hr)&&ns)hr=locator->ConnectServer(ns,nullptr,nullptr,nullptr,0,nullptr,nullptr,&services);else if(!ns)hr=E_OUTOFMEMORY;SysFreeString(ns);
 if(SUCCEEDED(hr))hr=CoSetProxyBlanket(services,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE);
 BSTR language=SysAllocString(L"WQL"),query=SysAllocString(L"SELECT SecurityServicesRunning FROM Win32_DeviceGuard");
 if(SUCCEEDED(hr)&&language&&query)hr=services->ExecQuery(language,query,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&enumerator);else if(!language||!query)hr=E_OUTOFMEMORY;SysFreeString(language);SysFreeString(query);
 ULONG count=0;if(SUCCEEDED(hr))hr=enumerator->Next(2000,1,&object,&count);
 if(SUCCEEDED(hr)&&count==1&&object){VARIANT value;VariantInit(&value);hr=object->Get(L"SecurityServicesRunning",0,&value,nullptr,nullptr);if(SUCCEEDED(hr)&&(value.vt==(VT_ARRAY|VT_I4)||value.vt==(VT_ARRAY|VT_UI4))&&value.parray&&SafeArrayGetDim(value.parray)==1){LONG lo=0,hi=-1;if(SUCCEEDED(SafeArrayGetLBound(value.parray,1,&lo))&&SUCCEEDED(SafeArrayGetUBound(value.parray,1,&hi))){result=0;for(LONG i=lo;i<=hi;i++){LONG item=0;if(FAILED(SafeArrayGetElement(value.parray,&i,&item))){result=-1;break;}if(item==2)result=1;}}}VariantClear(&value);}
 if(object)object->Release();if(enumerator)enumerator->Release();if(services)services->Release();if(locator)locator->Release();if(uninit)CoUninitialize();return result;
}
bool exportJson(const std::wstring& filename,const Context& c,unsigned long* error){
 int hvci=hvciRunning();
 SYSTEMTIME t{};GetSystemTime(&t);MEMORYSTATUSEX mem{};mem.dwLength=sizeof(mem);GlobalMemoryStatusEx(&mem);SYSTEM_INFO info{};GetNativeSystemInfo(&info);
 std::wostringstream o;o<<L"{\n  \"schema\": 1,\n  \"capturedUtc\": \""<<t.wYear<<L'-'<<std::setfill(L'0')<<std::setw(2)<<t.wMonth<<L'-'<<std::setw(2)<<t.wDay<<L'T'<<std::setw(2)<<t.wHour<<L':'<<std::setw(2)<<t.wMinute<<L':'<<std::setw(2)<<t.wSecond<<L"Z\",\n";
 o<<L"  \"launcherVersion\": "<<quote(safeId(c.launcherVersion))<<L",\n  \"windowsVersion\": "<<quote(winVersion())<<L",\n  \"cpu\": "<<quote(registryText(HKEY_LOCAL_MACHINE,L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString"))<<L",\n  \"logicalProcessors\": "<<info.dwNumberOfProcessors<<L",\n  \"memoryMiB\": "<<(mem.ullTotalPhys/(1024*1024))<<L",\n  \"secureBoot\": "<<secureBoot()<<L",\n  \"hvciConfigured\": "<<registryDword(L"SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",L"Enabled")<<L",\n  \"hvciRunning\": "<<(hvci==1?L"true":hvci==0?L"false":L"null")<<L",\n  \"windowsBuildRevision\": "<<registryDword(L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",L"UBR")<<L",\n  \"faceitService\": "<<quote(serviceStatus())<<L",\n";
 o<<L"  \"cs2Mode\": {\"width\":"<<c.gameWidth<<L",\"height\":"<<c.gameHeight<<L",\"hertz\":"<<c.gameHz<<L"},\n  \"restoreSnapshotPresent\": "<<(!c.restoreSnapshotKnown?L"null":c.hasRestoreSnapshot?L"true":L"false")<<L",\n  \"displays\": [";
 DISPLAY_DEVICEW d{};d.cb=sizeof(d);bool first=true;for(DWORD i=0;EnumDisplayDevicesW(nullptr,i,&d,0);++i){if(!(d.StateFlags&DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)){d={};d.cb=sizeof(d);continue;}DEVMODEW mode{};mode.dmSize=sizeof(mode);bool ok=EnumDisplaySettingsW(d.DeviceName,ENUM_CURRENT_SETTINGS,&mode)!=FALSE;if(!first)o<<L',';first=false;o<<L"{\"adapter\":"<<quote(d.DeviceString)<<L",\"primary\":"<<((d.StateFlags&DISPLAY_DEVICE_PRIMARY_DEVICE)?L"true":L"false")<<L",\"modeAvailable\":"<<(ok?L"true":L"false")<<L",\"width\":"<<mode.dmPelsWidth<<L",\"height\":"<<mode.dmPelsHeight<<L",\"hertz\":"<<mode.dmDisplayFrequency<<L",\"orientation\":"<<(ok ? std::to_wstring(mode.dmDisplayOrientation) : L"null")<<L",\"bitsPerPixel\":"<<(ok ? std::to_wstring(mode.dmBitsPerPel) : L"null")<<L",\"x\":"<<mode.dmPosition.x<<L",\"y\":"<<mode.dmPosition.y<<L'}';d={};d.cb=sizeof(d);}o<<L"],\n  \"graphics\": ["; first=true; DISPLAY_DEVICEW gpu{};gpu.cb=sizeof(gpu); for(DWORD i=0;EnumDisplayDevicesW(nullptr,i,&gpu,0);++i){ if(gpu.StateFlags&DISPLAY_DEVICE_MIRRORING_DRIVER){gpu={};gpu.cb=sizeof(gpu);continue;} std::wstring key=gpu.DeviceKey, prefix=L"\\Registry\\Machine\\"; std::wstring version=L"unavailable", date=L"unavailable"; if(key.size()>prefix.size() && _wcsnicmp(key.c_str(),prefix.c_str(),prefix.size())==0){auto path=key.substr(prefix.size());version=registryText(HKEY_LOCAL_MACHINE,path.c_str(),L"DriverVersion");date=registryText(HKEY_LOCAL_MACHINE,path.c_str(),L"DriverDate");} if(!first)o<<L',';first=false;o<<L"{\"name\":"<<quote(gpu.DeviceString)<<L",\"driverVersion\":"<<quote(version)<<L",\"driverDate\":"<<quote(date)<<L'}';gpu={};gpu.cb=sizeof(gpu);}o<<L"],\n  \"programs\": [";
 first=true;for(const auto&a:c.apps){if(!first)o<<L',';first=false;DWORD attrs=a.path.empty()?INVALID_FILE_ATTRIBUTES:GetFileAttributesW(a.path.c_str());DWORD fileError=attrs==INVALID_FILE_ATTRIBUTES&&!a.path.empty()?GetLastError():0;bool regular=attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY);o<<L"{\"id\":"<<quote(safeId(a.id))<<L",\"detected\":"<<(!a.path.empty()?L"true":L"false")<<L",\"fileAvailable\":"<<(regular?L"true":L"false")<<L",\"fileError\":"<<fileError<<L",\"pathCategory\":"<<quote(category(a.path))<<L",\"fileVersion\":"<<quote(regular?version(a.path):L"unavailable")<<L",\"running\":"<<(programs::running(a)?L"true":L"false")<<L",\"selected\":"<<(std::find(c.selected.begin(),c.selected.end(),a.id)!=c.selected.end()?L"true":L"false")<<L'}';}o<<L"],\n  \"events\": [";first=true;for(const auto&e:c.events){if(!first)o<<L',';first=false;o<<L"{\"component\":"<<quote(allowedComponent(e.component))<<L",\"code\":"<<quote(allowedCode(e.code))<<L",\"systemError\":"<<e.systemError<<L'}';}o<<L"]\n}\n";
 auto data=o.str();
 if(!c.persistentLogPath.empty()) {auto history=readPersistentEvents(c.persistentLogPath);if(data.size()>=2 && data.substr(data.size()-2)==L"}\n")data.resize(data.size()-2);data+=L",\n  \"persistentEvents\": [";bool firstEvent=true;for(const auto& e:history){if(!firstEvent)data+=L",";firstEvent=false;data+=L"{\"utc\":"+quote(e.utc)+L",\"component\":"+quote(e.component)+L",\"code\":"+quote(e.code)+L",\"systemError\":"+std::to_wstring(e.systemError)+L"}";}data+=L"]\n}\n";}
 int len=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,data.data(),static_cast<int>(data.size()),nullptr,0,nullptr,nullptr);if(!len){if(error)*error=GetLastError();return false;}std::string utf8(len,'\0');if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,data.data(),static_cast<int>(data.size()),utf8.data(),len,nullptr,nullptr)){if(error)*error=GetLastError();return false;}
 HANDLE file=CreateFileW(filename.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);if(file==INVALID_HANDLE_VALUE){if(error)*error=GetLastError();return false;}DWORD written=0;BOOL ok=WriteFile(file,utf8.data(),static_cast<DWORD>(utf8.size()),&written,nullptr);DWORD err=ok&&written==utf8.size()?0:ok?ERROR_WRITE_FAULT:GetLastError();CloseHandle(file);if(err){DeleteFileW(filename.c_str());if(error)*error=err;return false;}if(error)*error=0;return true;
}
}
