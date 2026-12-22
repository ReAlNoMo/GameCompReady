#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "WindowPlacement.h"
#include <algorithm>
namespace launcher {
RECT primaryWindowBounds(const RECT& existing, const RECT& work) {
    const LONG width = std::min(std::max<LONG>(1, existing.right-existing.left), std::max<LONG>(1, work.right-work.left-16));
    const LONG height = std::min(std::max<LONG>(1, existing.bottom-existing.top), std::max<LONG>(1, work.bottom-work.top-16));
    return RECT{work.left+16,work.top+16,work.left+16+width,work.top+16+height};
}
namespace {
struct Context { const std::vector<std::wstring>* names; bool hide; DWORD session; WindowPlacementResult result; };
bool matches(HWND window, const Context& ctx, DWORD& pid) {
    if (!IsWindowVisible(window) || GetWindow(window,GW_OWNER) || !GetWindowThreadProcessId(window,&pid)) return false;
    DWORD session=0; if (!ProcessIdToSessionId(pid,&session) || session!=ctx.session) return false;
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid); if(!process)return false;
    wchar_t path[32768]{}; DWORD size=32768; bool ok=QueryFullProcessImageNameW(process,0,path,&size)!=FALSE; CloseHandle(process);
    if(!ok)return false; std::wstring name(path,size); auto slash=name.find_last_of(L"\\/"); if(slash!=std::wstring::npos)name.erase(0,slash+1);
    for(const auto& expected:*ctx.names) if(_wcsicmp(name.c_str(),expected.c_str())==0)return true; return false;
}
BOOL CALLBACK visit(HWND window, LPARAM data) {
    auto& ctx=*reinterpret_cast<Context*>(data); DWORD pid=0; if(!matches(window,ctx,pid))return TRUE;
    if(ctx.hide && GetWindowTextLengthW(window)==0)return TRUE;
    DWORD_PTR response=0; if(!SendMessageTimeoutW(window,WM_NULL,0,0,SMTO_ABORTIFHUNG,200,&response))return TRUE;
    ++ctx.result.found;
    DWORD check=0; GetWindowThreadProcessId(window,&check); if(check!=pid){++ctx.result.failed;return TRUE;}
    if(ctx.hide) { if(ShowWindowAsync(window,SW_HIDE))++ctx.result.changed;else ++ctx.result.failed; return TRUE; }
    POINT origin{}; HMONITOR primary=MonitorFromPoint(origin,MONITOR_DEFAULTTOPRIMARY);
    if(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST)==primary && !IsIconic(window)){++ctx.result.changed;return TRUE;}
    MONITORINFO info{}; info.cbSize=sizeof(info); RECT bounds{};
    if(!GetMonitorInfoW(primary,&info) || !GetWindowRect(window,&bounds)){++ctx.result.failed;return TRUE;}
    const bool maximized=IsZoomed(window)!=FALSE;
    if(maximized || IsIconic(window))ShowWindow(window,SW_RESTORE);
    RECT target=primaryWindowBounds(bounds,info.rcWork);
    bool ok=SetWindowPos(window,nullptr,target.left,target.top,target.right-target.left,target.bottom-target.top,SWP_NOZORDER|SWP_NOACTIVATE)!=FALSE;
    if(maximized)ShowWindow(window,SW_MAXIMIZE);
    if(ok && MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST)==primary)++ctx.result.changed;else ++ctx.result.failed;
    return TRUE;
}
WindowPlacementResult execute(const std::vector<std::wstring>& names,bool hide) {
    Context ctx{&names,hide,0,{}}; if(!ProcessIdToSessionId(GetCurrentProcessId(),&ctx.session))return {0,0,1};
    if(!EnumWindows(visit,reinterpret_cast<LPARAM>(&ctx)))++ctx.result.failed; return ctx.result;
}
}
WindowPlacementResult moveVisibleWindowsToPrimary(const std::vector<std::wstring>& names){return execute(names,false);}
WindowPlacementResult hideSteamWindows(){return execute({L"steam.exe",L"steamwebhelper.exe"},true);}
}
