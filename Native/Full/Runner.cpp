#include "Runner.h"
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <thread>
namespace runner {
static bool readyWindow(const wchar_t* expectedName) {
 struct State { DWORD session; bool found; const wchar_t* expected; } state{}; state.expected=expectedName; ProcessIdToSessionId(GetCurrentProcessId(),&state.session);
 EnumWindows([](HWND window, LPARAM data)->BOOL { auto& s=*reinterpret_cast<State*>(data); if(!IsWindowVisible(window) || GetWindow(window,GW_OWNER))return TRUE;
 DWORD pid=0, session=0; GetWindowThreadProcessId(window,&pid); if(!pid || !ProcessIdToSessionId(pid,&session) || session!=s.session)return TRUE;
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid); if(!h)return TRUE; wchar_t path[32768]{}; DWORD size=32768; bool ok=QueryFullProcessImageNameW(h,0,path,&size)!=FALSE; CloseHandle(h);
 if(ok) { std::wstring name=path; auto n=name.find_last_of(L"\\/"); if(n!=std::wstring::npos)name=name.substr(n+1); if(_wcsicmp(name.c_str(),s.expected)==0) { DWORD_PTR ignored=0; if(SendMessageTimeoutW(window,WM_NULL,0,0,SMTO_ABORTIFHUNG,200,&ignored)) { s.found=true; return FALSE; } } } return TRUE;
 },reinterpret_cast<LPARAM>(&state)); return state.found;
}
static bool setGamePriority() {
 HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(snapshot==INVALID_HANDLE_VALUE)return false;
 DWORD own=0; ProcessIdToSessionId(GetCurrentProcessId(),&own); PROCESSENTRY32W pe{}; pe.dwSize=sizeof(pe); bool changed=false;
 for(BOOL ok=Process32FirstW(snapshot,&pe);ok;ok=Process32NextW(snapshot,&pe)) { DWORD session=0; if(_wcsicmp(pe.szExeFile,L"cs2.exe")!=0 || !ProcessIdToSessionId(pe.th32ProcessID,&session) || session!=own)continue;
 HANDLE proc=OpenProcess(PROCESS_SET_INFORMATION|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pe.th32ProcessID); if(proc){changed=SetPriorityClass(proc,ABOVE_NORMAL_PRIORITY_CLASS)!=FALSE && GetPriorityClass(proc)==ABOVE_NORMAL_PRIORITY_CLASS;CloseHandle(proc);} if(changed)break; }
 CloseHandle(snapshot); return changed;
}
Dependencies systemDependencies() { return {programs::running,programs::start,[](){return readyWindow(L"cs2.exe");},[](unsigned ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));},setGamePriority,[](const std::wstring& path){std::error_code e; return !path.empty() && std::filesystem::is_regular_file(path,e);},[](){return readyWindow(L"Discord.exe");}}; }
bool run(const std::vector<programs::App>& apps,const std::vector<std::wstring>& selected,const Callback& callback,const Options& options,const Dependencies& deps,const PrepareGame& prepareGame) {
 auto emit=[&](Status s,const std::wstring& id,const std::wstring& msg,unsigned long error=0){if(callback)callback({s,id,msg,error});};
 auto selectedId=[&](const std::wstring& id){return std::find(selected.begin(),selected.end(),id)!=selected.end();};
 auto find=[&](const std::wstring& id)->const programs::App* { auto it=std::find_if(apps.begin(),apps.end(),[&](const programs::App& a){return a.id==id;});return it==apps.end()?nullptr:&*it; };
 if(!deps.running || !deps.start || !deps.sleep || !deps.gameWindowReady){emit(Status::Error,L"Runner",L"Missing runtime dependency");return false;}
 const bool game=selectedId(L"CS2"); if(game && selectedId(L"Faceit") && !selectedId(L"AntiCheat")){emit(Status::Error,L"AntiCheat",L"FACEIT with CS2 requires Anti-Cheat");return false;}
 if(selectedId(L"AntiCheat")) { auto cs=find(L"CS2"), ac=find(L"AntiCheat"); if(cs && deps.running(*cs) && (!ac || !deps.running(*ac))) {emit(Status::Error,L"AntiCheat",L"CS2 is running and Anti-Cheat is not running; close CS2 before starting Anti-Cheat");return false;} }
 if(game && (!find(L"Steam") || !find(L"CS2") || !deps.fileExists || (!deps.running(*find(L"Steam")) && !deps.fileExists(find(L"Steam")->path)) || (!deps.running(*find(L"CS2")) && !deps.fileExists(find(L"CS2")->path)))){emit(Status::Error,L"CS2",L"Steam or CS2 is missing from inventory");return false;}
 auto waitFor=[&](const auto& probe,unsigned timeout){ unsigned elapsed=0, step=std::max(1u,options.pollMs); bool ready=probe(); while(!ready && elapsed<timeout){unsigned wait=std::min(step,timeout-elapsed);deps.sleep(wait);elapsed+=wait;ready=probe();} return ready; };
 bool failed=false; auto launch=[&](const programs::App& app)->bool {if(deps.running(app)){emit(Status::AlreadyRunning,app.id,L"Already running");return true;} unsigned long error=0; if(!deps.start(app,&error)){emit(Status::Error,app.id,L"Could not start",error);return false;} emit(Status::Started,app.id,L"Start requested"); if(app.id!=L"CS2" && app.id!=L"AntiCheat") { if(waitFor([&](){return deps.running(app);},options.appTimeoutMs))emit(Status::Success,app.id,L"Process detected"); else {emit(Status::Warning,app.id,L"Start requested, but process not confirmed");failed=true;} } return true;};
 // Programs are started before the game; Anti-Cheat verification gates CS2 only.
 for(const auto& id:selected) { if(id==L"CS2" || id==L"Steam")continue; auto app=find(id); if(!app){emit(Status::Error,id,L"Not found in inventory");failed=true;continue;} if(!launch(*app))failed=true; }
 if(game || selectedId(L"Steam")){ auto steam=find(L"Steam"); if(!steam || !launch(*steam)){emit(Status::Error,L"Steam",L"Steam unavailable");return false;} }
 if(game && selectedId(L"AntiCheat")) { auto ac=find(L"AntiCheat"); if(!ac){emit(Status::Error,L"AntiCheat",L"Anti-Cheat unavailable");return false;} emit(Status::Info,L"AntiCheat",L"Waiting for Anti-Cheat process"); if(!waitFor([&](){return deps.running(*ac);},options.acTimeoutMs)){emit(Status::Error,L"AntiCheat",L"Anti-Cheat process not detected; CS2 not started");return false;} emit(Status::Info,L"AntiCheat",L"Checking Anti-Cheat readiness"); if(!deps.confirmAntiCheatReady || !deps.confirmAntiCheatReady() || !deps.running(*ac)){emit(Status::Error,L"AntiCheat",L"Anti-Cheat readiness not confirmed; CS2 not started");return false;} emit(Status::Success,L"AntiCheat",L"Anti-Cheat readiness confirmed"); }
 if(game && options.waitForDiscordWindow && selectedId(L"Discord")) {
  if(!deps.discordWindowReady){emit(Status::Error,L"Discord",L"Discord window check unavailable; CS2 not started");return false;}
  emit(Status::Info,L"Discord",L"Waiting for Discord window");
  if(!waitFor(deps.discordWindowReady,options.discordTimeoutMs)){emit(Status::Error,L"Discord",L"Discord window not ready; CS2 not started");return false;}
  emit(Status::Success,L"Discord",L"Discord window ready");
 }
 if(game && prepareGame && !prepareGame(deps.running(*find(L"CS2")))) { emit(Status::Error,L"CS2",L"Game preparation failed; CS2 not started"); return false; }
 if(game) { auto cs=find(L"CS2"); if(!launch(*cs))return false; emit(Status::Info,L"CS2",L"Waiting for game window"); if(!waitFor(deps.gameWindowReady,options.gameTimeoutMs)){emit(Status::Error,L"CS2",L"Game window not ready before timeout");return false;} emit(Status::Success,L"CS2",L"Game window ready"); if(deps.setGamePriority && deps.setGamePriority())emit(Status::Success,L"CS2",L"Above normal priority set"); else { emit(Status::Warning,L"CS2",L"Could not confirm above normal priority"); failed=true; } }
 return !failed;
}
}
