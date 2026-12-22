#include "Programs.h"
#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <regex>
#include <shlobj.h>
#include <objbase.h>
#include <taskschd.h>
namespace fs = std::filesystem;
namespace programs {
static std::wstring env(const wchar_t* name) { DWORD n=GetEnvironmentVariableW(name,nullptr,0); if(!n)return {}; std::wstring s(n,L'\0'); GetEnvironmentVariableW(name,s.data(),n); s.resize(n-1); return s; }
static std::wstring reg(HKEY root,const wchar_t* key,const wchar_t* value) { DWORD bytes=0,type=0; if(RegGetValueW(root,key,value,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ,&type,nullptr,&bytes)!=ERROR_SUCCESS)return {}; std::wstring s(bytes/sizeof(wchar_t),L'\0'); if(RegGetValueW(root,key,value,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ,&type,s.data(),&bytes)!=ERROR_SUCCESS)return {}; s.resize(wcslen(s.c_str())); return s; }
static bool isTeamSpeak6(const fs::path& p) {
 DWORD ignored=0; DWORD bytes=GetFileVersionInfoSizeW(p.c_str(),&ignored); if(!bytes)return false;
 std::vector<BYTE> data(bytes); if(!GetFileVersionInfoW(p.c_str(),0,bytes,data.data()))return false;
 VS_FIXEDFILEINFO* info=nullptr; UINT size=0; if(!VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&info),&size) || size<sizeof(*info) || info->dwSignature!=0xFEEF04BD)return false;
 return HIWORD(info->dwProductVersionMS)==6;
}
static void assign(App& a,const fs::path& p) { std::error_code e; if(a.path.empty() && fs::is_regular_file(p,e) && (a.id!=L"TS6" || isTeamSpeak6(p))) a.path=p.wstring(); }

