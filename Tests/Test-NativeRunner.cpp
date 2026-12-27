#include "Runner.h"
#include <algorithm>
#include <cassert>
int main(){using namespace runner; assert(Options{}.gameTimeoutMs==180000); std::vector<programs::App> apps={{L"CS2",L"",L"x",L""},{L"Steam",L"",L"x",L""},{L"AntiCheat",L"",L"x",L""},{L"Discord",L"",L"x",L""}}; int starts=0, sleeps=0, priority=0, warnings=0; bool ac=false, game=false, steam=false; Dependencies d{[&](const programs::App&a){if(a.id==L"AntiCheat")return ac;if(a.id==L"Steam")return steam;return false;},[&](const programs::App&a,unsigned long*){++starts;if(a.id==L"CS2")game=true;if(a.id==L"Steam")steam=true;return true;},[&](){return game;},[&](unsigned){++sleeps;if(sleeps==2)ac=true;},[&](const programs::App&a,unsigned long*){assert(a.id==L"CS2");++priority;return true;},[](const std::wstring&){return true;},[](){return true;}}; d.confirmAntiCheatReady=[](){return true;}; Options o{30,120,5,10}; auto cb=[&](const Event&e){if(e.status==Status::Warning)++warnings;}; assert(!run(apps,{L"CS2",L"AntiCheat",L"Discord"},cb,o,d)); assert(starts==4 && priority==1 && warnings==1); ac=false; steam=false; starts=0; game=false; d.sleep=[](unsigned){}; assert(!run(apps,{L"CS2",L"AntiCheat"},{},o,d)); assert(starts==2 && !game); starts=0; d.fileExists=[](const std::wstring&){return false;}; assert(!run(apps,{L"CS2"},{},o,d)); assert(starts==0);
 d.fileExists=[](const std::wstring&){return true;}; steam=true; ac=true; game=false; starts=0;
 int preparations=0; bool receivedRunning=true;
 auto prepare=[&](bool running){++preparations;receivedRunning=running;return false;};
 assert(!run(apps,{L"CS2",L"AntiCheat"},{},o,d,prepare)); assert(preparations==1 && !receivedRunning && starts==0 && !game);
 auto allow=[&](bool running){++preparations;receivedRunning=running;return true;};
 assert(run(apps,{L"CS2",L"AntiCheat"},{},o,d,allow)); assert(preparations==2 && !receivedRunning && game);
 game=false; steam=true; ac=true; starts=0; d.setGamePriority=[](const programs::App&,unsigned long*){return false;}; int beforeWarnings=warnings;
 assert(run(apps,{L"CS2",L"AntiCheat"},cb,o,d,allow)); assert(game && warnings==beforeWarnings+1);
 d.setGamePriority=[&](const programs::App&,unsigned long*){++priority;return true;};
 ac=false; steam=true; game=false; preparations=0;
 assert(!run(apps,{L"CS2",L"AntiCheat"},{},o,d,allow)); assert(preparations==0 && !game);

 ac=true;steam=true;game=false;starts=0;preparations=0;o.discordTimeoutMs=10;
 d.discordWindowReady=[](){return false;};assert(!run(apps,{L"CS2",L"Discord"},{},o,d,allow));assert(game);
 game=false;starts=0;preparations=0;o.waitForDiscordWindow=true;
 d.discordWindowReady=[](){return false;};assert(!run(apps,{L"CS2",L"Discord"},{},o,d,allow));assert(!game&&preparations==0);
 int polls=0;d.discordWindowReady=[&](){return ++polls>=3;};assert(!run(apps,{L"CS2",L"Discord"},{},o,d,allow));assert(game&&polls>=3);
 game=false;starts=0;preparations=0;bool discordReady=false;int readinessChecks=0;
 d.discordWindowReady=[&](){discordReady=true;return true;};
 d.confirmAntiCheatReady=[&](){assert(discordReady);++readinessChecks;return false;};
 assert(!run(apps,{L"CS2",L"Discord",L"AntiCheat"},{},o,d,allow));
 assert(readinessChecks==1&&!game&&!preparations);
 // Stale executable paths are harmless for processes that already run; AC remains mandatory.
 bool csRunning=true, steamRunning=true, acRunning=true; int launches=0;
 Dependencies existing{[&](const programs::App&a){return a.id==L"CS2"?csRunning:a.id==L"Steam"?steamRunning:a.id==L"AntiCheat"?acRunning:false;},[&](const programs::App&,unsigned long*){++launches;return true;},[](){return true;},[](unsigned){},[](const programs::App&,unsigned long*){assert(false);return false;},[](const std::wstring&){return false;},[](){return true;}};
 existing.confirmAntiCheatReady=[](){return true;}; Options fast{10,10,5,10}; bool preparedRunning=false;
 assert(run(apps,{L"CS2",L"AntiCheat"},{},fast,existing,[&](bool running){preparedRunning=running;return true;}));
 assert(preparedRunning && launches==0);
 acRunning=false;assert(!run(apps,{L"CS2",L"AntiCheat"},{},fast,existing));
 acRunning=true;steamRunning=false;launches=0;assert(!run(apps,{L"CS2"},{},fast,existing));assert(launches==0);
 steamRunning=true;csRunning=false;assert(!run(apps,{L"CS2"},{},fast,existing));assert(launches==0);
 // Every selected running app, including FACEIT and its Anti-Cheat, is skipped.
 std::vector<programs::App> all={{L"CS2",L"",L"x",L""},{L"Steam",L"",L"x",L""},{L"Faceit",L"",L"x",L""},{L"AntiCheat",L"",L"x",L""},{L"Discord",L"",L"x",L""},{L"Dorion",L"",L"x",L""},{L"Vesktop",L"",L"x",L""},{L"TS3",L"",L"x",L""},{L"TS6",L"",L"x",L""},{L"DMT",L"",L"x",L""},{L"ISLC",L"",L"x",L""}};
 std::vector<std::wstring> ids;for(const auto& a:all)ids.push_back(a.id);int duplicateStarts=0,already=0;
 Dependencies allRunning{[](const programs::App&){return true;},[&](const programs::App&,unsigned long*){++duplicateStarts;return true;},[](){return true;},[](unsigned){},[](const programs::App&,unsigned long*){return true;},[](const std::wstring&){return true;},[](){return true;}};
 allRunning.confirmAntiCheatReady=[](){return true;}; assert(run(all,ids,[&](const Event& e){if(e.status==Status::AlreadyRunning)++already;},fast,allRunning,[](bool running){return running;}));
 assert(duplicateStarts==0 && already==static_cast<int>(all.size()));
 // Profile selection and inventory order must not affect preparation order.
 const std::vector<std::wstring> expectedOrder={L"Faceit",L"AntiCheat",L"DMT",L"ISLC",L"Discord",L"Dorion",L"Vesktop",L"TS3",L"TS6",L"Steam",L"AC ready",L"Display",L"CS2"};
 std::vector<std::wstring> shuffled={L"CS2",L"TS6",L"ISLC",L"Discord",L"AntiCheat",L"Steam",L"Vesktop",L"Faceit",L"TS3",L"DMT",L"Dorion"};
 std::vector<std::wstring> steps, startedApps;
 Dependencies ordered=allRunning;
 ordered.running=[&](const programs::App& app){return std::find(startedApps.begin(),startedApps.end(),app.id)!=startedApps.end();};
 ordered.start=[&](const programs::App& app,unsigned long*){steps.push_back(app.id);startedApps.push_back(app.id);return true;};
 ordered.confirmAntiCheatReady=[&](){steps.push_back(L"AC ready");return true;};
 auto recordDisplay=[&](bool running){assert(!running);steps.push_back(L"Display");return true;};
 assert(run(all,shuffled,{},fast,ordered,recordDisplay));
 assert(steps==expectedOrder);
 steps.clear();startedApps.clear();
 std::reverse(all.begin(),all.end());
 shuffled.erase(std::find(shuffled.begin(),shuffled.end(),L"Steam"));
 std::reverse(shuffled.begin(),shuffled.end());
 assert(run(all,shuffled,{},fast,ordered,recordDisplay));
 assert(steps==expectedOrder);
 // A single positive readiness observation is retained instead of being polled twice.
 int gameSamples=0;Dependencies transient=allRunning;transient.gameWindowReady=[&](){return ++gameSamples==1;};
 assert(run(all,{L"CS2"},{},fast,transient));assert(gameSamples==1);
 int discordSamples=0;transient.gameWindowReady=[](){return true;};transient.discordWindowReady=[&](){return ++discordSamples==1;};
 Options discordOptions=fast;discordOptions.waitForDiscordWindow=true;
 assert(run(all,{L"CS2",L"Discord"},{},discordOptions,transient));assert(discordSamples==1);
 int acSamples=0;transient.running=[&](const programs::App& a){if(a.id==L"AntiCheat")return ++acSamples>=2;return a.id!=L"CS2";};
 assert(run(all,{L"CS2",L"AntiCheat"},{},fast,transient));assert(acSamples>=2);
 int appSamples=0;transient.running=[&](const programs::App& a){if(a.id==L"Dorion")return ++appSamples==2;return true;};transient.start=[](const programs::App&,unsigned long*){return true;};
 assert(run(all,{L"Dorion"},{},fast,transient));assert(appSamples==2);
 transient=allRunning; transient.confirmAntiCheatReady=[](){return false;}; int deniedStarts=0; transient.start=[&](const programs::App&,unsigned long*){++deniedStarts;return true;}; assert(!run(all,{L"CS2",L"AntiCheat"},{},fast,transient)); assert(deniedStarts==0); int waited=0;transient=allRunning;transient.gameWindowReady=[](){return false;};transient.sleep=[&](unsigned ms){waited+=static_cast<int>(ms);};
 assert(!run(all,{L"CS2"},{},fast,transient));assert(waited==10);
 // Non-CS2 games start only after their required launchers, without CS2 preparation.
 {std::vector<programs::App> multi={{L"PUBG",L"PUBG",L"game",L"TslGame.exe"},{L"Steam",L"Steam",L"steam",L"steam.exe"},{L"Valorant",L"VALORANT",L"valorant",L"VALORANT.exe"},{L"Riot",L"Riot",L"riot",L"RiotClientServices.exe"}};
  std::vector<std::wstring> order;std::vector<std::wstring> running;int preparationsOther=0, prioritiesOther=0;
  Dependencies other{[&](const programs::App&a){return std::find(running.begin(),running.end(),a.id)!=running.end();},[&](const programs::App&a,unsigned long*){order.push_back(a.id);running.push_back(a.id);return true;},[](){return false;},[](unsigned){},[&](const programs::App&a,unsigned long*){assert(programs::isGame(a));++prioritiesOther;return true;},[](const std::wstring&p){return !p.empty();},[](){return true;}};
  assert(!run(multi,{L"PUBG",L"Valorant"},{},fast,other,[&](bool){++preparationsOther;return true;}));assert(order.empty()&&!preparationsOther);
  assert(run(multi,{L"PUBG"},{},fast,other,[&](bool runningGame){assert(!runningGame);++preparationsOther;return true;}));
  assert((order==std::vector<std::wstring>{L"Steam",L"PUBG"}));assert(preparationsOther==1&&prioritiesOther==1);
  running.clear();order.clear();assert(!run(multi,{L"Valorant"},{},fast,other,[](bool){return false;}));assert((order==std::vector<std::wstring>{L"Riot"}));
  running.clear();order.clear();assert(run(multi,{L"Valorant"},{},fast,other));assert((order==std::vector<std::wstring>{L"Riot",L"Valorant"}));
  running.clear();order.clear();other.fileExists=[](const std::wstring&p){return p!=L"steam";};assert(!run(multi,{L"PUBG"},{},fast,other));assert(order.empty());
  other.fileExists=[](const std::wstring&p){return p!=L"valorant";};assert(!run(multi,{L"Valorant"},{},fast,other));assert(order.empty());
  other.fileExists=[](const std::wstring&){return true;};running={L"Riot",L"Valorant"};bool wasRunning=false;assert(run(multi,{L"Valorant"},{},fast,other,[&](bool r){wasRunning=r;return true;}));assert(wasRunning&&order.empty()&&prioritiesOther==2); }
 // The selected Anti-Cheat must be ready before starting any other game.
 {std::vector<programs::App> a={{L"PUBG",L"PUBG",L"game",L"TslGame.exe"},{L"Steam",L"Steam",L"steam",L"steam.exe"},{L"AntiCheat",L"AC",L"ac",L"faceitclient.exe"}};
 bool acReady=false, acAlive=true, gameStarted=false;int checks=0, prepared=0;
 Dependencies x{[&](const programs::App& item){return item.id==L"AntiCheat"?acAlive:item.id==L"Steam"?true:gameStarted;},[&](const programs::App& item,unsigned long*){if(item.id==L"PUBG")gameStarted=true;return true;},[](){return true;},[](unsigned){},[](const programs::App&,unsigned long*){return true;},[](const std::wstring&){return true;},[](){return true;}};
 x.confirmAntiCheatReady=[&](){++checks;return acReady;};
 auto prep=[&](bool){++prepared;return true;};
 assert(!run(a,{L"PUBG",L"AntiCheat"},{},fast,x,prep));assert(checks==1&&!gameStarted&&!prepared);
 acReady=true;assert(run(a,{L"PUBG",L"AntiCheat"},{},fast,x,prep));assert(gameStarted&&prepared==1);
 gameStarted=false;prepared=0;x.confirmAntiCheatReady=[&](){acAlive=false;return true;};assert(!run(a,{L"PUBG",L"AntiCheat"},{},fast,x,prep));assert(!gameStarted&&!prepared);
 }
 // Only confirmed, newly launched games receive a priority request. An OS denial keeps the launch successful.
 for(const auto& selectedGame:programs::catalog()) {
  if(!programs::isGame(selectedGame))continue;
  auto inventory=programs::catalog();
  for(auto& app:inventory)app.path=L"installed";
  bool requested=false, confirmed=false, canConfirm=false;
  int priorityCalls=0, priorityWarnings=0;
  Dependencies deps{
   [&](const programs::App& app){return !programs::isGame(app);},
   [&](const programs::App& app,unsigned long*){assert(app.id==selectedGame.id);requested=true;return true;},
   [&](){return canConfirm && requested;},
   [](unsigned){},
   [&](const programs::App& app,unsigned long* error){
    assert(confirmed && app.id==selectedGame.id);
    ++priorityCalls;
    *error=5;
    return false;
   },
   [](const std::wstring&){return true;},
   [](){return true;}
  };
  deps.gameProcessReady=[&](const programs::App& app){assert(app.id==selectedGame.id);return canConfirm && requested;};
  GamePriorityTarget pendingTarget;
  int scheduled=0;
  deps.priorityTarget=[](){
   return GamePriorityTarget{
    [](){return PriorityCheck{PriorityState::High};},
    [](){return true;},
    123
   };
  };
  deps.schedulePriorityChecks=[&](const std::wstring& id,GamePriorityTarget target){
   assert(confirmed && id==selectedGame.id);
   pendingTarget=std::move(target);
   ++scheduled;
  };
  auto events=[&](const Event& e) {
   if(e.id!=selectedGame.id)return;
   if(e.message==L"Game window ready" || e.message==L"Game process detected")confirmed=true;
   if(e.message==L"Could not confirm high priority") {
    assert(e.status==Status::Warning && e.error==5);
    ++priorityWarnings;
   }
  };
  assert(!run(inventory,{selectedGame.id},events,fast,deps));
  assert(requested && !confirmed && priorityCalls==0);
  requested=false;
  canConfirm=true;
  assert(run(inventory,{selectedGame.id},events,fast,deps));
  assert(requested && confirmed && priorityCalls==1 && priorityWarnings==1);
  assert(scheduled==0);
  requested=confirmed=false;
  deps.setGamePriority=[&](const programs::App& app,unsigned long*){
   assert(confirmed && app.id==selectedGame.id);
   return true;
  };
  assert(run(inventory,{selectedGame.id},events,fast,deps));
  assert(scheduled==1 && pendingTarget.processId==123 && pendingTarget.running());
  assert(pendingTarget.verify().state==PriorityState::High);
 }
 // A cancelled poll must not launch later apps, emit timeout errors or raise game priority.
 {
  bool cancelled=false;
  int polls=0, sleeps=0, priorityCalls=0, failures=0;
  std::vector<std::wstring> starts;
  Dependencies deps=allRunning;
  deps.cancelled=[&](){return cancelled;};
  deps.running=[&](const programs::App& app){
   if(app.id==L"Discord")++polls;
   return app.id==L"Steam";
  };
  deps.start=[&](const programs::App& app,unsigned long*){starts.push_back(app.id);return true;};
  deps.sleep=[&](unsigned){++sleeps;cancelled=true;};
  deps.setGamePriority=[&](const programs::App&,unsigned long*){++priorityCalls;return true;};
  auto countFailures=[&](const Event& e){
   if(e.status==Status::Error||e.status==Status::Warning)++failures;
  };
  assert(!run(all,{L"CS2",L"Discord"},countFailures,fast,deps));
  assert(starts==std::vector<std::wstring>{L"Discord"}&&polls==2&&sleeps==1);
  assert(priorityCalls==0&&failures==0);

  // The synchronous display/color preparation can finish after cancellation has been requested.
  for(const auto* gameId:{L"CS2",L"PUBG"}){
   auto inventory=programs::catalog();
   for(auto& app:inventory)app.path=L"installed";
   cancelled=false;
   starts.clear();
   int prepared=0;
   assert(!run(inventory,{gameId},countFailures,fast,deps,[&](bool running){
    assert(!running);
    ++prepared;
    cancelled=true;
    return true;
   }));
   assert(prepared==1&&starts.empty()&&priorityCalls==0&&failures==0);
  }
 }
 return 0;}
