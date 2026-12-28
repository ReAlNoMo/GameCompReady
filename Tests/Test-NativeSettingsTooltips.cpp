#include "SettingsDialog.h"
#include "ModalLayout.h"
#include <commctrl.h>
#include <cassert>
#include <cstdio>
#include <string>

namespace {
bool english=false, verified=false;
int updateAction=0;
HWND findSettings(){
 HWND dialog=nullptr;
 while((dialog=FindWindowExW(nullptr,dialog,L"CS2LauncherNativeSettings",nullptr))){
  if(GetWindowThreadProcessId(dialog,nullptr)==GetCurrentThreadId())return dialog;
 }
 return nullptr;
}
void checkDiagnosticSection(HWND dialog){
 const wchar_t* headings[]={english?L"Launcher Monitor":L"Monitor des Launchers",english?L"Starting Position":L"Startposition"};
 for(const auto* heading:headings){
  HWND control=FindWindowExW(dialog,nullptr,L"STATIC",heading);
  wchar_t text[64]{};
  assert(control&&GetWindowTextW(control,text,64)>0&&std::wstring(text)==heading);
 }
 HWND report=GetDlgItem(dialog,112);
 assert(report && (GetWindowLongPtrW(report,GWL_STYLE)&WS_TABSTOP));
 wchar_t label[64]{};
 GetWindowTextW(report,label,64);
 assert(std::wstring(label)==(english?L"Report a bug":L"Fehler melden"));
 RECT reportBounds{};
 assert(GetWindowRect(report,&reportBounds));
 for(int id:{113,114,115}){
  HWND text=GetDlgItem(dialog,id);
  assert(text);
  wchar_t content[512]{};
  assert(GetWindowTextW(text,content,512)>0);
  RECT controlBounds{}, measured{};
  assert(GetWindowRect(text,&controlBounds));
  assert(GetClientRect(text,&measured));
  assert(id==115?controlBounds.top>=reportBounds.bottom:controlBounds.bottom<=reportBounds.top);
  const auto available=measured.bottom;
  HDC dc=GetDC(text);
  auto font=reinterpret_cast<HFONT>(SendMessageW(text,WM_GETFONT,0,0));
  HGDIOBJ original=SelectObject(dc,font);
  DrawTextW(dc,content,-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
  SelectObject(dc,original);
  ReleaseDC(text,dc);
  if(measured.bottom>available)
   std::fprintf(stderr,"Diagnostic label %d needs %ld pixels, has %ld\n",id,measured.bottom,available);
  assert(measured.bottom<=available);
 }
 HWND hint=GetDlgItem(dialog,115),destination=GetDlgItem(dialog,116);
 assert(hint&&destination);
 RECT hintBounds{},destinationBounds{};
 assert(GetWindowRect(hint,&hintBounds)&&GetWindowRect(destination,&destinationBounds));
 assert(reportBounds.bottom<=hintBounds.top&&hintBounds.bottom<=destinationBounds.top);
 wchar_t explanation[128]{},url[128]{};
 GetWindowTextW(hint,explanation,128);
 assert(std::wstring(explanation)==(english
  ?L"Clicking “Report a bug” opens the displayed URL."
  :L"Ein Klick auf „Fehler melden“ öffnet die angegebene URL."));
 GetWindowTextW(destination,url,128);
 assert(std::wstring(url)==L"https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml");
 assert((GetWindowLongPtrW(destination,GWL_STYLE)&(ES_MULTILINE|ES_READONLY|WS_TABSTOP))
     ==(ES_MULTILINE|ES_READONLY|WS_TABSTOP));
 RECT urlClient{};
 GetClientRect(destination,&urlClient);
 HDC urlDc=GetDC(destination);
 auto urlFont=reinterpret_cast<HFONT>(SendMessageW(destination,WM_GETFONT,0,0));
 HGDIOBJ original=SelectObject(urlDc,urlFont);
 TEXTMETRICW metrics{};
 assert(GetTextMetricsW(urlDc,&metrics));
 SelectObject(urlDc,original);
 ReleaseDC(destination,urlDc);
 assert(SendMessageW(destination,EM_GETLINECOUNT,0,0)*metrics.tmHeight<=urlClient.bottom);
}
void CALLBACK checkDiagnosticScaling(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=findSettings();
 if(!dialog)return;
 KillTimer(nullptr,timer);
 for(UINT dpi:{96u,120u,144u,192u}){
  RECT anchor{};
  GetWindowRect(dialog,&anchor);
  SendMessageW(dialog,WM_DPICHANGED,MAKEWPARAM(dpi,dpi),reinterpret_cast<LPARAM>(&anchor));
  checkDiagnosticSection(dialog);
 }
 PostMessageW(dialog,WM_CLOSE,0,0);
}
struct Search { HWND owner; HWND tooltip=nullptr; };
BOOL CALLBACK findTooltip(HWND h,LPARAM p){auto& s=*reinterpret_cast<Search*>(p);wchar_t name[80]{};GetClassNameW(h,name,80);if(std::wstring(name)==TOOLTIPS_CLASSW && GetWindow(h,GW_OWNER)==s.owner){s.tooltip=h;return FALSE;}return TRUE;}
std::wstring tipText(HWND tooltip,HWND dialog,int id){wchar_t text[512]{};TOOLINFOW t{};t.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));t.uFlags=TTF_IDISHWND;t.hwnd=dialog;t.uId=reinterpret_cast<UINT_PTR>(GetDlgItem(dialog,id));t.lpszText=text;SendMessageW(tooltip,TTM_GETTEXTW,0,reinterpret_cast<LPARAM>(&t));return text;}
void CALLBACK check(HWND,UINT,UINT_PTR timer,DWORD){HWND dialog=findSettings();if(!dialog)return;KillTimer(nullptr,timer);Search search{dialog};EnumThreadWindows(GetCurrentThreadId(),findTooltip,reinterpret_cast<LPARAM>(&search));assert(search.tooltip);checkDiagnosticSection(dialog);assert(SendDlgItemMessageW(dialog,102,CB_GETCOUNT,0,0)==2);assert(!GetDlgItem(dialog,222)&&!GetDlgItem(dialog,223));const wchar_t* de[]={L"Startposition: links",L"Startposition: rechts"};const wchar_t* en[]={L"Start position: left",L"Start position: right"};for(int i=0;i<2;i++){wchar_t choice[16]{};SendDlgItemMessageW(dialog,102,CB_GETLBTEXT,i,reinterpret_cast<LPARAM>(choice));assert(std::wstring(choice)==(english?(i?L"Right":L"Left"):(i?L"Rechts":L"Links")));assert(tipText(search.tooltip,dialog,220+i)==(english?en[i]:de[i]));}if(GetDlgItem(dialog,200)){auto text=tipText(search.tooltip,dialog,200);assert(text.find(english?L"Launcher monitor 1":L"Launcher-Monitor 1")!=std::wstring::npos);}for(int id:{101,102,104,103,105,106,107,112,220,221}){HWND control=GetDlgItem(dialog,id);assert(control);SendMessageW(control,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(GetPropW(control,L"CS2SettingsHover"));SendMessageW(control,WM_MOUSELEAVE,0,0);assert(!GetPropW(control,L"CS2SettingsHover"));EnableWindow(control,FALSE);SendMessageW(control,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(!GetPropW(control,L"CS2SettingsHover"));EnableWindow(control,TRUE);}verified=true;PostMessageW(dialog,WM_CLOSE,0,0);}
void CALLBACK checkPositionButtons(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=findSettings();
 if(!dialog)return;
 KillTimer(nullptr,timer);
 assert(SendDlgItemMessageW(dialog,102,CB_GETCURSEL,0,0)==1);
 for(int i=0;i<2;++i){
  assert(GetDlgItem(dialog,220+i));
  SendMessageW(dialog,WM_COMMAND,220+i,0);
  assert(SendDlgItemMessageW(dialog,102,CB_GETCURSEL,0,0)==i);
 }
 for(int i=0;i<6&&GetDlgItem(dialog,200+i);++i){
  SendMessageW(dialog,WM_COMMAND,200+i,0);
  assert(SendDlgItemMessageW(dialog,101,CB_GETCURSEL,0,0)==i);
 }
 SendMessageW(dialog,WM_COMMAND,106,0);
}
int profileTransfers=0;
void captureTransfer(HWND owner,settingsdialog::ProfileTransfer action){
 assert(owner==findSettings());
 assert(action==(profileTransfers==0?settingsdialog::ProfileTransfer::Export:settingsdialog::ProfileTransfer::Import));
 ++profileTransfers;
}
void CALLBACK checkProfileTransfers(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=findSettings();
 if(!dialog)return;
 KillTimer(nullptr,timer);
 assert(GetDlgItem(dialog,117)&&GetDlgItem(dialog,118));
 SendMessageW(dialog,WM_COMMAND,117,0);
 SendMessageW(dialog,WM_COMMAND,118,0);
 assert(profileTransfers==2&&IsWindow(dialog));
 PostMessageW(dialog,WM_CLOSE,0,0);
}
void CALLBACK checkPausedUpdates(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=findSettings();
 if(!dialog)return;
 KillTimer(nullptr,timer);
 assert(!GetDlgItem(dialog,110)&&!GetDlgItem(dialog,111));
 SendMessageW(dialog,WM_COMMAND,110,0);
 assert(IsWindow(dialog));
 SendMessageW(dialog,WM_COMMAND,106,0);
}

void CALLBACK checkUpdateOptions(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=findSettings();
 if(!dialog)return;
 KillTimer(nullptr,timer);
 HWND button=GetDlgItem(dialog,110),automatic=GetDlgItem(dialog,111);
 assert(button&&automatic);
 assert(SendMessageW(automatic,BM_GETCHECK,0,0)==BST_UNCHECKED);
 SendMessageW(automatic,BM_SETCHECK,BST_CHECKED,0);
 SendMessageW(dialog,WM_COMMAND,updateAction,0);
}

void CALLBACK checkCardLayout(HWND,UINT,UINT_PTR timer,DWORD){
 HWND dialog=findSettings();
 if(!dialog)return;
 KillTimer(nullptr,timer);
 for(UINT dpi:{96u,120u,144u,192u}){
  RECT anchor{};
  GetWindowRect(dialog,&anchor);
  SendMessageW(dialog,WM_DPICHANGED,MAKEWPARAM(dpi,dpi),reinterpret_cast<LPARAM>(&anchor));
  LONG lastBottom=0;
  for(int id:{119,120,121,123,124,125}){
   const auto heading=GetDlgItem(dialog,id);
   RECT bounds{};
   assert(heading&&GetWindowRect(heading,&bounds));
   assert(id==119||lastBottom<bounds.top);
   lastBottom=bounds.bottom;
   HDC dc=GetDC(heading);
   assert(dc);
   SendMessageW(dialog,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(dc),reinterpret_cast<LPARAM>(heading));
   assert(GetBkColor(dc)==modal::cardBackground&&GetTextColor(dc)==modal::sectionAccent);
   ReleaseDC(heading,dc);
  }
  RECT client{};
  GetClientRect(dialog,&client);
  SendMessageW(dialog,WM_VSCROLL,SB_BOTTOM,0);
  SendMessageW(dialog,WM_HSCROLL,SB_RIGHT,0);
  for(int id:{106,107}){
   RECT bounds{};
   assert(GetWindowRect(GetDlgItem(dialog,id),&bounds));
   MapWindowPoints(nullptr,dialog,reinterpret_cast<POINT*>(&bounds),2);
   assert(bounds.top>=0&&bounds.bottom<=client.bottom&&bounds.right<=client.right);
  }
 }
 PostMessageW(dialog,WM_CLOSE,0,0);
}

}
int main(){INITCOMMONCONTROLSEX init{sizeof(init),ICC_WIN95_CLASSES};assert(InitCommonControlsEx(&init));HWND owner=CreateWindowExW(0,L"STATIC",L"",WS_OVERLAPPEDWINDOW,0,0,200,100,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(owner);for(int language=0;language<2;language++){english=language!=0;verified=false;profiles::Settings settings;settings.language=english?L"en":L"de";bool autostart=false;assert(SetTimer(nullptr,0,20,check));settingsdialog::show(owner,settings,autostart);assert(verified);}for(int action:{110,106,IDCANCEL}){
 updateAction=action;
 profiles::Settings settings;
 bool autostart=false,requested=false;
 assert(SetTimer(nullptr,0,20,checkUpdateOptions));
 assert(settingsdialog::show(owner,settings,autostart,nullptr,&requested)==(action==106));
 assert(requested==(action==110));
 assert(settings.automaticUpdates==(action==106));
 assert(IsWindowEnabled(owner));
 }
 for(const wchar_t* language:{L"de",L"en"}){
  english=std::wstring(language)==L"en";
  profiles::Settings settings;
  settings.language=language;
  bool autostart=false;
  assert(SetTimer(nullptr,0,20,checkDiagnosticScaling));
  assert(!settingsdialog::show(owner,settings,autostart));
 }
 profiles::Settings paused;
 paused.automaticUpdates=true;
 bool autostart=false;
 assert(SetTimer(nullptr,0,20,checkPausedUpdates));
 assert(settingsdialog::show(owner,paused,autostart));
 assert(paused.automaticUpdates);

 profiles::Settings transfer;
 assert(SetTimer(nullptr,0,20,checkProfileTransfers));
 assert(!settingsdialog::show(owner,transfer,autostart,nullptr,nullptr,captureTransfer));
 assert(profileTransfers==2);
 bool requested=false;
 assert(SetTimer(nullptr,0,20,checkCardLayout));
 assert(!settingsdialog::show(owner,transfer,autostart,nullptr,&requested,captureTransfer));
 assert(!requested&&profileTransfers==2);

 profiles::Settings positions;
 positions.corner=L"BottomRight";
 assert(SetTimer(nullptr,0,20,checkPositionButtons));
 assert(settingsdialog::show(owner,positions,autostart));
 assert(positions.corner==L"TopRight");
 DestroyWindow(owner);}
