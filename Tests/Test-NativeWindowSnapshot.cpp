#include "../Native/Full/WindowSnapshot.h"
#include <cassert>
#include <cstdint>
struct Monitors { MONITORINFOEXW secondary{}; bool found=false; };
static BOOL CALLBACK findSecondary(HMONITOR m,HDC,LPRECT,LPARAM p){auto& a=*reinterpret_cast<Monitors*>(p); MONITORINFOEXW i{};i.cbSize=sizeof(i);if(GetMonitorInfoW(m,&i)&&!(i.dwFlags&MONITORINFOF_PRIMARY)){a.secondary=i;a.found=true;return FALSE;}return TRUE;}
int main() {
 auto r=launcher::restoreSecondaryWindowPositions({}); assert(r.restored==0 && r.skipped==0 && r.failed==0);
 launcher::SavedWindowPosition stale{}; stale.window=reinterpret_cast<HWND>(static_cast<uintptr_t>(1)); stale.monitor=L"missing-monitor";
 r=launcher::restoreSecondaryWindowPositions({stale}); assert(r.restored==0 && r.skipped==1);
 Monitors monitors; EnumDisplayMonitors(nullptr,nullptr,findSecondary,reinterpret_cast<LPARAM>(&monitors));
 if(!monitors.found) return 0;
 HWND w=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"Snapshot test",WS_POPUP|WS_VISIBLE,20,20,100,60,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr); assert(w);
 DWORD pid=0, thread=GetWindowThreadProcessId(w,&pid);
 launcher::SavedWindowPosition item{};item.window=w;item.pid=pid;item.thread=thread;item.monitor=monitors.secondary.szDevice;item.monitorRect=monitors.secondary.rcMonitor;item.rectangle={item.monitorRect.left+50,item.monitorRect.top+50,item.monitorRect.left+150,item.monitorRect.top+110};
 auto incorrect=item;incorrect.pid++;r=launcher::restoreSecondaryWindowPositions({incorrect});assert(r.skipped==1&&r.restored==0);
 incorrect=item;incorrect.monitor=L"missing-monitor";r=launcher::restoreSecondaryWindowPositions({incorrect});assert(r.skipped==1&&r.restored==0);
 incorrect=item;incorrect.maximized=true;r=launcher::restoreSecondaryWindowPositions({incorrect});assert(r.skipped==1&&r.restored==0);
 r=launcher::restoreSecondaryWindowPositions({item});assert(r.restored==1);
 for(int i=0;i<100 && MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST)!=MonitorFromPoint(POINT{item.rectangle.left,item.rectangle.top},MONITOR_DEFAULTTONEAREST);i++){MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);} Sleep(10);}
 assert(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST)==MonitorFromPoint(POINT{item.rectangle.left,item.rectangle.top},MONITOR_DEFAULTTONEAREST));DestroyWindow(w);
}
