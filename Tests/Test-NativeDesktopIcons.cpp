#include "../Native/Full/DesktopIcons.h"
#include <objbase.h>
#include <iostream>
#include <shlobj.h>
#include <cassert>
namespace {
using launcher::DesktopIconPosition;
using launcher::detail::prepareDesktopIconRestore;

void checkRefreshRecovery(){
 const std::vector<DesktopIconPosition> expected{{L"GCR Display Reset",{10,20}},{L"GCR",{30,40}}};
 auto stale=expected;
 stale.push_back({L"GCR Reset",{50,60}});
 std::vector<DesktopIconPosition> current;
 int reads=0,refreshes=0;
 auto refresh=[&](){++refreshes;return S_OK;};
 auto capture=[&](auto& icons){icons=++reads<=2?stale:expected;return S_OK;};
 assert(prepareDesktopIconRestore(expected,current,capture,refresh)==S_OK);
 assert(reads==3&&refreshes==1&&launcher::desktopIconPositionsMatch(expected,current));

 reads=refreshes=0;
 auto unchanged=[&](auto& icons){++reads;icons=expected;return S_OK;};
 assert(prepareDesktopIconRestore(expected,current,unchanged,refresh)==S_OK);
 assert(reads==1&&refreshes==0);

 reads=refreshes=0;
 auto changed=expected;
 changed[0].name=L"Another shortcut";
 auto permanentMismatch=[&](auto& icons){++reads;icons=changed;return S_OK;};
 assert(prepareDesktopIconRestore(expected,current,permanentMismatch,refresh)==HRESULT_FROM_WIN32(ERROR_INVALID_DATA));
 assert(reads==6&&refreshes==1);

 reads=refreshes=0;
 auto arranged=[&](auto&){++reads;return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);};
 assert(prepareDesktopIconRestore(expected,current,arranged,refresh)==HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED));
 assert(reads==1&&refreshes==0);
}
}
int main(){ checkRefreshRecovery(); std::vector<launcher::DesktopIconPosition> expected{{L"One",{10,20}},{L"Two",{-5,4}}}, actual{{L"two",{-5,4}},{L"ONE",{10,20}}}; assert(launcher::desktopIconPositionsMatch(expected,actual)); actual[0].point.x++; assert(!launcher::desktopIconPositionsMatch(expected,actual)); actual[0].point.x--; actual[0].name=L"one"; assert(!launcher::desktopIconPositionsMatch(expected,actual)); actual.pop_back(); assert(!launcher::desktopIconPositionsMatch(expected,actual)); assert(launcher::iconArrangementAllowed(0)); assert(!launcher::iconArrangementAllowed(FWF_AUTOARRANGE)); assert(!launcher::iconArrangementAllowed(FWF_AUTOARRANGE|FWF_SNAPTOGRID)); HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED); if(FAILED(hr))return 2; std::vector<launcher::DesktopIconPosition> icons; long error=0; bool ok=launcher::readDesktopIcons(icons,error); std::cout << "Read-only desktop capture: " << (ok?"OK":"FAILED") << "; count=" << icons.size() << "; HRESULT=" << std::hex << error << "\n"; CoUninitialize(); return ok?0:1; }
