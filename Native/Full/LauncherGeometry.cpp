#include "LauncherGeometry.h"
#include <algorithm>
#include <cwchar>
namespace geometry {
std::size_t select(const std::vector<Monitor>& monitors,const std::wstring& preferred){
 if(!preferred.empty()) for(std::size_t i=0;i<monitors.size();++i) if(_wcsicmp(monitors[i].id.c_str(),preferred.c_str())==0)return i;
 for(std::size_t i=0;i<monitors.size();++i)if(monitors[i].primary)return i;
 return monitors.empty()?monitors.size():0;
}
RECT calculate(const Monitor& monitor,bool right,int logicalWidth){
 const RECT work=monitor.work;const LONG available=std::max<LONG>(0,work.right-work.left);
 const unsigned dpi=monitor.dpi?monitor.dpi:96;
 const LONG desired=static_cast<LONG>(MulDiv(std::max(0,logicalWidth),static_cast<int>(dpi),96));
 const LONG width=std::clamp<LONG>(desired,0,available);
 const LONG x=right?work.right-width:work.left;
 return {x,work.top,x+width,std::max(work.top,work.bottom)};
}
}
