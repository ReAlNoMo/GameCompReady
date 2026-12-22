#include "Tray.h"
#include <shellapi.h>
#include <algorithm>
namespace tray {
static constexpr UINT IconId=1, RestoreId=1, ExitId=2;
bool add(HWND window,HICON icon,const std::wstring& tooltip) {
 if(!window || !icon)return false; NOTIFYICONDATAW data{}; data.cbSize=sizeof(data);data.hWnd=window;data.uID=IconId;data.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;data.uCallbackMessage=CallbackMessage;data.hIcon=icon;
 const auto count=std::min(tooltip.size(),static_cast<size_t>(std::size(data.szTip)-1)); tooltip.copy(data.szTip,count);data.szTip[count]=L'\0';
 return Shell_NotifyIconW(NIM_ADD,&data)!=FALSE;
}
void remove(HWND window) {NOTIFYICONDATAW data{};data.cbSize=sizeof(data);data.hWnd=window;data.uID=IconId;Shell_NotifyIconW(NIM_DELETE,&data);}
Action handle(HWND window,LPARAM event,const std::wstring& restoreLabel,const std::wstring& exitLabel) {
 if(event==WM_LBUTTONDBLCLK || event==WM_LBUTTONUP)return Action::Restore;
 if(event!=WM_RBUTTONUP && event!=WM_CONTEXTMENU)return Action::None;
 HMENU menu=CreatePopupMenu();if(!menu)return Action::None;AppendMenuW(menu,MF_STRING,RestoreId,restoreLabel.c_str());AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,ExitId,exitLabel.c_str());SetMenuDefaultItem(menu,RestoreId,FALSE);
 POINT p{};GetCursorPos(&p);SetForegroundWindow(window);UINT result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,window,nullptr);PostMessageW(window,WM_NULL,0,0);DestroyMenu(menu);return result==RestoreId?Action::Restore:result==ExitId?Action::Exit:Action::None;
}
}
