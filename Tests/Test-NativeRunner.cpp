#include "Runner.h"
#include <cassert>
int main(){using namespace runner; assert(Options{}.gameTimeoutMs==180000); std::vector<programs::App> apps={{L"CS2",L"",L"x",L""},{L"Steam",L"",L"x",L""},{L"AntiCheat",L"",L"x",L""},{L"Discord",L"",L"x",L""}}; int starts=0, sleeps=0, priority=0, warnings=0; bool ac=false, game=false, steam=false; Dependencies d{[&](const programs::App&a){if(a.id==L"AntiCheat")return ac;if(a.id==L"Steam")return steam;return false;},[&](const programs::App&a,unsigned long*){++starts;if(a.id==L"CS2")game=true;if(a.id==L"Steam")steam=true;return true;},[&](){return game;},[&](unsigned){++sleeps;if(sleeps==2)ac=true;},[&](){++priority;return true;},[](const std::wstring&){return true;},[](){return true;}}; d.confirmAntiCheatReady=[](){return true;}; Options o{30,120,5,10}; auto cb=[&](const Event&e){if(e.status==Status::Warning)++warnings;}; assert(!run(apps,{L"CS2",L"AntiCheat",L"Discord"},cb,o,d)); assert(starts==4 && priority==1 && warnings==1); ac=false; steam=false; starts=0; game=false; d.sleep=[](unsigned){}; assert(!run(apps,{L"CS2",L"AntiCheat"},{},o,d)); assert(starts==2 && !game); starts=0; d.fileExists=[](const std::wstring&){return false;}; assert(!run(apps,{L"CS2"},{},o,d)); assert(starts==0);
 d.fileExists=[](const std::wstring&){return true;}; steam=true; ac=true; game=false; starts=0;
 int preparations=0; bool receivedRunning=true;
 auto prepare=[&](bool running){++preparations;receivedRunning=running;return false;};
 assert(!run(apps,{L"CS2",L"AntiCheat"},{},o,d,prepare)); assert(preparations==1 && !receivedRunning && starts==0 && !game);
 auto allow=[&](bool running){++preparations;receivedRunning=running;return true;};
 assert(run(apps,{L"CS2",L"AntiCheat"},{},o,d,allow)); assert(preparations==2 && !receivedRunning && game);
 game=false; steam=true; ac=true; starts=0; d.setGamePriority=[](){return false;}; int beforeWarnings=warnings;
 assert(!run(apps,{L"CS2",L"AntiCheat"},cb,o,d,allow)); assert(game && warnings==beforeWarnings+1);
 d.setGamePriority=[&](){++priority;return true;};
 ac=false; steam=true; game=false; preparations=0;
 assert(!run(apps,{L"CS2",L"AntiCheat"},{},o,d,allow)); assert(preparations==0 && !game);

 ac=true;steam=true;game=false;starts=0;preparations=0;o.discordTimeoutMs=10;
 d.discordWindowReady=[](){return false;};assert(!run(apps,{L"CS2",L"Discord"},{},o,d,allow));assert(game);
 game=false;starts=0;preparations=0;o.waitForDiscordWindow=true;
 d.discordWindowReady=[](){return false;};assert(!run(apps,{L"CS2",L"Discord"},{},o,d,allow));assert(!game&&preparations==0);
 int polls=0;d.discordWindowReady=[&](){return ++polls>=3;};assert(!run(apps,{L"CS2",L"Discord"},{},o,d,allow));assert(game&&polls>=3);
 // Stale executable paths are harmless for processes that already run; AC remains mandatory.
 bool csRunning=true, steamRunning=true, acRunning=true; int launches=0;
 Dependencies existing{[&](const programs::App&a){return a.id==L"CS2"?csRunning:a.id==L"Steam"?steamRunning:a.id==L"AntiCheat"?acRunning:false;},[&](const programs::App&,unsigned long*){++launches;return true;},[](){return true;},[](unsigned){},[](){return true;},[](const std::wstring&){return false;},[](){return true;}};
 existing.confirmAntiCheatReady=[](){return true;}; Options fast{10,10,5,10}; bool preparedRunning=false;
 assert(run(apps,{L"CS2",L"AntiCheat"},{},fast,existing,[&](bool running){preparedRunning=running;return true;}));
 assert(preparedRunning && launches==0);
 acRunning=false;assert(!run(apps,{L"CS2",L"AntiCheat"},{},fast,existing));
 acRunning=true;steamRunning=false;launches=0;assert(!run(apps,{L"CS2"},{},fast,existing));assert(launches==0);
 steamRunning=true;csRunning=false;assert(!run(apps,{L"CS2"},{},fast,existing));assert(launches==0);
 // Every selected running app, including FACEIT and its Anti-Cheat, is skipped.
 std::vector<programs::App> all={{L"CS2",L"",L"x",L""},{L"Steam",L"",L"x",L""},{L"Faceit",L"",L"x",L""},{L"AntiCheat",L"",L"x",L""},{L"Discord",L"",L"x",L""},{L"Dorion",L"",L"x",L""},{L"Vesktop",L"",L"x",L""},{L"TS3",L"",L"x",L""},{L"TS6",L"",L"x",L""},{L"DMT",L"",L"x",L""},{L"ISLC",L"",L"x",L""}};
 std::vector<std::wstring> ids;for(const auto& a:all)ids.push_back(a.id);int duplicateStarts=0,already=0;
 Dependencies allRunning{[](const programs::App&){return true;},[&](const programs::App&,unsigned long*){++duplicateStarts;return true;},[](){return true;},[](unsigned){},[](){return true;},[](const std::wstring&){return true;},[](){return true;}};
 allRunning.confirmAntiCheatReady=[](){return true;}; assert(run(all,ids,[&](const Event& e){if(e.status==Status::AlreadyRunning)++already;},fast,allRunning,[](bool running){return running;}));
 assert(duplicateStarts==0 && already==static_cast<int>(all.size()));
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
 return 0;}
