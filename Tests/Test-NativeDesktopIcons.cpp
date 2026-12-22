#include "../Native/Full/DesktopIcons.h"
#include <objbase.h>
#include <iostream>
#include <shlobj.h>
#include <cassert>
int main(){ std::vector<launcher::DesktopIconPosition> expected{{L"One",{10,20}},{L"Two",{-5,4}}}, actual{{L"two",{-5,4}},{L"ONE",{10,20}}}; assert(launcher::desktopIconPositionsMatch(expected,actual)); actual[0].point.x++; assert(!launcher::desktopIconPositionsMatch(expected,actual)); actual[0].point.x--; actual[0].name=L"one"; assert(!launcher::desktopIconPositionsMatch(expected,actual)); actual.pop_back(); assert(!launcher::desktopIconPositionsMatch(expected,actual)); assert(launcher::iconArrangementAllowed(0)); assert(!launcher::iconArrangementAllowed(FWF_AUTOARRANGE)); assert(!launcher::iconArrangementAllowed(FWF_AUTOARRANGE|FWF_SNAPTOGRID)); HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED); if(FAILED(hr))return 2; std::vector<launcher::DesktopIconPosition> icons; long error=0; bool ok=launcher::readDesktopIcons(icons,error); std::cout << "Read-only desktop capture: " << (ok?"OK":"FAILED") << "; count=" << icons.size() << "; HRESULT=" << std::hex << error << "\n"; CoUninitialize(); return ok?0:1; }
