#include "../Native/Full/DisplayController.h"
#include <cassert>
#include <iostream>
using namespace launcher;
int main(){ DisplayControllerPaths paths{L"display",L"icons",L"legacy"}; bool display=false,icons=false,legacy=false,gaming=false,applyOk=true,iconRestoreOk=true; int applied=0,displayRestore=0;
 DisplayControllerOps ops;
 ops.exists=[&](const std::wstring& p){return p==paths.display?display:p==paths.icons?icons:p==paths.legacy?legacy:p==paths.display+L".gaming"?gaming:false;};
 ops.saveDisplay=[&](){display=true;return true;};ops.saveIcons=[&](){icons=true;return true;};ops.applyMode=[&](){++applied;return applyOk;};
 ops.restoreDisplay=[&](){++displayRestore;display=false;return true;};ops.restoreIcons=[&](){return iconRestoreOk;};ops.removeIcons=[&](){icons=false;return true;};
 legacy=true;assert(beginDisplaySession(paths,ops)==DisplayControllerStatus::LegacyConflict);assert(!display&&!icons);legacy=false;
 assert(beginDisplaySession(paths,ops)==DisplayControllerStatus::Applied);assert(display&&icons&&applied==1);
 assert(beginDisplaySession(paths,ops)==DisplayControllerStatus::AlreadySaved&&applied==1);
 iconRestoreOk=false;assert(restoreDisplaySession(paths,ops)==DisplayControllerStatus::RestoreIconsFailed);assert(!display&&icons&&displayRestore==1);
 iconRestoreOk=true;assert(restoreDisplaySession(paths,ops)==DisplayControllerStatus::Restored);assert(!icons&&displayRestore==1);
 assert(restoreDisplaySession(paths,ops)==DisplayControllerStatus::NothingSaved);
 gaming=true; assert(beginDisplaySession(paths,ops)==DisplayControllerStatus::AlreadySaved); assert(restoreDisplaySession(paths,ops)==DisplayControllerStatus::IncompleteSnapshot); gaming=false;
 display=true;assert(restoreDisplaySession(paths,ops)==DisplayControllerStatus::IncompleteSnapshot);assert(!display);
 applyOk=false;assert(beginDisplaySession(paths,ops)==DisplayControllerStatus::ApplyFailed);assert(display&&icons);
 std::cout << "Controller crash and retry simulations passed\n";
}
