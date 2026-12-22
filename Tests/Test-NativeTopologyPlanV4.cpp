#include "../Native/Full/TopologyV4Plan.h"
#include <cassert>
#include <limits>
using namespace topologyv4;
static Display screen(bool primary,int x,int y,unsigned w,unsigned h) { Display d; d.primary=primary; d.mode.dmSize=sizeof(DEVMODEW); d.mode.dmPosition={x,y}; d.mode.dmPelsWidth=w; d.mode.dmPelsHeight=h; d.mode.dmBitsPerPel=32; d.mode.dmDisplayFrequency=200; return d; }
int main() {
 std::vector<Display> before{screen(false,-2560,0,2560,1440),screen(true,0,0,2560,1440),screen(false,2560,0,2560,1440)}, out;
 auto mode=before[1].mode; mode.dmPelsWidth=1920;
 assert(makeGamingPlan(before,mode,out)); assert(out[0].mode.dmPosition.x==-2560 && out[1].mode.dmPelsWidth==1920 && out[2].mode.dmPosition.x==1920);
 auto vertical=std::vector<Display>{screen(true,0,0,2560,1440),screen(false,0,1440,2560,1440)}; mode=vertical[0].mode; mode.dmPelsHeight=1080;
 assert(makeGamingPlan(vertical,mode,out) && out[1].mode.dmPosition.y==1080);
 auto unsafe=std::vector<Display>{screen(true,0,0,2560,1440),screen(false,1000,1440,2560,1440)}; mode=unsafe[0].mode; mode.dmPelsWidth=320;
 assert(!makeGamingPlan(unsafe,mode,out));
 auto edge=std::vector<Display>{screen(true,0,0,2560,1440),screen(false,std::numeric_limits<LONG>::max()-2560,0,2560,1440)};
 mode=edge[0].mode; mode.dmPelsWidth=3000; auto prior=out; assert(!makeGamingPlan(edge,mode,out)); assert(out.size()==prior.size());
 edge[1].mode.dmPosition.x=std::numeric_limits<LONG>::max()-100; assert(!makeGamingPlan(edge,mode,out));
 before[0].primary=true; assert(!makeGamingPlan(before,mode,out));
}
