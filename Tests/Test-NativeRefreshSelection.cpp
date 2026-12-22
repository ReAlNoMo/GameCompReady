#include "../Native/Full/Display.h"
#include <cassert>
#include <vector>
DEVMODEW mode(unsigned w,unsigned h,unsigned hz,unsigned bits=32,unsigned flags=0,unsigned orientation=0) {DEVMODEW m{};m.dmSize=sizeof(m);m.dmPelsWidth=w;m.dmPelsHeight=h;m.dmDisplayFrequency=hz;m.dmBitsPerPel=bits;m.dmDisplayFlags=flags;m.dmDisplayOrientation=orientation;return m;}
int main(){using namespace launcher; auto cur=mode(2560,1440,200); DEVMODEW selected{};RefreshStrategy why{};
 std::vector<DEVMODEW> modes{mode(1920,1440,60),mode(1920,1440,144),mode(1920,1440,165),mode(1920,1440,240,24),mode(1920,1440,200,32,1),mode(1920,1440,200,32,0,1)};
 assert(selectDisplayMode(cur,modes,1920,1440,59.94,selected,why)&&selected.dmDisplayFrequency==60&&why==RefreshStrategy::SavedRefreshRate);
 assert(selectDisplayMode(cur,modes,1920,1440,170,selected,why)&&selected.dmDisplayFrequency==165&&why==RefreshStrategy::SupportedRefreshRate);
 assert(selectDisplayMode(cur,modes,1920,1440,30,selected,why)&&selected.dmDisplayFrequency==60);
 modes.push_back(mode(1920,1440,200));assert(selectDisplayMode(cur,modes,1920,1440,170,selected,why)&&selected.dmDisplayFrequency==200&&why==RefreshStrategy::DesktopRefreshRate);
 assert(!selectDisplayMode(cur,modes,320,200,60,selected,why)&&why==RefreshStrategy::NoCompatibleMode);
 assert(selectDisplayMode(cur,{},2560,1440,0,selected,why)&&selected.dmDisplayFrequency==200);
 cur.dmDisplayFlags=1;cur.dmDisplayOrientation=DMDO_90;cur.dmPosition.x=-400;cur.dmPosition.y=123;cur.dmDriverExtra=42;
 auto restore=prepareRestoreMode(cur); assert(restore.dmDisplayFlags==1 && restore.dmDisplayOrientation==DMDO_90 && restore.dmPosition.x==-400 && restore.dmPosition.y==123 && restore.dmDriverExtra==0);
 assert((restore.dmFields & (DM_POSITION|DM_DISPLAYORIENTATION|DM_DISPLAYFLAGS|DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL|DM_DISPLAYFREQUENCY)) == (DM_POSITION|DM_DISPLAYORIENTATION|DM_DISPLAYFLAGS|DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL|DM_DISPLAYFREQUENCY));
}
