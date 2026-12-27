#include "Runner.h"
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <memory>
#include <thread>
namespace runner {
using ProcessHandle=std::unique_ptr<void,decltype(&CloseHandle)>;

static DWORD readyWindowProcess(const wchar_t* expectedName, ProcessHandle* confirmed=nullptr) {
 struct State { DWORD session, pid; const wchar_t* expected; ProcessHandle* confirmed; };
 State state{0,0,expectedName,confirmed};
 if(!ProcessIdToSessionId(GetCurrentProcessId(),&state.session))return 0;
 EnumWindows([](HWND window, LPARAM data)->BOOL { auto& s=*reinterpret_cast<State*>(data); if(!IsWindowVisible(window) || GetWindow(window,GW_OWNER))return TRUE;
 DWORD pid=0, session=0; GetWindowThreadProcessId(window,&pid); if(!pid || !ProcessIdToSessionId(pid,&session) || session!=s.session)return TRUE;
 ProcessHandle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid),CloseHandle};
 if(!process)return TRUE;
 wchar_t path[32768]{};
 DWORD size=static_cast<DWORD>(std::size(path));
 if(!QueryFullProcessImageNameW(process.get(),0,path,&size))return TRUE;
 if(_wcsicmp(std::filesystem::path(path).filename().c_str(),s.expected)!=0)return TRUE;
 DWORD_PTR ignored=0;
 if(!SendMessageTimeoutW(window,WM_NULL,0,0,SMTO_ABORTIFHUNG,200,&ignored))return TRUE;
 s.pid=pid;
 if(s.confirmed)*s.confirmed=std::move(process);
 return FALSE;
 },reinterpret_cast<LPARAM>(&state)); return state.pid;
}

struct GameLaunch {
 FILETIME requestedAt{};
 DWORD confirmedPid=0;
 // Retain a reference to the confirmed process until the priority update, preventing PID reuse.
 ProcessHandle confirmed{nullptr,CloseHandle};
 ProcessHandle priorityProcess{nullptr,CloseHandle};
 DWORD confirmationError=0;
};

static const wchar_t* gameExecutable(const programs::App& app) {
 return app.id==L"Valorant"?L"VALORANT-Win64-Shipping.exe":app.process.c_str();
}

static bool detectGameProcess(const programs::App& app, GameLaunch& launch) {
 launch.confirmedPid=0;
 launch.confirmed.reset();
 launch.confirmationError=0;
 DWORD ownSession=0;
 if(!ProcessIdToSessionId(GetCurrentProcessId(),&ownSession))return false;
 HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(snapshot==INVALID_HANDLE_VALUE)return false;
 PROCESSENTRY32W entry{};
 entry.dwSize=sizeof(entry);
 bool found=false;
 for(BOOL ok=Process32FirstW(snapshot,&entry);ok;ok=Process32NextW(snapshot,&entry)) {
  if(_wcsicmp(entry.szExeFile,gameExecutable(app))!=0)continue;
  DWORD session=0;
  if(!ProcessIdToSessionId(entry.th32ProcessID,&session) || session!=ownSession)continue;
  if(found) {
   launch.confirmedPid=0;
   launch.confirmed.reset();
   launch.confirmationError=0;
   break;
  }
  launch.confirmedPid=entry.th32ProcessID;
  launch.confirmed.reset(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,entry.th32ProcessID));
  if(!launch.confirmed)launch.confirmationError=GetLastError();
  found=true;
 }
 CloseHandle(snapshot);
 return found;
}

static bool matchesGameImage(const programs::App& app, const std::filesystem::path& image) {
 namespace fs=std::filesystem;
 if(_wcsicmp(image.filename().c_str(),gameExecutable(app))!=0)return false;
 if(app.path.empty())return true;
 fs::path expected=app.path;
 // VALORANT.exe starts the actual game under the same installation's ShooterGame directory.
 if(app.id==L"Valorant" && _wcsicmp(expected.filename().c_str(),L"VALORANT.exe")==0)
  expected=expected.parent_path()/L"ShooterGame/Binaries/Win64"/gameExecutable(app);
 std::error_code error;
 return fs::equivalent(image,expected,error);
}

