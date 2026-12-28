#include "InfoDialog.h"
#include "ModalLayout.h"
#include <windowsx.h>
#include <cassert>
#include <string>

namespace {
bool observed=false;
bool english=false;
bool onlyIslc=false;

std::wstring controlText(HWND dialog,int id){
 wchar_t text[2048]{};
 GetDlgItemTextW(dialog,id,text,2048);
 return text;
}

void checkToolText(HWND dialog,int id,const std::wstring& text){
 HWND control=GetDlgItem(dialog,id);
 assert(control);
 RECT bounds{};
 GetClientRect(control,&bounds);
 RECT measured=bounds;
 HDC dc=GetDC(control);
 assert(dc);
 HGDIOBJ oldFont=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(control,WM_GETFONT,0,0)));
 DrawTextW(dc,text.c_str(),-1,&measured,DT_WORDBREAK|DT_CALCRECT);
 SelectObject(dc,oldFont);
 ReleaseDC(control,dc);
 assert(measured.bottom<=bounds.bottom);

 HWND close=GetDlgItem(dialog,IDOK);
 assert(close);
 RECT textRect{},closeRect{};
 GetWindowRect(control,&textRect);
 GetWindowRect(close,&closeRect);
 assert(textRect.bottom<=closeRect.top);
}

void checkToolCards(HWND dialog){
 RECT titles[2]{}, bodies[2]{};
 const int titleIds[]={5,6},bodyIds[]={14,15};
 for(int i=0;i<2;++i){
  const HWND title=GetDlgItem(dialog,titleIds[i]),body=GetDlgItem(dialog,bodyIds[i]);
  checkToolText(dialog,titleIds[i],controlText(dialog,titleIds[i]));
  assert(GetWindowRect(title,&titles[i])&&GetWindowRect(body,&bodies[i]));
  assert(titles[i].bottom<bodies[i].top&&titles[i].left==bodies[i].left);
  const HDC dc=GetDC(title);
  assert(dc);
  SendMessageW(dialog,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(dc),reinterpret_cast<LPARAM>(title));
  const COLORREF background=GetBkColor(dc);
  assert(GetTextColor(dc)==RGB(255,190,125));
  SendMessageW(dialog,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(dc),reinterpret_cast<LPARAM>(body));
  assert(GetBkColor(dc)==background);
  SendMessageW(dialog,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(dc),reinterpret_cast<LPARAM>(GetDlgItem(dialog,12)));
  assert(GetBkColor(dc)!=background);
  ReleaseDC(title,dc);
 }
 assert(titles[0].left==titles[1].left&&titles[0].right==titles[1].right);
 assert(bodies[0].bottom<titles[1].top);
}

