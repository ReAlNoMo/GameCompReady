#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "WindowSnapshot.h"
#include <algorithm>
namespace launcher {
namespace {
struct Monitors { std::vector<MONITORINFOEXW> items; };
BOOL CALLBACK enumerateMonitor(HMONITOR monitor,HDC,LPRECT,LPARAM data) {
 MONITORINFOEXW info{}; info.cbSize=sizeof(info);
 if(GetMonitorInfoW(monitor,&info)) reinterpret_cast<Monitors*>(data)->items.push_back(info);
 return TRUE;
}
BOOL CALLBACK captureWindow(HWND window,LPARAM data) {
 if(!IsWindowVisible(window)||IsIconic(window)||GetWindow(window,GW_OWNER))return TRUE;
 DWORD pid=0, thread=GetWindowThreadProcessId(window,&pid), session=0, ownSession=0;
 if(!thread||!pid||pid==GetCurrentProcessId()||!ProcessIdToSessionId(pid,&session)||!ProcessIdToSessionId(GetCurrentProcessId(),&ownSession)||session!=ownSession)return TRUE;
 MONITORINFOEXW monitor{}; monitor.cbSize=sizeof(monitor);
 if(!GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONULL),&monitor)||(monitor.dwFlags&MONITORINFOF_PRIMARY))return TRUE;
 RECT rect{}; if(!GetWindowRect(window,&rect))return TRUE;
 reinterpret_cast<std::vector<SavedWindowPosition>*>(data)->push_back({window,pid,thread,monitor.szDevice,monitor.rcMonitor,rect,IsZoomed(window)!=FALSE});
 return TRUE;
}
}
std::vector<SavedWindowPosition> captureSecondaryWindowPositions(){std::vector<SavedWindowPosition> result; EnumWindows(captureWindow,reinterpret_cast<LPARAM>(&result)); return result;}
WindowRestoreResult restoreSecondaryWindowPositions(const std::vector<SavedWindowPosition>& windows){
 WindowRestoreResult result{}; Monitors monitors; if(!EnumDisplayMonitors(nullptr,nullptr,enumerateMonitor,reinterpret_cast<LPARAM>(&monitors))) {result.failed=static_cast<unsigned>(windows.size());return result;}
 for(const auto& item:windows){
  DWORD pid=0; DWORD thread=GetWindowThreadProcessId(item.window,&pid);
  auto m=std::find_if(monitors.items.begin(),monitors.items.end(),[&](const MONITORINFOEXW& x){return !(x.dwFlags&MONITORINFOF_PRIMARY)&&_wcsicmp(x.szDevice,item.monitor.c_str())==0;});
  if(item.maximized||!IsWindow(item.window)||!IsWindowVisible(item.window)||IsIconic(item.window)||pid!=item.pid||thread!=item.thread||m==monitors.items.end()|| (IsZoomed(item.window)!=FALSE)!=item.maximized){++result.skipped;continue;}
  // Avoid altering windows which remained on their original display.
  MONITORINFOEXW current{}; current.cbSize=sizeof(current);
  if(GetMonitorInfoW(MonitorFromWindow(item.window,MONITOR_DEFAULTTONULL),&current)&&_wcsicmp(current.szDevice,item.monitor.c_str())==0){++result.skipped;continue;}
  LONG x=item.rectangle.left+(m->rcMonitor.left-item.monitorRect.left), y=item.rectangle.top+(m->rcMonitor.top-item.monitorRect.top);
  UINT flags=SWP_NOZORDER|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS;
  if(item.maximized) flags|=SWP_NOSIZE;
  if(SetWindowPos(item.window,nullptr,x,y,item.rectangle.right-item.rectangle.left,item.rectangle.bottom-item.rectangle.top,flags))++result.restored;else ++result.failed;
 }
 return result;
}
}