static DWORD setGamePriority(const programs::App& app, GameLaunch& launch) {
 if(!programs::isGame(app) || !launch.confirmedPid)return ERROR_NOT_FOUND;
 if(!launch.confirmed)return launch.confirmationError?launch.confirmationError:ERROR_NOT_FOUND;
 ProcessHandle proc{OpenProcess(PROCESS_SET_INFORMATION|PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,launch.confirmedPid),CloseHandle};
 if(!proc)return GetLastError();
 DWORD ownSession=0, gameSession=0, error=ERROR_NOT_FOUND;
 wchar_t image[32768]{};
 DWORD length=static_cast<DWORD>(std::size(image));
 FILETIME created{}, exited{}, kernel{}, user{};
 if(ProcessIdToSessionId(GetCurrentProcessId(),&ownSession)
     && ProcessIdToSessionId(launch.confirmedPid,&gameSession) && gameSession==ownSession) {
  if(!GetProcessTimes(proc.get(),&created,&exited,&kernel,&user)
      || !QueryFullProcessImageNameW(proc.get(),0,image,&length))error=GetLastError();
  else if(CompareFileTime(&created,&launch.requestedAt)>=0 && matchesGameImage(app,image)) {
   if(!SetPriorityClass(proc.get(),HIGH_PRIORITY_CLASS))error=GetLastError();
   else {
    const DWORD priority=GetPriorityClass(proc.get());
    error=priority==HIGH_PRIORITY_CLASS?ERROR_SUCCESS:priority?ERROR_GEN_FAILURE:GetLastError();
    if(error==ERROR_SUCCESS)launch.priorityProcess=std::move(proc);
   }
  }
 }
 return error;
}

static PriorityCheck verifyGamePriority(HANDLE process) {
 if(!process)return {PriorityState::Failed,ERROR_INVALID_HANDLE};
 const auto wait=WaitForSingleObject(process,0);
 if(wait==WAIT_OBJECT_0)return {PriorityState::Exited};
 if(wait!=WAIT_TIMEOUT)return {PriorityState::Failed,GetLastError()};
 const DWORD priority=GetPriorityClass(process);
 if(priority==HIGH_PRIORITY_CLASS)return {PriorityState::High};
 // An external scheduler policy may have raised the priority. Do not lower it.
 if(priority==REALTIME_PRIORITY_CLASS)return {PriorityState::Failed,ERROR_INVALID_STATE};
 if(!priority)return {PriorityState::Failed,GetLastError()};
 if(!SetPriorityClass(process,HIGH_PRIORITY_CLASS))return {PriorityState::Failed,GetLastError()};
 const DWORD updated=GetPriorityClass(process);
 if(updated==HIGH_PRIORITY_CLASS)return {PriorityState::Restored};
 return {PriorityState::Failed,updated?ERROR_GEN_FAILURE:GetLastError()};
}

