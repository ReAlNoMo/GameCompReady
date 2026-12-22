#include "DesktopIcons.h"
#include <cassert>
int main(){RECT area{0,0,320,240};POINT origin{-100,0},spacing{80,80},out{};std::vector<launcher::DesktopIconPosition> icons{{L"other",{140,40}},{L"link",{0,0}}};assert(launcher::findFreeIconSlot(area,origin,spacing,icons,1,out));assert(out.x==140&&out.y==120);RECT tiny{0,0,40,40};assert(!launcher::findFreeIconSlot(tiny,origin,spacing,icons,1,out));assert(!launcher::iconArrangementAllowed(1));}
