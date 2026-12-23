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
 if(a.id==L"Valorant" && _wcsicmp(name.c_str(),L"VALORANT-Win64-Shipping.exe")==0)return true;
 if(a.id==L"Faceit" && _wcsicmp(name.c_str(),L"FACEIT-launcher.exe")==0)return true;
 if(a.id==L"ISLC" && _wcsicmp(name.c_str(),L"ISLC.exe")==0)return true;
 return false;
}
static void assignCandidate(std::vector<App>& apps, const fs::path& path) {
 for(auto& app:apps) if(app.id!=L"PUBG" && app.id!=L"Apex" && app.id!=L"COD" && app.id!=L"Overwatch" && app.id!=L"Siege" && matchExe(app,path.filename().wstring())) assign(app,path);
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
   if(!location.empty()) for(auto& app:apps) { if(app.id==L"PUBG"||app.id==L"Apex"||app.id==L"COD"||app.id==L"Overwatch"||app.id==L"Siege")continue; assign(app,fs::path(location)/app.process); if(app.id==L"Faceit")assign(app,fs::path(location)/L"FACEIT-launcher.exe"); if(app.id==L"ISLC")assign(app,fs::path(location)/L"ISLC.exe"); if(app.id==L"CS2")assign(app,fs::path(location)/L"game/bin/win64/cs2.exe"); }
 } RegCloseKey(key);
}
std::wstring steamInstalledGame(const std::wstring& library,const std::wstring& id,const std::wstring& executable) {
 if(id.empty()||id.find_first_not_of(L"0123456789")!=std::wstring::npos)return {};
 fs::path rel(executable);if(rel.is_absolute()||executable.find(L"..")!=std::wstring::npos)return {};
 std::wifstream in(fs::path(library)/(L"steamapps/appmanifest_"+id+L".acf"));std::wstring line;std::wregex pat(L"\"installdir\"\\s*\"([^\"]+)\"");
 while(std::getline(in,line)){std::wsmatch m;if(std::regex_search(line,m,pat)){fs::path dir=m[1].str();if(dir.is_absolute()||dir.has_parent_path()||dir==L"."||dir==L"..")return {};fs::path path=fs::path(library)/L"steamapps/common"/dir/rel;std::error_code e;return fs::is_regular_file(path,e)?path.wstring():std::wstring{};}}
 return {};
}
static void scanSteam(std::vector<App>& apps) {
 if(apps[1].path.empty())return; fs::path root=fs::path(apps[1].path).parent_path(); std::vector<fs::path> libs{root};
 for(auto config:{root/L"steamapps/libraryfolders.vdf",root/L"config/libraryfolders.vdf"}) {
  std::wifstream in(config); std::wstring line; std::wregex pat(L"\\\"path\\\"\\s*\\\"([^\\\"]+)\\\"");
  while(std::getline(in,line)) {std::wsmatch m; if(std::regex_search(line,m,pat)) { auto v=m[1].str(); for(size_t p=0;(p=v.find(L"\\\\",p))!=std::wstring::npos;)v.replace(p,2,L"\\"); libs.emplace_back(v); }}
 }
 for(auto& lib:libs) {
  struct SteamGame {size_t index; const wchar_t* id; const wchar_t* exe;};
  const SteamGame games[]={{11,L"578080",L"TslGame/Binaries/Win64/TslGame.exe"},{12,L"1172470",L"r5apex.exe"},{13,L"1938090",L"cod.exe"},{14,L"2357570",L"Overwatch.exe"},{14,L"2357570",L"_retail_/Overwatch.exe"},{16,L"359550",L"RainbowSix.exe"}};
  for(const auto& game:games){auto found=steamInstalledGame(lib.wstring(),game.id,game.exe);if(!found.empty())assign(apps[game.index],found);}
  assign(apps[0],lib/L"steamapps/common/Counter-Strike Global Offensive/game/bin/win64/cs2.exe");
  std::wifstream in(lib/L"steamapps/appmanifest_730.acf"); std::wstring line; std::wregex pat(L"\\\"installdir\\\"\\s*\\\"([^\\\"]+)\\\""); while(std::getline(in,line)){std::wsmatch m;if(std::regex_search(line,m,pat))assign(apps[0],lib/L"steamapps/common"/m[1].str()/L"game/bin/win64/cs2.exe");}
 }
}