Dependencies systemDependencies() {
 auto launch=std::make_shared<GameLaunch>();
 Dependencies deps{
  programs::running,
  [launch](const programs::App& app,unsigned long* error) {
   if(programs::isGame(app)) {
    launch->confirmedPid=0;
    launch->confirmed.reset();
    launch->priorityProcess.reset();
    launch->confirmationError=0;
    GetSystemTimeAsFileTime(&launch->requestedAt);
   }
   return programs::start(app,error);
  },
  [launch]() {
   launch->confirmed.reset();
   launch->confirmedPid=readyWindowProcess(L"cs2.exe",&launch->confirmed);
   return launch->confirmedPid!=0;
  },
  [](unsigned ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));},
  [launch](const programs::App& app,unsigned long* error) {
   const DWORD result=setGamePriority(app,*launch);
   if(error)*error=result;
   return result==ERROR_SUCCESS;
  },
  [](const std::wstring& path){std::error_code e; return !path.empty() && std::filesystem::is_regular_file(path,e);},
  [](){return readyWindowProcess(L"Discord.exe")!=0;}
 };
 deps.gameProcessReady=[launch](const programs::App& app){return detectGameProcess(app,*launch);};
 deps.priorityTarget=[launch](){
  return GamePriorityTarget{
   [launch](){return verifyGamePriority(launch->priorityProcess.get());},
   [launch](){return WaitForSingleObject(launch->priorityProcess.get(),0)==WAIT_TIMEOUT;},
   GetProcessId(launch->priorityProcess.get())
  };
 };
 return deps;
}
bool run(const std::vector<programs::App>& apps,const std::vector<std::wstring>& selected,const Callback& callback,const Options& options,const Dependencies& deps,const PrepareGame& prepareGame) {
 auto cancelled=[&](){return deps.cancelled&&deps.cancelled();};
 auto emit=[&](Status s,const std::wstring& id,const std::wstring& msg,unsigned long error=0){
  if(callback&&!cancelled())callback({s,id,msg,error});
 };
 auto selectedId=[&](const std::wstring& id){return std::find(selected.begin(),selected.end(),id)!=selected.end();};
 auto find=[&](const std::wstring& id)->const programs::App* { auto it=std::find_if(apps.begin(),apps.end(),[&](const programs::App& a){return a.id==id;});return it==apps.end()?nullptr:&*it; };
 auto applyGamePriority=[&](const programs::App& app) {
  if(cancelled())return;
  unsigned long error=0;
  if(deps.setGamePriority && deps.setGamePriority(app,&error)){
   emit(Status::Success,app.id,L"High priority set");
   if(!cancelled()&&deps.priorityTarget&&deps.schedulePriorityChecks){
    auto target=deps.priorityTarget();
    if(!cancelled()&&target.verify)deps.schedulePriorityChecks(app.id,std::move(target));
   }
  }
  else emit(Status::Warning,app.id,L"Could not confirm high priority",error);
 };
 if(cancelled())return false;
 if(!deps.running || !deps.start || !deps.sleep || !deps.gameWindowReady){emit(Status::Error,L"Runner",L"Missing runtime dependency");return false;}
 size_t gameCount=0; for(const auto& id:selected){const auto* app=find(id);if(app&&programs::isGame(*app))++gameCount;} if(gameCount>1){emit(Status::Error,L"Runner",L"Only one game can be selected per profile");return false;}
 const bool game=selectedId(L"CS2"); if(game && selectedId(L"Faceit") && !selectedId(L"AntiCheat")){emit(Status::Error,L"AntiCheat",L"FACEIT with CS2 requires Anti-Cheat");return false;}
 if(selectedId(L"AntiCheat")) { auto cs=find(L"CS2"), ac=find(L"AntiCheat"); if(cs && deps.running(*cs) && (!ac || !deps.running(*ac))) {emit(Status::Error,L"AntiCheat",L"CS2 is running and Anti-Cheat is not running; close CS2 before starting Anti-Cheat");return false;} }
 if(game && (!find(L"Steam") || !find(L"CS2") || !deps.fileExists || (!deps.running(*find(L"Steam")) && !deps.fileExists(find(L"Steam")->path)) || (!deps.running(*find(L"CS2")) && !deps.fileExists(find(L"CS2")->path)))){emit(Status::Error,L"CS2",L"Steam or CS2 is missing from inventory");return false;}
 auto waitFor=[&](const auto& probe,unsigned timeout){
  unsigned elapsed=0;
  const unsigned step=std::max(1u,options.pollMs);
  while(!cancelled()){
   const bool ready=probe();
   if(cancelled())return false;
   if(ready||elapsed==timeout)return ready;
   const unsigned wait=std::min(step,timeout-elapsed);
   deps.sleep(wait);
   elapsed+=wait;
  }
  return false;
 };
 bool failed=false;
 auto launch=[&](const programs::App& app)->bool {
  if(cancelled())return false;
  if(deps.running(app)){
   emit(Status::AlreadyRunning,app.id,L"Already running");
   return !cancelled();
  }
  unsigned long error=0;
  if(cancelled())return false;
  if(!deps.start(app,&error)){
   emit(Status::Error,app.id,L"Could not start",error);
   return false;
  }
  emit(Status::Started,app.id,L"Start requested");
  if(app.id!=L"CS2"&&app.id!=L"AntiCheat"){
   if(waitFor([&](){return deps.running(app);},options.appTimeoutMs)){
    emit(Status::Success,app.id,L"Process detected");
   }else{
    emit(Status::Warning,app.id,L"Start requested, but process not confirmed");
    failed=true;
   }
  }
  return !cancelled();
 };
 auto launchSelected=[&](const std::wstring& id) {
  if(!selectedId(id))return;
  const auto* app=find(id);
  if(!app){emit(Status::Error,id,L"Not found in inventory");failed=true;return;}
  if(!launch(*app))failed=true;
 };

 // Prepare FACEIT, desktop tools and voice chat before starting game platforms.
 const std::vector<std::wstring> preparationOrder={L"Faceit",L"AntiCheat",L"DMT",L"ISLC",L"Discord",L"Dorion",L"Vesktop",L"TS3",L"TS6"};
 for(const auto& id:preparationOrder){
  if(cancelled())return false;
  launchSelected(id);
 }
 for(const auto& id:selected) {
  if(cancelled())return false;
  if(id==L"CS2" || id==L"Steam" || id==L"Riot" || id==L"Ubisoft" ||
     std::find(preparationOrder.begin(),preparationOrder.end(),id)!=preparationOrder.end())continue;
  const auto* app=find(id);
  if(!app || !programs::isGame(*app))launchSelected(id);
 }
 if(cancelled())return false;
 if(game || selectedId(L"Steam")){ auto steam=find(L"Steam"); if(!steam || !launch(*steam)){emit(Status::Error,L"Steam",L"Steam unavailable");return false;} }
 if(cancelled())return false;
 launchSelected(L"Riot");
 if(cancelled())return false;
 launchSelected(L"Ubisoft");
 auto antiCheatReady = [&]() {
  if(cancelled())return false;
  if(!selectedId(L"AntiCheat"))return true;
  const auto* ac=find(L"AntiCheat");
  if(!ac){emit(Status::Error,L"AntiCheat",L"Anti-Cheat unavailable");return false;}
  emit(Status::Info,L"AntiCheat",L"Waiting for Anti-Cheat process");
  if(!waitFor([&](){return deps.running(*ac);},options.acTimeoutMs)){
   emit(Status::Error,L"AntiCheat",L"Anti-Cheat process not detected; game not started");
   return false;
  }
  emit(Status::Info,L"AntiCheat",L"Checking Anti-Cheat readiness");
  if(cancelled())return false;
  if(!deps.confirmAntiCheatReady || !deps.confirmAntiCheatReady() || cancelled() || !deps.running(*ac)){
   emit(Status::Error,L"AntiCheat",L"Anti-Cheat readiness not confirmed; game not started");
   return false;
  }
  emit(Status::Success,L"AntiCheat",L"Anti-Cheat readiness confirmed");
  return !cancelled();
 };
 // Non-CS2 games use their own launchers and confirm a process instead of a window.
 for(const auto& id:selected) {
  if(cancelled())return false;
  const auto* app=find(id); if(!app || id==L"CS2" || !programs::isGame(*app))continue;
  bool alreadyRunning=deps.running(*app);
  if(!alreadyRunning && (!deps.fileExists || !deps.fileExists(app->path))){emit(Status::Error,id,L"Game is not installed or its executable is unavailable");failed=true;continue;}
  bool dependenciesReady=true;
  for(const auto& dependency:programs::dependencyIds(*app)){
   if(cancelled())return false;
   const auto* launcher=find(dependency);
   if(!launcher || (!deps.running(*launcher) && (!deps.fileExists || !deps.fileExists(launcher->path)))){emit(Status::Error,id,L"Required launcher is not installed or unavailable");dependenciesReady=false;break;}
   if(!deps.running(*launcher) && !launch(*launcher)){dependenciesReady=false;break;}
   if(!deps.running(*launcher)){emit(Status::Error,id,L"Required launcher process not detected; game not started");dependenciesReady=false;break;}
  }
  if(!dependenciesReady){failed=true;continue;}
  if(!antiCheatReady())return false;
  alreadyRunning=deps.running(*app);
  if(cancelled())return false;
  if(prepareGame && !prepareGame(alreadyRunning)){emit(Status::Error,id,L"Game preparation failed; game not started");failed=true;continue;}
  if(cancelled())return false;
  if(alreadyRunning){emit(Status::AlreadyRunning,id,L"Already running");continue;}
  unsigned long error=0;if(!deps.start(*app,&error)){emit(Status::Error,id,L"Could not start game",error);failed=true;continue;}
  emit(Status::Started,id,L"Start requested");
  auto processReady=[&](){return deps.gameProcessReady?deps.gameProcessReady(*app):deps.running(*app);};
  if(waitFor(processReady,options.gameTimeoutMs)){
   emit(Status::Success,id,L"Game process detected");
   applyGamePriority(*app);
  }
  else{emit(Status::Warning,id,L"Game process not detected before timeout");failed=true;}
 }
 if(cancelled())return false;
 if(game && options.waitForDiscordWindow && selectedId(L"Discord")) {
  if(!deps.discordWindowReady){emit(Status::Error,L"Discord",L"Discord window check unavailable; CS2 not started");return false;}
  emit(Status::Info,L"Discord",L"Waiting for Discord window");
  if(!waitFor(deps.discordWindowReady,options.discordTimeoutMs)){emit(Status::Error,L"Discord",L"Discord window not ready; CS2 not started");return false;}
  emit(Status::Success,L"Discord",L"Discord window ready");
 }
 if(game && !antiCheatReady())return false;
 if(game && prepareGame){
  const bool alreadyRunning=deps.running(*find(L"CS2"));
  if(cancelled())return false;
  if(!prepareGame(alreadyRunning)){
   emit(Status::Error,L"CS2",L"Game preparation failed; CS2 not started");
   return false;
  }
 }
 if(cancelled())return false;
 if(game) {
  const auto* cs=find(L"CS2");
  const bool alreadyRunning=deps.running(*cs);
  if(cancelled())return false;
  if(alreadyRunning)emit(Status::AlreadyRunning,cs->id,L"Already running");
  else {
   unsigned long error=0;
   if(!deps.start(*cs,&error)){emit(Status::Error,cs->id,L"Could not start",error);return false;}
   emit(Status::Started,cs->id,L"Start requested");
  }
  emit(Status::Info,cs->id,L"Waiting for game window");
  if(!waitFor(deps.gameWindowReady,options.gameTimeoutMs)){emit(Status::Error,cs->id,L"Game window not ready before timeout");return false;}
  emit(Status::Success,cs->id,L"Game window ready");
  if(!alreadyRunning)applyGamePriority(*cs);
 }
 return !cancelled()&&!failed;
}
}