static bool matchExe(const App& a,const std::wstring& name) {
 if (_wcsicmp(a.process.c_str(),name.c_str())==0) return true;
 if(a.id==L"Faceit" && _wcsicmp(name.c_str(),L"FACEIT-launcher.exe")==0)return true;
 if(a.id==L"ISLC" && _wcsicmp(name.c_str(),L"ISLC.exe")==0)return true;
 return false;
}
static void assignCandidate(std::vector<App>& apps, const fs::path& path) {
 for(auto& app:apps) if(matchExe(app,path.filename().wstring())) assign(app,path);
}
// Read-only Task Scheduler inventory: do not run, edit or disable any task.
static void scanIslcTasks(ITaskFolder* folder, App& app, unsigned depth) {
 if (!folder || depth > 16 || !app.path.empty()) return;
 IRegisteredTaskCollection* tasks=nullptr;
 if(SUCCEEDED(folder->GetTasks(TASK_ENUM_HIDDEN,&tasks)) && tasks) {
  LONG count=0; tasks->get_Count(&count);
  for(LONG i=1;i<=count && app.path.empty();++i) {
   VARIANT index{}; index.vt=VT_I4; index.lVal=i; IRegisteredTask* task=nullptr;
   if(FAILED(tasks->get_Item(index,&task)) || !task)continue;
   BSTR name=nullptr; task->get_Name(&name);
   bool match=name && (!_wcsnicmp(name,L"ISLC",4) || !_wcsnicmp(name,L"Intelligent Standby",19));
   SysFreeString(name);
   ITaskDefinition* definition=nullptr; IActionCollection* actions=nullptr;
   if(match && SUCCEEDED(task->get_Definition(&definition)) && definition && SUCCEEDED(definition->get_Actions(&actions)) && actions) {
    LONG number=0; actions->get_Count(&number);
    for(LONG j=1;j<=number && app.path.empty();++j) {
     IAction* action=nullptr;
     if(FAILED(actions->get_Item(j,&action)) || !action)continue;
     TASK_ACTION_TYPE type{}; IExecAction* exec=nullptr;
     if(SUCCEEDED(action->get_Type(&type)) && type==TASK_ACTION_EXEC && SUCCEEDED(action->QueryInterface(IID_PPV_ARGS(&exec))) && exec) {
      BSTR value=nullptr; if(SUCCEEDED(exec->get_Path(&value)) && value) {
       std::wstring path(value,SysStringLen(value));
       auto first=path.find_first_not_of(L" \t\""), last=path.find_last_not_of(L" \t\"");
       if(first!=std::wstring::npos) {
        path=path.substr(first,last-first+1); wchar_t expanded[32768]{};
        DWORD n=ExpandEnvironmentStringsW(path.c_str(),expanded,32768);
        if(n && n<=32768) { fs::path candidate(expanded); if(candidate.is_absolute() && matchExe(app,candidate.filename().wstring()))assign(app,candidate); }
       }
       SysFreeString(value);
      }
      exec->Release();
     }
     action->Release();
    }
   }
   if(actions)actions->Release(); if(definition)definition->Release(); task->Release();
  }
  tasks->Release();
 }
 ITaskFolderCollection* folders=nullptr;
 if(app.path.empty() && SUCCEEDED(folder->GetFolders(0,&folders)) && folders) {
  LONG count=0; folders->get_Count(&count);
  for(LONG i=1;i<=count && app.path.empty();++i) { VARIANT index{}; index.vt=VT_I4; index.lVal=i; ITaskFolder* child=nullptr;
   if(SUCCEEDED(folders->get_Item(index,&child)) && child) { scanIslcTasks(child,app,depth+1); child->Release(); }
  }
  folders->Release();
 }
}
static void scanIslcTasks(App& app) {
 ITaskService* service=nullptr;
 if(FAILED(CoCreateInstance(CLSID_TaskScheduler,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&service))) || !service)return;
 VARIANT empty{}; VariantInit(&empty);
 if(SUCCEEDED(service->Connect(empty,empty,empty,empty))) { ITaskFolder* root=nullptr; BSTR path=SysAllocString(L"\\");
  if(path && SUCCEEDED(service->GetFolder(path,&root)) && root) { scanIslcTasks(root,app,0); root->Release(); } SysFreeString(path);
 }
 service->Release();
}
static void scanLinks(std::vector<App>& apps, const fs::path& base) {
 std::error_code e; fs::recursive_directory_iterator it(base,fs::directory_options::skip_permission_denied,e),end;
 for(;!e && it!=end;it.increment(e)) {
   if(_wcsicmp(it->path().extension().c_str(),L".lnk")!=0)continue;
   IShellLinkW* link=nullptr;
   if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_IShellLinkW,reinterpret_cast<void**>(&link))))continue;
   IPersistFile* persist=nullptr;
   if(SUCCEEDED(link->QueryInterface(IID_IPersistFile,reinterpret_cast<void**>(&persist)))) {
     if(SUCCEEDED(persist->Load(it->path().c_str(),STGM_READ))) { wchar_t target[32768]{}; WIN32_FIND_DATAW data{}; if(SUCCEEDED(link->GetPath(target,32768,&data,SLGP_RAWPATH)) && *target) assignCandidate(apps,target); }
     persist->Release();
   } link->Release();
 }
}
static void scanUninstall(std::vector<App>& apps,HKEY root,REGSAM view) {
 HKEY key{}; if(RegOpenKeyExW(root,L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall",0,KEY_READ|view,&key)!=ERROR_SUCCESS)return;
 for(DWORD i=0;;++i) { wchar_t name[512]; DWORD n=512; LONG rc=RegEnumKeyExW(key,i,name,&n,nullptr,nullptr,nullptr,nullptr); if(rc==ERROR_NO_MORE_ITEMS)break; if(rc!=ERROR_SUCCESS)continue;
   HKEY sub{}; if(RegOpenKeyExW(key,name,0,KEY_READ|view,&sub)!=ERROR_SUCCESS)continue;
   auto value=[&](const wchar_t* v) { wchar_t b[32768]{}; DWORD size=sizeof(b),type=0; if(RegQueryValueExW(sub,v,nullptr,&type,reinterpret_cast<BYTE*>(b),&size)!=ERROR_SUCCESS || (type!=REG_SZ && type!=REG_EXPAND_SZ))return std::wstring(); wchar_t expanded[32768]{}; ExpandEnvironmentStringsW(b,expanded,32768); return std::wstring(expanded); };
   auto location=value(L"InstallLocation"), icon=value(L"DisplayIcon"); RegCloseKey(sub);
   if(!icon.empty()) { if(icon.front()==L'"') { auto q=icon.find(L'"',1); if(q!=std::wstring::npos)icon=icon.substr(1,q-1); } else { auto comma=icon.find(L','); if(comma!=std::wstring::npos)icon.resize(comma); } assignCandidate(apps,icon); }
   if(!location.empty()) for(auto& app:apps) { assign(app,fs::path(location)/app.process); if(app.id==L"Faceit")assign(app,fs::path(location)/L"FACEIT-launcher.exe"); if(app.id==L"ISLC")assign(app,fs::path(location)/L"ISLC.exe"); if(app.id==L"CS2")assign(app,fs::path(location)/L"game/bin/win64/cs2.exe"); }
 } RegCloseKey(key);
}
static void scanSteam(std::vector<App>& apps) {
 if(apps[1].path.empty())return; fs::path root=fs::path(apps[1].path).parent_path(); std::vector<fs::path> libs{root};
 for(auto config:{root/L"steamapps/libraryfolders.vdf",root/L"config/libraryfolders.vdf"}) {
  std::wifstream in(config); std::wstring line; std::wregex pat(L"\\\"path\\\"\\s*\\\"([^\\\"]+)\\\"");
  while(std::getline(in,line)) {std::wsmatch m; if(std::regex_search(line,m,pat)) { auto v=m[1].str(); for(size_t p=0;(p=v.find(L"\\\\",p))!=std::wstring::npos;)v.replace(p,2,L"\\"); libs.emplace_back(v); }}
 }
 for(auto& lib:libs) {
  assign(apps[0],lib/L"steamapps/common/Counter-Strike Global Offensive/game/bin/win64/cs2.exe");
  std::wifstream in(lib/L"steamapps/appmanifest_730.acf"); std::wstring line; std::wregex pat(L"\\\"installdir\\\"\\s*\\\"([^\\\"]+)\\\""); while(std::getline(in,line)){std::wsmatch m;if(std::regex_search(line,m,pat))assign(apps[0],lib/L"steamapps/common"/m[1].str()/L"game/bin/win64/cs2.exe");}
 }
}

std::vector<App> catalog() {
 std::vector<App> a={{L"CS2",L"Counter-Strike 2",L"",L"cs2.exe"},{L"Steam",L"Steam",L"",L"steam.exe"},{L"Faceit",L"FACEIT",L"",L"FACEIT.exe"},{L"AntiCheat",L"FACEIT Anti-Cheat",L"",L"faceitclient.exe"},{L"Discord",L"Discord",L"",L"Discord.exe"},{L"Dorion",L"Dorion",L"",L"Dorion.exe"},{L"Vesktop",L"Vesktop",L"",L"Vesktop.exe"},{L"TS3",L"TeamSpeak 3",L"",L"ts3client_win64.exe"},{L"TS6",L"TeamSpeak 6",L"",L"TeamSpeak.exe"},{L"DMT",L"Dual Monitor Tools",L"",L"DMT.exe"},{L"ISLC",L"Intelligent Standby List Cleaner",L"",L"Intelligent standby list cleaner ISLC.exe"}};
 return a;
}
std::vector<App> detect() {
 auto a=catalog();
 auto local=env(L"LOCALAPPDATA"), pf=env(L"ProgramFiles"), pf86=env(L"ProgramFiles(x86)");
 for(auto h:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}) for(auto k:{L"Software\\Valve\\Steam",L"Software\\WOW6432Node\\Valve\\Steam"}) { auto s=reg(h,k,L"SteamPath"); if(s.empty())s=reg(h,k,L"InstallPath"); if(!s.empty())assign(a[1],fs::path(s)/L"steam.exe"); }
 assign(a[1],fs::path(pf86)/L"Steam/steam.exe"); if(!a[1].path.empty())assign(a[0],fs::path(a[1].path).parent_path()/L"steamapps/common/Counter-Strike Global Offensive/game/bin/win64/cs2.exe");
 assign(a[2],fs::path(local)/L"FACEIT/FACEIT-launcher.exe"); assign(a[3],fs::path(pf)/L"FACEIT AC/faceitclient.exe");
 for(auto &x:a) { for(auto root:{local,pf,pf86}) { if(root.empty())continue; assign(x,fs::path(root)/x.name/x.process); assign(x,fs::path(root)/L"Programs"/x.name/x.process); } }
 assign(a[6],fs::path(local)/L"Programs/vesktop/Vesktop.exe"); assign(a[7],fs::path(pf)/L"TeamSpeak 3 Client/ts3client_win64.exe"); assign(a[8],fs::path(local)/L"Programs/TeamSpeak/TeamSpeak.exe"); assign(a[9],fs::path(pf86)/L"Dual Monitor Tools/DMT.exe");
 for(auto folder:{L"Discord",L"FACEIT"}) { std::error_code e; fs::path p=fs::path(local)/folder; fs::file_time_type newest{}; fs::path found; for(fs::directory_iterator it(p,e),end; !e && it!=end; it.increment(e)) { auto name=it->path().filename().wstring(); if(name.rfind(L"app-",0)!=0)continue; auto exe=it->path()/(std::wstring(folder)+L".exe"); if(fs::is_regular_file(exe,e)) { auto t=fs::last_write_time(exe,e); if(found.empty() || t>newest){found=exe; newest=t;} } e.clear(); } if(!found.empty()) assign(a[wcscmp(folder,L"Discord")==0?4:2],found); }
 assign(a[4],fs::path(local)/L"Discord/Update.exe");
 for(auto h:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}) for(auto view:{KEY_WOW64_32KEY,KEY_WOW64_64KEY})scanUninstall(a,h,view);
 scanSteam(a);
 HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 if(a[10].path.empty()) scanIslcTasks(a[10]);
 for(auto id:{CSIDL_DESKTOPDIRECTORY,CSIDL_COMMON_DESKTOPDIRECTORY,CSIDL_PROGRAMS,CSIDL_COMMON_PROGRAMS}) { wchar_t path[MAX_PATH]{}; if(SUCCEEDED(SHGetFolderPathW(nullptr,id,nullptr,SHGFP_TYPE_CURRENT,path)))scanLinks(a,path); }
 if(SUCCEEDED(com))CoUninitialize();
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(h!=INVALID_HANDLE_VALUE){PROCESSENTRY32W pe{}; pe.dwSize=sizeof(pe); DWORD current=0; ProcessIdToSessionId(GetCurrentProcessId(),&current); for(BOOL ok=Process32FirstW(h,&pe);ok;ok=Process32NextW(h,&pe)){DWORD session=0; if(!ProcessIdToSessionId(pe.th32ProcessID,&session)||session!=current)continue; for(auto& app:a){if(!app.path.empty()||!matchExe(app,pe.szExeFile))continue; HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pe.th32ProcessID); if(process){wchar_t file[32768];DWORD n=32768;if(QueryFullProcessImageNameW(process,0,file,&n))assign(app,file);CloseHandle(process);}}} CloseHandle(h);}
 return a;
}
bool running(const App& app) { HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(h==INVALID_HANDLE_VALUE)return false; PROCESSENTRY32W p{}; p.dwSize=sizeof(p); bool found=false; DWORD own=0; ProcessIdToSessionId(GetCurrentProcessId(),&own); for(BOOL ok=Process32FirstW(h,&p);ok;ok=Process32NextW(h,&p)) { DWORD session=0; if(matchExe(app,p.szExeFile) && ProcessIdToSessionId(p.th32ProcessID,&session) && session==own){found=true;break;} } CloseHandle(h); return found; }
LaunchSpec launchSpec(const App& app) { LaunchSpec spec{app.id==L"CS2"?L"steam://run/730":app.path,L"",app.id==L"DMT"?SW_HIDE:SW_SHOWNORMAL,L""}; if(app.id!=L"CS2" && !app.path.empty()) spec.workingDirectory=fs::path(app.path).parent_path().wstring(); if(app.id==L"Discord" && _wcsicmp(fs::path(app.path).filename().c_str(),L"Update.exe")==0) spec.arguments=L"--processStart Discord.exe"; return spec; }
bool start(const App& app,unsigned long* error) { if(running(app)){if(error)*error=0;return true;} auto spec=launchSpec(app); if(spec.target.empty()){if(error)*error=ERROR_FILE_NOT_FOUND;return false;} SHELLEXECUTEINFOW x{}; x.cbSize=sizeof(x); x.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_FLAG_NO_UI; x.lpFile=spec.target.c_str(); x.lpParameters=spec.arguments.empty()?nullptr:spec.arguments.c_str(); x.lpDirectory=spec.workingDirectory.empty()?nullptr:spec.workingDirectory.c_str(); x.nShow=spec.show; BOOL ok=ShellExecuteExW(&x); if(error)*error=ok?0:GetLastError(); if(x.hProcess)CloseHandle(x.hProcess); return ok!=FALSE; }
}