std::vector<App> catalog() {
 std::vector<App> a={{L"CS2",L"Counter-Strike 2",L"",L"cs2.exe"},{L"Steam",L"Steam",L"",L"steam.exe"},{L"Faceit",L"FACEIT",L"",L"FACEIT.exe"},{L"AntiCheat",L"FACEIT Anti-Cheat",L"",L"faceitclient.exe"},{L"Discord",L"Discord",L"",L"Discord.exe"},{L"Dorion",L"Dorion",L"",L"Dorion.exe"},{L"Vesktop",L"Vesktop",L"",L"Vesktop.exe"},{L"TS3",L"TeamSpeak 3",L"",L"ts3client_win64.exe"},{L"TS6",L"TeamSpeak 6",L"",L"TeamSpeak.exe"},{L"DMT",L"Dual Monitor Tools",L"",L"DMT.exe"},{L"ISLC",L"Intelligent Standby List Cleaner",L"",L"Intelligent standby list cleaner ISLC.exe"},{L"PUBG",L"PUBG: Battlegrounds",L"",L"TslGame.exe"},{L"Apex",L"Apex Legends",L"",L"r5apex.exe"},{L"COD",L"Call of Duty",L"",L"cod.exe"},{L"Overwatch",L"Overwatch 2",L"",L"Overwatch.exe"},{L"Valorant",L"VALORANT",L"",L"VALORANT.exe"},{L"Siege",L"Rainbow Six Siege X",L"",L"RainbowSix.exe"},{L"CrossFire",L"CrossFire",L"",L"crossfire.exe"},{L"Riot",L"Riot Client",L"",L"RiotClientServices.exe"},{L"Ubisoft",L"Ubisoft Connect",L"",L"UbisoftConnect.exe"}};
 return a;
}
static std::wstring registeredUbisoftSiegeExecutable(){
  // Connect's registration for product 635 distinguishes its standalone edition.
  constexpr const wchar_t* ubisoftKeys[]={
   LR"(Software\Ubisoft\Launcher\Installs\635)",
   LR"(Software\WOW6432Node\Ubisoft\Launcher\Installs\635)",
   LR"(Software\Microsoft\Windows\CurrentVersion\Uninstall\Uplay Install 635)",
   LR"(Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Uplay Install 635)"
  };
 for(auto key:ubisoftKeys){
  fs::path directory=reg(HKEY_LOCAL_MACHINE,key,L"InstallDir");
  if(directory.empty())directory=reg(HKEY_LOCAL_MACHINE,key,L"InstallLocation");
  if(!directory.is_absolute())continue;
  auto executable=directory/L"RainbowSix.exe";
  std::error_code error;
  if(fs::is_regular_file(executable,error))return executable.wstring();
 }
 return {};
}
std::vector<App> detect() {
 auto a=catalog();
 auto local=env(L"LOCALAPPDATA"), pf=env(L"ProgramFiles"), pf86=env(L"ProgramFiles(x86)");
 for(auto h:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}) for(auto k:{L"Software\\Valve\\Steam",L"Software\\WOW6432Node\\Valve\\Steam"}) { auto s=reg(h,k,L"SteamPath"); if(s.empty())s=reg(h,k,L"InstallPath"); if(!s.empty())assign(a[1],fs::path(s)/L"steam.exe"); }
 assign(a[1],fs::path(pf86)/L"Steam/steam.exe"); if(!a[1].path.empty())assign(a[0],fs::path(a[1].path).parent_path()/L"steamapps/common/Counter-Strike Global Offensive/game/bin/win64/cs2.exe");
 assign(a[19],fs::path(pf86)/L"Ubisoft/Ubisoft Game Launcher/UbisoftConnect.exe");
 assign(a[18],fs::path(L"C:/Riot Games/Riot Client/RiotClientServices.exe"));
 assign(a[15],fs::path(L"C:/Riot Games/VALORANT/live/VALORANT.exe"));
 assign(a[17],fs::path(pf86)/L"Z8Games/CrossFire/crossfire.exe");
 assign(a[2],fs::path(local)/L"FACEIT/FACEIT-launcher.exe"); assign(a[3],fs::path(pf)/L"FACEIT AC/faceitclient.exe");
 for(auto &x:a) { if(x.id==L"PUBG"||x.id==L"Apex"||x.id==L"COD"||x.id==L"Overwatch"||x.id==L"Siege")continue; for(auto root:{local,pf,pf86}) { if(root.empty())continue; assign(x,fs::path(root)/x.name/x.process); assign(x,fs::path(root)/L"Programs"/x.name/x.process); } }
 assign(a[6],fs::path(local)/L"Programs/vesktop/Vesktop.exe"); assign(a[7],fs::path(pf)/L"TeamSpeak 3 Client/ts3client_win64.exe"); assign(a[8],fs::path(local)/L"Programs/TeamSpeak/TeamSpeak.exe"); assign(a[9],fs::path(pf86)/L"Dual Monitor Tools/DMT.exe");
 for(auto folder:{L"Discord",L"FACEIT"}) { std::error_code e; fs::path p=fs::path(local)/folder; fs::file_time_type newest{}; fs::path found; for(fs::directory_iterator it(p,e),end; !e && it!=end; it.increment(e)) { auto name=it->path().filename().wstring(); if(name.rfind(L"app-",0)!=0)continue; auto exe=it->path()/(std::wstring(folder)+L".exe"); if(fs::is_regular_file(exe,e)) { auto t=fs::last_write_time(exe,e); if(found.empty() || t>newest){found=exe; newest=t;} } e.clear(); } if(!found.empty()) assign(a[wcscmp(folder,L"Discord")==0?4:2],found); }
 assign(a[4],fs::path(local)/L"Discord/Update.exe");
 for(auto h:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}) for(auto view:{KEY_WOW64_32KEY,KEY_WOW64_64KEY})scanUninstall(a,h,view);
 scanSteam(a);
 auto& siege=a[16];
 if(siege.path.empty()){
  auto registered=registeredUbisoftSiegeExecutable();
  if(!registered.empty())assign(siege,registered);
 }
 for(auto folder:{L"Tom Clancy's Rainbow Six Siege",L"Tom Clancy's Rainbow Six Siege X"})
  if(!pf86.empty())assign(siege,fs::path(pf86)/L"Ubisoft/Ubisoft Game Launcher/games"/folder/siege.process);
 HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 if(a[10].path.empty()) scanIslcTasks(a[10]);
 for(auto id:{CSIDL_DESKTOPDIRECTORY,CSIDL_COMMON_DESKTOPDIRECTORY,CSIDL_PROGRAMS,CSIDL_COMMON_PROGRAMS}) { wchar_t path[MAX_PATH]{}; if(SUCCEEDED(SHGetFolderPathW(nullptr,id,nullptr,SHGFP_TYPE_CURRENT,path)))scanLinks(a,path); }
 if(SUCCEEDED(com))CoUninitialize();
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(h!=INVALID_HANDLE_VALUE){PROCESSENTRY32W pe{}; pe.dwSize=sizeof(pe); DWORD current=0; ProcessIdToSessionId(GetCurrentProcessId(),&current); for(BOOL ok=Process32FirstW(h,&pe);ok;ok=Process32NextW(h,&pe)){DWORD session=0; if(!ProcessIdToSessionId(pe.th32ProcessID,&session)||session!=current)continue; for(auto& app:a){if(!app.path.empty()||app.id==L"PUBG"||app.id==L"Apex"||app.id==L"COD"||app.id==L"Overwatch"||app.id==L"Siege"||!matchExe(app,pe.szExeFile))continue; HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pe.th32ProcessID); if(process){wchar_t file[32768];DWORD n=32768;if(QueryFullProcessImageNameW(process,0,file,&n))assign(app,file);CloseHandle(process);}}} CloseHandle(h);}
 return a;
}
bool running(const App& app) { HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(h==INVALID_HANDLE_VALUE)return false; PROCESSENTRY32W p{}; p.dwSize=sizeof(p); bool found=false; DWORD own=0; ProcessIdToSessionId(GetCurrentProcessId(),&own); for(BOOL ok=Process32FirstW(h,&p);ok;ok=Process32NextW(h,&p)) { DWORD session=0; if(matchExe(app,p.szExeFile) && ProcessIdToSessionId(p.th32ProcessID,&session) && session==own){found=true;break;} } CloseHandle(h); return found; }
static bool steamSiege(const App& app){
 if(app.id!=L"Siege"||app.path.empty())return false;
 fs::path file(app.path),dir=file.parent_path(),common=dir.parent_path(),steamapps=common.parent_path();
 if(_wcsicmp(common.filename().c_str(),L"common")||_wcsicmp(steamapps.filename().c_str(),L"steamapps"))return false;
 std::wifstream in(steamapps/L"appmanifest_359550.acf");std::wstring line;std::wregex pat(L"\"installdir\"\\s*\"([^\"]+)\"");
 while(std::getline(in,line)){std::wsmatch m;if(std::regex_search(line,m,pat))return _wcsicmp(m[1].str().c_str(),dir.filename().c_str())==0;}
 return false;
}
std::vector<std::wstring> dependencyIds(const App& app){if(app.id==L"Siege" && steamSiege(app))return {L"Steam",L"Ubisoft"};auto one=dependencyId(app);return one.empty()?std::vector<std::wstring>{}:std::vector<std::wstring>{one};}
std::wstring dependencyId(const App& app){if(app.id==L"CS2"||app.id==L"PUBG"||app.id==L"Apex"||app.id==L"COD"||app.id==L"Overwatch")return L"Steam";if(app.id==L"Valorant")return L"Riot";if(app.id==L"Siege")return L"Ubisoft";return {};}
bool isGame(const App& app){return app.id==L"CS2"||app.id==L"PUBG"||app.id==L"Apex"||app.id==L"COD"||app.id==L"Overwatch"||app.id==L"Valorant"||app.id==L"Siege"||app.id==L"CrossFire";}
LaunchSpec launchSpec(const App& app){
 return launchSpec(app,app.id==L"Siege"?registeredUbisoftSiegeExecutable():std::wstring{});
}
LaunchSpec launchSpec(const App& app,const std::wstring& registeredUbisoftSiegeExecutable) { std::wstring target=app.path;if(app.id==L"CS2")target=L"steam://run/730";else if(app.id==L"PUBG")target=L"steam://run/578080";else if(app.id==L"Apex")target=L"steam://run/1172470";else if(app.id==L"COD")target=L"steam://run/1938090";else if(app.id==L"Overwatch")target=L"steam://run/2357570"; if(app.id==L"Valorant"){target.clear();if(!app.path.empty()){fs::path candidate=fs::path(app.path).parent_path().parent_path().parent_path()/L"Riot Client/RiotClientServices.exe";std::error_code e;if(fs::is_regular_file(candidate,e))target=candidate.wstring();}}if(app.id==L"Siege"){
 if(steamSiege(app))target=L"steam://run/359550";
 else {
  std::error_code error;
  target.clear();
  if(!app.path.empty() && !registeredUbisoftSiegeExecutable.empty() &&
     fs::equivalent(app.path,registeredUbisoftSiegeExecutable,error) && !error)target=L"uplay://launch/635/0";
 }
}if(app.id==L"CrossFire"){target.clear();if(!app.path.empty()){fs::path candidate=fs::path(app.path).parent_path()/L"CF_G4box.exe";std::error_code e;if(fs::is_regular_file(candidate,e))target=candidate.wstring();}} LaunchSpec spec{target,L"",app.id==L"DMT"?SW_HIDE:SW_SHOWNORMAL,L""}; if(app.id!=L"CS2" && !app.path.empty()) spec.workingDirectory=fs::path(app.path).parent_path().wstring(); if(app.id==L"Valorant" && !spec.target.empty())spec.arguments=L"--launch-product=valorant --launch-patchline=live"; if(app.id==L"Discord" && _wcsicmp(fs::path(app.path).filename().c_str(),L"Update.exe")==0) spec.arguments=L"--processStart Discord.exe"; return spec; }
// A detected game is not necessarily startable: launcher paths and edition-specific targets can be unavailable.
bool launchSupported(const App& app){if(app.path.empty())return false;std::error_code e;if(!fs::is_regular_file(app.path,e))return false;return !launchSpec(app).target.empty();}
bool start(const App& app,unsigned long* error) { if(running(app)){if(error)*error=0;return true;} auto spec=launchSpec(app); if(spec.target.empty()){if(error)*error=ERROR_FILE_NOT_FOUND;return false;} SHELLEXECUTEINFOW x{}; x.cbSize=sizeof(x); x.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_FLAG_NO_UI; x.lpFile=spec.target.c_str(); x.lpParameters=spec.arguments.empty()?nullptr:spec.arguments.c_str(); x.lpDirectory=spec.workingDirectory.empty()?nullptr:spec.workingDirectory.c_str(); x.nShow=spec.show; BOOL ok=ShellExecuteExW(&x); if(error)*error=ok?0:GetLastError(); if(x.hProcess)CloseHandle(x.hProcess); return ok!=FALSE; }
}
