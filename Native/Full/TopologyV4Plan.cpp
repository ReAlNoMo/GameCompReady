#include "TopologyV4Plan.h"
#include <algorithm>
#include <cstdint>
#include <limits>
namespace topologyv4 { namespace {
struct Rect { int64_t left, top, right, bottom; };
Rect rect(const Display& d) { const auto& m=d.mode; return {m.dmPosition.x,m.dmPosition.y,int64_t(m.dmPosition.x)+m.dmPelsWidth,int64_t(m.dmPosition.y)+m.dmPelsHeight}; }
int64_t overlap(int64_t a,int64_t b,int64_t c,int64_t d) { return std::min(b,d)-std::max(a,c); }
bool validDimensions(const DEVMODEW& m) { return m.dmPelsWidth>=320 && m.dmPelsWidth<=16384 && m.dmPelsHeight>=200 && m.dmPelsHeight<=16384 && m.dmDisplayFrequency>1 && m.dmBitsPerPel>0; }
bool positionFits(int64_t x) { return x>=std::numeric_limits<LONG>::min() && x<=std::numeric_limits<LONG>::max(); }
bool rectangleFits(const Display& d) { auto r=rect(d); return positionFits(r.left)&&positionFits(r.top)&&positionFits(r.right)&&positionFits(r.bottom); }
}
bool makeGamingPlan(const std::vector<Display>& current,const DEVMODEW& primaryMode,std::vector<Display>& target) {
 if(current.empty()||current.size()>16||!validDimensions(primaryMode)) return false;
 size_t primary=current.size();
 for(size_t i=0;i<current.size();++i) { if(!validDimensions(current[i].mode)||!rectangleFits(current[i])) return false; if(current[i].primary) { if(primary!=current.size()) return false; primary=i; } }
 if(primary==current.size()) return false;
 auto next=current; const auto original=rect(current[primary]);
 auto dx=int64_t(primaryMode.dmPelsWidth)-current[primary].mode.dmPelsWidth;
 auto dy=int64_t(primaryMode.dmPelsHeight)-current[primary].mode.dmPelsHeight;
 next[primary].mode=primaryMode; next[primary].mode.dmPosition=current[primary].mode.dmPosition;
 if(!rectangleFits(next[primary])) return false;
 for(size_t i=0;i<next.size();++i) if(i!=primary) {
  int64_t x=current[i].mode.dmPosition.x, y=current[i].mode.dmPosition.y;
  if(x>=original.right) x+=dx; if(y>=original.bottom) y+=dy;
  if(!positionFits(x)||!positionFits(y)) return false;
  next[i].mode.dmPosition.x=static_cast<LONG>(x); next[i].mode.dmPosition.y=static_cast<LONG>(y);
  if(!rectangleFits(next[i])) return false;
 }
 for(size_t i=0;i<next.size();++i) for(size_t j=i+1;j<next.size();++j) {
  auto a=rect(current[i]), b=rect(current[j]), na=rect(next[i]), nb=rect(next[j]);
  auto ox=overlap(a.left,a.right,b.left,b.right), oy=overlap(a.top,a.bottom,b.top,b.bottom);
  auto nx=overlap(na.left,na.right,nb.left,nb.right), ny=overlap(na.top,na.bottom,nb.top,nb.bottom);
  if((nx>0&&ny>0)||(ox==0&&oy>0&&(nx!=0||ny<=0))||(oy==0&&ox>0&&(ny!=0||nx<=0))) return false;
 }
 target=std::move(next); return true;
}
}