void CALLBACK inspect(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=FindWindowW(L"GameCompReady.Info",nullptr);
 if(!dialog)return;
 assert(controlText(dialog,3).find(L"Counter-Strike 2")!=std::wstring::npos);
 assert(controlText(dialog,3).find(L"PUBG")!=std::wstring::npos);
 assert(controlText(dialog,4).find(L"Ubisoft Connect")!=std::wstring::npos);
 assert(controlText(dialog,10)==(english?L"Games":L"Spiele"));
 assert(controlText(dialog,20)==(english?L"Supported Applications and Information":L"Unterstützte Programme und Infos"));
 assert(controlText(dialog,25)==(english?L"Publisher: ReAlNoMo":L"Herausgeber: ReAlNoMo"));
 assert(controlText(dialog,26)==L"https://github.com/ReAlNoMo/GameCompReady");
 const auto link=GetDlgItem(dialog,26);
 const auto closeButton=GetDlgItem(dialog,IDOK);
 assert(link&&closeButton&&(GetWindowLongPtrW(link,GWL_STYLE)&WS_TABSTOP));
 assert(GetNextDlgTabItem(dialog,closeButton,FALSE)==link);
 assert(GetNextDlgTabItem(dialog,link,FALSE)==closeButton);
 const auto resolution=controlText(dialog,2);
 assert(resolution.find(english?L"game and desktop":L"Spiel und Desktop")!=std::wstring::npos);
 assert(resolution.find(english?L"does not have to change":L"nicht umstellen muss")!=std::wstring::npos);
 assert(controlText(dialog,17)==(english?L"Game Custom Resolution":L"Benutzerdefinierte Spielauflösung"));
 assert(controlText(dialog,21)==(english?L"Game Custom Colors":L"Benutzerdefinierte Spielfarben"));
 assert(controlText(dialog,22).find(english?L"selected game":L"ausgewählte Spiel")!=std::wstring::npos);
 assert(controlText(dialog,23)==(english?L"Game Custom Audio":L"Benutzerdefinierte Spielaudioausgabe"));
 assert(controlText(dialog,24).find(english?L"previous Windows output":L"vorherigen Windows-Ausgang")!=std::wstring::npos);
 assert(controlText(dialog,18)==(english?L"Game Updates":L"Spiele-Updates"));
 assert(controlText(dialog,13).find(L"Steam")!=std::wstring::npos);
 assert(controlText(dialog,19)==(english?L"The scan may miss some installed apps.":L"Die Suche kann installierte Programme übersehen."));
 for(int id:{13,18,19}){
  const HWND control=GetDlgItem(dialog,id);
  const HDC dc=GetDC(control);
  assert(dc);
  SendMessageW(dialog,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(dc),reinterpret_cast<LPARAM>(control));
  assert(GetBkColor(dc)==modal::cardBackground);
  ReleaseDC(control,dc);
 }
 assert(controlText(dialog,12)==(english?L"Recommended Tools":L"Empfohlene Werkzeuge"));
 assert(!(GetWindowLongPtrW(GetDlgItem(dialog,3),GWL_STYLE)&WS_VSCROLL));
 assert(controlText(dialog,5)==L"Dual Monitor Tools");
 assert(controlText(dialog,6)==L"Intelligent Standby List Cleaner");
 const auto support=controlText(dialog,16);
 assert(support.find(english?L"(not supported)":L"(nicht unterstützt)")!=std::wstring::npos);
 assert(support.find(L"Windows")!=std::wstring::npos);
 const auto dmt=controlText(dialog,14);
 const auto islc=controlText(dialog,15);
 assert(dmt.find(english?L"hotkey":L"Tastenkombination")!=std::wstring::npos);
 assert(dmt.find(L"Esc")!=std::wstring::npos);
 assert(dmt.find(english?L"cannot leave the main monitor":L"nicht verlassen")!=std::wstring::npos);
 assert(dmt.find(english?L"accidentally switching out":L"versehentliches Raustabben")!=std::wstring::npos);
 assert(islc.find(english?L"standby RAM cache":L"Standbycache")!=std::wstring::npos);
 assert(islc.find(english?L"timer resolution":L"Timerauflösung")!=std::wstring::npos);
 checkToolText(dialog,14,dmt);
 checkToolText(dialog,15,islc);
 for(UINT dpi:{120u,144u,192u,96u}){
  RECT suggested{};
  GetWindowRect(dialog,&suggested);
  SendMessageW(dialog,WM_DPICHANGED,MAKEWPARAM(dpi,dpi),reinterpret_cast<LPARAM>(&suggested));
  checkToolCards(dialog);
  LONG previousBottom=0;
  for(int id:{20,25,26,11,4,19,17,2,16,21,22,23,24,12,5,14,6,15,18,13}){
   if(id!=4)checkToolText(dialog,id,controlText(dialog,id));
   RECT bounds{};
   assert(GetWindowRect(GetDlgItem(dialog,id),&bounds));
   assert(id==20||previousBottom<=bounds.top);
   previousBottom=bounds.bottom;
  }
  RECT appsList{},detection{},islcCard{},recommendations{};
  assert(GetWindowRect(GetDlgItem(dialog,4),&appsList)&&GetWindowRect(GetDlgItem(dialog,19),&detection));
  assert(appsList.bottom<detection.top&&appsList.left==detection.left&&appsList.right==detection.right);
  assert(GetWindowRect(GetDlgItem(dialog,15),&islcCard)&&GetWindowRect(GetDlgItem(dialog,18),&recommendations));
  assert(islcCard.bottom<=recommendations.top);
  checkToolText(dialog,16,support);
  checkToolText(dialog,14,dmt);
  checkToolText(dialog,15,islc);
  HWND apps=GetDlgItem(dialog,4);
  const LRESULT position=SendMessageW(apps,EM_POSFROMCHAR,controlText(dialog,4).find(L"Ubisoft Connect"),0);
  assert(position!=-1);
  HDC dc=GetDC(apps);
  HGDIOBJ font=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(apps,WM_GETFONT,0,0)));
  TEXTMETRICW metrics{};
  assert(GetTextMetricsW(dc,&metrics));
  SelectObject(dc,font);
  ReleaseDC(apps,dc);
  RECT list{};
  GetClientRect(apps,&list);
  assert(GET_Y_LPARAM(position)+metrics.tmHeight<=list.bottom);
  MONITORINFO screen{sizeof(screen),{},{},0};
  assert(GetMonitorInfoW(MonitorFromWindow(GetWindow(dialog,GW_OWNER),MONITOR_DEFAULTTOPRIMARY),&screen));
  RECT window{},intersection{};
  GetWindowRect(dialog,&window);
  assert(IntersectRect(&intersection,&window,&screen.rcWork)&&EqualRect(&intersection,&window));
  if(GetWindowLongPtrW(dialog,GWL_STYLE)&WS_VSCROLL){
   SendMessageW(dialog,WM_VSCROLL,SB_BOTTOM,0);
   RECT close{},client{};
   GetWindowRect(GetDlgItem(dialog,IDOK),&close);
   MapWindowPoints(nullptr,dialog,reinterpret_cast<POINT*>(&close),2);
   GetClientRect(dialog,&client);
   assert(close.top>=0&&close.bottom<=client.bottom);
   RedrawWindow(dialog,nullptr,nullptr,RDW_UPDATENOW|RDW_ALLCHILDREN);
   SendMessageW(dialog,WM_VSCROLL,SB_BOTTOM,0);
   assert(!GetUpdateRect(dialog,nullptr,FALSE));
   SendMessageW(dialog,WM_VSCROLL,SB_TOP,0);
  }
 }
 observed=true;
 KillTimer(nullptr,timer);
 SendMessageW(dialog,WM_COMMAND,IDOK,0);
}

void CALLBACK inspectReducedTools(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=FindWindowW(L"GameCompReady.Info",nullptr);
 if(!dialog)return;
 assert(!GetDlgItem(dialog,5)&&!GetDlgItem(dialog,14)&&!GetDlgItem(dialog,19));
 assert((GetDlgItem(dialog,12)!=nullptr)==onlyIslc);
 assert((GetDlgItem(dialog,6)!=nullptr)==onlyIslc);
 assert((GetDlgItem(dialog,15)!=nullptr)==onlyIslc);
 RECT last{},updates{};
 assert(GetWindowRect(GetDlgItem(dialog,onlyIslc?15:24),&last));
 assert(GetWindowRect(GetDlgItem(dialog,18),&updates));
 assert(last.bottom<updates.top);
 observed=true;
 KillTimer(nullptr,timer);
 SendMessageW(dialog,WM_COMMAND,IDOK,0);
}
}

int main(){
 const RECT work{-800,0,0,600};
 const auto compact=modal::place(work,work,560,615,192);
 assert(EqualRect(&compact.bounds,&work));
 assert((compact.style&(WS_HSCROLL|WS_VSCROLL))==(WS_HSCROLL|WS_VSCROLL));
 HINSTANCE instance=GetModuleHandleW(nullptr);
 WNDCLASSW c{};
 c.hInstance=instance;
 c.lpfnWndProc=DefWindowProcW;
 c.lpszClassName=L"InfoTestOwner";
 assert(RegisterClassW(&c));
 HWND owner=CreateWindowExW(0,c.lpszClassName,L"test",WS_OVERLAPPEDWINDOW,0,0,500,500,nullptr,nullptr,instance,nullptr);
 assert(owner);
 std::vector<programs::App> apps={
  {L"CS2",L"Counter-Strike 2",L"",L""},{L"PUBG",L"PUBG",L"",L""},
  {L"Ubisoft",L"Ubisoft Connect",L"",L""},{L"DMT",L"Dual Monitor Tools",L"",L""},
  {L"ISLC",L"Intelligent Standby List Cleaner",L"",L""}
 };
 // Match the height of the production Apps list.
 for(int i=1;i<=10;++i){
  apps.push_back({L"TestApp"+std::to_wstring(i),L"Test app "+std::to_wstring(i),L"",L""});
 }
 for(bool useEnglish:{false,true}){
  english=useEnglish;
  observed=false;
  assert(SetTimer(nullptr,0,30,inspect));
  infodialog::show(owner,english,apps);
  assert(observed);
  assert(IsWindowEnabled(owner));
 }
 for(bool includeIslc:{false,true}){
  onlyIslc=includeIslc;
  observed=false;
  const std::vector<programs::App> reduced=includeIslc?std::vector<programs::App>{apps[4]}:std::vector<programs::App>{};
  assert(SetTimer(nullptr,0,30,inspectReducedTools));
  infodialog::show(owner,false,reduced);
  assert(observed&&IsWindowEnabled(owner));
 }
 DestroyWindow(owner);
 UnregisterClassW(c.lpszClassName,instance);
}
