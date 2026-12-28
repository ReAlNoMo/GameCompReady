#include "SettingsDialog.h"
#include "ControlFocus.h"
#include "UiIcons.h"
#include "ModalLayout.h"
#include <windows.h>
#include <dwmapi.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
namespace settingsdialog { namespace {
constexpr int Monitor=101, Position=102, Tray=103, Language=104, Auto=105, Save=106, Cancel=107, Export=108, ExitAfter=109, CheckUpdates=110, AutoUpdates=111, ReportBug=112, DiagnosticDetails=113, DiagnosticPrivacy=114, ReportDestinationHint=115, ReportDestination=116, ExportProfiles=117, ImportProfiles=118, MonitorButton=200, PositionButton=220;
constexpr wchar_t const* positionIds[]={L"TopLeft",L"TopRight"};
constexpr int positionCount=static_cast<int>(std::size(positionIds));
constexpr int MonitorHeading=119,PositionHeading=120,BehaviorHeading=121,LanguageHeading=122,
 DiagnosticsHeading=123,UpdatesHeading=124,ProfilesHeading=125;
constexpr int contentWidth=560,margin=20,cardWidth=520,cardPadding=12,cardGap=12;
constexpr int inside=margin+cardPadding,insideWidth=cardWidth-2*cardPadding;
constexpr int columnWidth=(insideWidth-cardGap)/2,secondColumn=inside+columnWidth+cardGap;
constexpr int monitorTop=20,monitorHeight=204,behaviorTop=monitorTop+monitorHeight+cardGap,behaviorHeight=136;
constexpr int diagnosticsTop=behaviorTop+behaviorHeight+cardGap,diagnosticsHeight=282;
constexpr int updatesHeight=116,profilesHeight=84,footerHeight=36;
constexpr wchar_t bugReportUrl[]=L"https://github.com/ReAlNoMo/GameCompReady/issues/new?template=problem-report.yml";
bool isHeading(int id) {
 return id>=MonitorHeading&&id<=ProfilesHeading;
}
struct Dialog { HWND owner=nullptr; modal::Layout layout{contentWidth,0}; void (*exportDiagnostics)(HWND)=nullptr; profiles::Settings value; bool autostart=false,accepted=false,updatesRequested=false,updatesAvailable=false; HWND window=nullptr,tooltip=nullptr; UINT dpi=96; HFONT font=nullptr,bold=nullptr; HBRUSH bg=nullptr,cardBrush=nullptr; HPEN cardPen=nullptr; std::vector<std::wstring> monitors,labels; std::vector<RECT> bounds; std::array<std::wstring,10> tips;
 void (*transferProfiles)(HWND, ProfileTransfer)=nullptr;
 int updatesTop() const { return diagnosticsTop+diagnosticsHeight+cardGap; }
 int profilesTop() const { return updatesTop()+(updatesAvailable?updatesHeight+cardGap:0); }
 int footerTop() const { return profilesTop()+(transferProfiles?profilesHeight+cardGap:0); }
 int height() const { return footerTop()+footerHeight+margin; }
};
constexpr wchar_t hoverProperty[]=L"CS2SettingsHover";
LRESULT CALLBACK hoverProc(HWND h,UINT message,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
 if(message==WM_MOUSEMOVE && IsWindowEnabled(h)){if(!GetPropW(h,hoverProperty)){SetPropW(h,hoverProperty,reinterpret_cast<HANDLE>(1));TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE,h,0};TrackMouseEvent(&event);InvalidateRect(h,nullptr,FALSE);}}
 if((message==WM_MOUSELEAVE||(message==WM_ENABLE&&!wp))&&RemovePropW(h,hoverProperty))
  InvalidateRect(h,nullptr,FALSE);
 if(message==WM_NCDESTROY){RemovePropW(h,hoverProperty);RemoveWindowSubclass(h,hoverProc,id);}
 int controlId=GetDlgCtrlID(h);
 if(message==WM_SETFOCUS||message==WM_KILLFOCUS||message==WM_UPDATEUISTATE)InvalidateRect(h,nullptr,FALSE);
 if(message==WM_ERASEBKGND&&(controlId==Tray||controlId==Auto||controlId==ExitAfter||controlId==AutoUpdates))return 1;
 if(message==WM_PAINT&&(controlId==Tray||controlId==Auto||controlId==ExitAfter||controlId==AutoUpdates)){PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);HBRUSH bg=CreateSolidBrush(modal::cardBackground);FillRect(dc,&r,bg);DeleteObject(bg);int side=MulDiv(16,GetDpiForWindow(h),96);RECT box{1,(r.bottom-side)/2,1+side,(r.bottom+side)/2};bool checked=SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;HBRUSH fill=CreateSolidBrush(checked?RGB(255,157,60):RGB(30,33,38));HPEN pen=CreatePen(PS_SOLID,1,GetPropW(h,hoverProperty)?RGB(255,157,60):RGB(115,125,135));HGDIOBJ ob=SelectObject(dc,fill),op=SelectObject(dc,pen);RoundRect(dc,box.left,box.top,box.right,box.bottom,MulDiv(5,GetDpiForWindow(h),96),MulDiv(5,GetDpiForWindow(h),96));SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(fill);DeleteObject(pen);if(checked)uiicons::draw(dc,box,GetDpiForWindow(h),uiicons::Icon::Check,RGB(20,20,20),14);wchar_t text[256]{};GetWindowTextW(h,text,256);r.left=box.right+MulDiv(9,GetDpiForWindow(h),96);HFONT f=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));HGDIOBJ old=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(235,237,240));DrawTextW(dc,text,-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE);if(controlfocus::visible(h)){GetClientRect(h,&r);controlfocus::draw(dc,r,GetDpiForWindow(h));}SelectObject(dc,old);EndPaint(h,&ps);return 0;}
 LRESULT result=DefSubclassProc(h,message,wp,lp);
 if((controlId==Tray||controlId==Auto||controlId==ExitAfter||controlId==AutoUpdates)&&(message==BM_SETCHECK||message==WM_ENABLE))InvalidateRect(h,nullptr,FALSE);
 if(message==WM_PAINT&&(controlId==Monitor||controlId==Position||controlId==Language)){HDC dc=GetDC(h);if(dc){RECT r{};GetClientRect(h,&r);HBRUSH bg=CreateSolidBrush(modal::cardBackground);FillRect(dc,&r,bg);DeleteObject(bg);HBRUSH fill=CreateSolidBrush(RGB(17,19,22));HPEN pen=CreatePen(PS_SOLID,1,GetPropW(h,hoverProperty)?RGB(255,157,60):RGB(72,79,88));HGDIOBJ ob=SelectObject(dc,fill),op=SelectObject(dc,pen);RoundRect(dc,r.left,r.top,r.right,r.bottom,MulDiv(7,GetDpiForWindow(h),96),MulDiv(7,GetDpiForWindow(h),96));SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(fill);DeleteObject(pen);const UINT dpi=GetDpiForWindow(h);r.left+=MulDiv(8,dpi,96);r.right-=MulDiv(24,dpi,96);wchar_t value[512]{};GetWindowTextW(h,value,512);HFONT f=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));HGDIOBJ old=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(235,237,240));DrawTextW(dc,value,-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);SelectObject(dc,old);GetClientRect(h,&r);RECT arrow{r.right-MulDiv(22,dpi,96),r.top,r.right-MulDiv(3,dpi,96),r.bottom};uiicons::draw(dc,arrow,dpi,uiicons::Icon::ChevronDown,IsWindowEnabled(h)?RGB(165,175,185):RGB(119,129,139),14);if(controlfocus::visible(h))controlfocus::draw(dc,r,dpi);ReleaseDC(h,dc);}}
 return result;
}
void addTip(Dialog* d,HWND child,size_t index,const std::wstring& text){if(!d->tooltip||!child||index>=d->tips.size())return;d->tips[index]=text;TOOLINFOW tip{};tip.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));tip.uFlags=TTF_IDISHWND|TTF_SUBCLASS;tip.hwnd=d->window;tip.uId=reinterpret_cast<UINT_PTR>(child);tip.lpszText=const_cast<wchar_t*>(d->tips[index].c_str());SendMessageW(d->tooltip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tip));SetWindowSubclass(child,hoverProc,1,0);}
int scale(const Dialog* d,int n){return MulDiv(n,static_cast<int>(d->dpi),96);}

void drawPositionButton(const Dialog* dialog, const DRAWITEMSTRUCT& item, bool monitor,
                        int index, bool selected) {
 const HDC dc = item.hDC;
 const RECT bounds = item.rcItem;
 const bool disabled = (item.itemState & ODS_DISABLED) || !IsWindowEnabled(item.hwndItem);
 const bool hovered = !disabled && GetPropW(item.hwndItem, hoverProperty);
 const bool pressed = !disabled && (item.itemState & ODS_SELECTED);
 const COLORREF background = disabled ? RGB(34, 37, 43)
     : pressed ? RGB(60, 66, 75) : selected ? RGB(60, 43, 30) : RGB(39, 44, 52);
 const COLORREF border = disabled ? RGB(53, 58, 66)
     : hovered ? RGB(255, 159, 69) : selected ? RGB(187, 103, 34) : RGB(65, 72, 82);
 const COLORREF outline = disabled ? RGB(119, 129, 139)
     : selected || hovered ? RGB(255, 190, 125) : RGB(165, 175, 185);
 const COLORREF detail = disabled ? outline
     : selected || hovered ? RGB(255, 159, 69) : RGB(235, 237, 240);

 const int saved = SaveDC(dc);
 if (!saved) return;
 FillRect(dc, &bounds, dialog->cardBrush);
 HBRUSH fill = CreateSolidBrush(background);
 HPEN edge = CreatePen(PS_SOLID, scale(dialog, 1), border);
 HPEN frame = CreatePen(PS_SOLID, scale(dialog, 1), outline);
 SelectObject(dc, fill);
 SelectObject(dc, edge);
 RoundRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom,
           scale(dialog, 8), scale(dialog, 8));

 SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
 SelectObject(dc, frame);
 const int centerX = (bounds.left + bounds.right) / 2;
 const int centerY = (bounds.top + bounds.bottom) / 2;
 HFONT compactNumber = nullptr;
 if (monitor) {
  const bool compact = bounds.bottom - bounds.top < scale(dialog, 26);
  const int margin = scale(dialog, compact ? 2 : 4);
  const int stand = scale(dialog, compact ? 3 : 5);
  RECT screen = bounds;
  InflateRect(&screen, -margin, -margin);
  screen.bottom -= stand;
  RoundRect(dc, screen.left, screen.top, screen.right, screen.bottom,
            scale(dialog, 4), scale(dialog, 4));
  const int foot = screen.bottom + stand - scale(dialog, 1);
  const int footHalfWidth = scale(dialog, compact ? 3 : 6);
  MoveToEx(dc, centerX, screen.bottom - scale(dialog, 1), nullptr);
  LineTo(dc, centerX, foot);
  MoveToEx(dc, centerX - footHalfWidth, foot, nullptr);
  LineTo(dc, centerX + footHalfWidth + 1, foot);

  if (compact) {
   compactNumber = CreateFontW(-scale(dialog, 10), 0, 0, 0, FW_BOLD, FALSE, FALSE,
                              FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
  }
  SelectObject(dc, compactNumber ? compactNumber : dialog->bold);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, detail);
  const wchar_t number[]{static_cast<wchar_t>(L'1' + index), L'\0'};
  DrawTextW(dc, number, 1, &screen, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
 } else {
  const RECT screen{centerX - scale(dialog, 12), centerY - scale(dialog, 9),
                    centerX + scale(dialog, 12), centerY + scale(dialog, 9)};
  RoundRect(dc, screen.left, screen.top, screen.right, screen.bottom,
            scale(dialog, 5), scale(dialog, 5));

  const int inset=scale(dialog,3),stripeWidth=scale(dialog,5);
  const int x=index==0?screen.left+inset:screen.right-inset-stripeWidth;
  const RECT stripe{x,screen.top+inset,x+stripeWidth,screen.bottom-inset};
  SetDCBrushColor(dc,detail);
  FillRect(dc,&stripe,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
 }

 if (controlfocus::visible(item)) controlfocus::draw(dc, bounds, dialog->dpi);
 RestoreDC(dc, saved);
 if (compactNumber) DeleteObject(compactNumber);
 DeleteObject(frame);
 DeleteObject(edge);
 DeleteObject(fill);
}
BOOL CALLBACK enumerate(HMONITOR monitor,HDC,LPRECT,LPARAM data){auto* d=reinterpret_cast<Dialog*>(data);MONITORINFOEXW info{};info.cbSize=sizeof(info);if(GetMonitorInfoW(monitor,&info)){DISPLAY_DEVICEW device{};device.cb=sizeof(device);std::wstring id;for(DWORD i=0;EnumDisplayDevicesW(info.szDevice,i,&device,1);++i){if((device.StateFlags&DISPLAY_DEVICE_ACTIVE)&&device.DeviceID[0]){id=device.DeviceID;break;}device={};device.cb=sizeof(device);}d->monitors.push_back(id.empty()?std::wstring(L"logical:")+info.szDevice:id);d->bounds.push_back(info.rcMonitor);d->labels.push_back(std::wstring(info.szDevice)+((info.dwFlags&MONITORINFOF_PRIMARY)?L" • Primary / Hauptbildschirm":L""));}return TRUE;}
HWND control(Dialog* d,const wchar_t* type,const wchar_t* text,DWORD style,int id,int x,int y,int width,int height){HWND h=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,scale(d,x),scale(d,y),scale(d,width),scale(d,height),d->window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(d->window,GWLP_HINSTANCE)),nullptr);SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(isHeading(id)?d->bold:d->font),FALSE);d->layout.add(h,x,y,width,height);return h;}
void redraw(HWND w, int first, int count) {
 for (int i = 0; i < count; ++i) {
  if (HWND button = GetDlgItem(w, first + i)) InvalidateRect(button, nullptr, FALSE);
 }
}
void setFonts(HWND window,Dialog& dialog){
 HFONT font=CreateFontW(-scale(&dialog,14),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HFONT bold=CreateFontW(-scale(&dialog,14),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 if(!font||!bold){if(font)DeleteObject(font);if(bold)DeleteObject(bold);return;}
 for(HWND child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
  SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(isHeading(GetDlgCtrlID(child))?bold:font),FALSE);
 }
 if(dialog.font)DeleteObject(dialog.font);
 if(dialog.bold)DeleteObject(dialog.bold);
 dialog.font=font;
 dialog.bold=bold;
}
void drawCards(HDC dc,const Dialog& dialog){
 const auto brush=SelectObject(dc,dialog.cardBrush),pen=SelectObject(dc,dialog.cardPen);
 const int radius=scale(&dialog,8);
 auto card=[&](int top,int height){
  const auto bounds=dialog.layout.viewportRect({margin,top,margin+cardWidth,top+height});
  RoundRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,radius,radius);
 };
 card(monitorTop,monitorHeight);
 card(behaviorTop,behaviorHeight);
 card(diagnosticsTop,diagnosticsHeight);
 if(dialog.updatesAvailable)card(dialog.updatesTop(),updatesHeight);
 if(dialog.transferProfiles)card(dialog.profilesTop(),profilesHeight);
 const auto horizontal=dialog.layout.viewportRect({inside,monitorTop+124,inside+insideWidth,monitorTop+124});
 MoveToEx(dc,horizontal.left,horizontal.top,nullptr);
 LineTo(dc,horizontal.right,horizontal.top);
 const auto vertical=dialog.layout.viewportRect({inside+282,behaviorTop+12,inside+282,behaviorTop+behaviorHeight-12});
 MoveToEx(dc,vertical.left,vertical.top,nullptr);
 LineTo(dc,vertical.left,vertical.bottom);
 SelectObject(dc,pen);
 SelectObject(dc,brush);
}
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){auto* d=reinterpret_cast<Dialog*>(GetWindowLongPtrW(w,GWLP_USERDATA));if(m==WM_NCCREATE){d=static_cast<Dialog*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(d));d->window=w;}if(!d)return DefWindowProcW(w,m,wp,lp);bool en=d->value.language==L"en";switch(m){
case WM_CREATE:{d->bg=CreateSolidBrush(modal::windowBackground);
 d->cardBrush=CreateSolidBrush(modal::cardBackground);
 d->cardPen=CreatePen(PS_SOLID,1,modal::cardBorder);
 setFonts(w,*d);EnumDisplayMonitors(nullptr,nullptr,enumerate,reinterpret_cast<LPARAM>(d));
control(d,L"STATIC",en?L"Launcher Monitor":L"Monitor des Launchers",0,MonitorHeading,inside,monitorTop+12,insideWidth,22);
auto box=control(d,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,Monitor,inside,monitorTop+38,insideWidth,250);int selected=-1;for(size_t i=0;i<d->monitors.size();++i){std::wstring title=L"Monitor "+std::to_wstring(i+1)+L"  ("+d->labels[i]+L")";SendMessageW(box,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(title.c_str()));if(_wcsicmp(d->monitors[i].c_str(),d->value.monitor.c_str())==0)selected=static_cast<int>(i);}SendMessageW(box,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(en?L"Primary monitor (fallback)":L"Hauptmonitor (Rückfall)"));if(selected<0)selected=static_cast<int>(d->monitors.size());SendMessageW(box,CB_SETCURSEL,selected,0);
if(!d->bounds.empty()){
 RECT desktop=d->bounds.front();
 for(const auto& monitor:d->bounds)UnionRect(&desktop,&desktop,&monitor);
 const double factor=std::min(static_cast<double>(insideWidth-4)/std::max<LONG>(1,desktop.right-desktop.left),
                              40.0/std::max<LONG>(1,desktop.bottom-desktop.top));
 std::vector<RECT> preview;
 bool overlap=false;
 for(size_t i=0;i<std::min<size_t>(6,d->bounds.size());++i){
  const auto& r=d->bounds[i];
  const int x=inside+static_cast<int>((r.left-desktop.left)*factor);
  const int y=monitorTop+76+static_cast<int>((r.top-desktop.top)*factor);
  RECT tile{x,y,x+std::max(20,static_cast<int>((r.right-r.left)*factor)-2),
                y+std::max(17,static_cast<int>((r.bottom-r.top)*factor)-2)};
  for(const auto& other:preview){RECT intersection{};if(IntersectRect(&intersection,&tile,&other))overlap=true;}
  preview.push_back(tile);
 }
 for(size_t i=0;i<preview.size();++i){
  const int x=inside+static_cast<int>(i)*49;
  const int y=monitorTop+76;
  const RECT tile=overlap?RECT{x,y,x+42,y+32}:preview[i];
  std::wstring label=std::to_wstring(i+1);
  control(d,L"BUTTON",label.c_str(),BS_OWNERDRAW|WS_TABSTOP,MonitorButton+static_cast<int>(i),
          tile.left,tile.top,tile.right-tile.left,tile.bottom-tile.top);
 }
}
control(d,L"STATIC",en?L"Starting Position":L"Startposition",0,PositionHeading,inside,monitorTop+134,220,22);
auto position=control(d,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,Position,inside,monitorTop+161,200,86);
const wchar_t* names[]={en?L"Left":L"Links",en?L"Right":L"Rechts"};
for(int i=0;i<positionCount;++i){
 SendMessageW(position,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(names[i]));
 control(d,L"BUTTON",names[i],BS_OWNERDRAW|WS_TABSTOP,PositionButton+i,inside+216+i*49,monitorTop+158,42,32);
}
const bool savedRight=d->value.corner==L"TopRight"||d->value.corner==L"BottomRight";
SendMessageW(position,CB_SETCURSEL,savedRight?1:0,0);
control(d,L"STATIC",en?L"Launcher Behavior":L"Verhalten",0,BehaviorHeading,inside,behaviorTop+12,270,22);
auto tray=control(d,L"BUTTON",en?L"Minimize to system tray":L"Im Infobereich minimieren",
 BS_AUTOCHECKBOX|WS_TABSTOP,Tray,inside,behaviorTop+38,270,25);
SendMessageW(tray,BM_SETCHECK,d->value.minimize==L"Tray"?BST_CHECKED:BST_UNCHECKED,0);
auto autoBox=control(d,L"BUTTON",en?L"Start with Windows":L"Mit Windows starten",
 BS_AUTOCHECKBOX|WS_TABSTOP,Auto,inside,behaviorTop+68,270,25);
SendMessageW(autoBox,BM_SETCHECK,d->autostart?BST_CHECKED:BST_UNCHECKED,0);
auto exitBox=control(d,L"BUTTON",en?L"Exit after successful launch":L"Nach erfolgreichem Start beenden",
 BS_AUTOCHECKBOX|WS_TABSTOP,ExitAfter,inside,behaviorTop+98,270,25);
SendMessageW(exitBox,BM_SETCHECK,d->value.exitAfterLaunch?BST_CHECKED:BST_UNCHECKED,0);
constexpr int languageLeft=inside+294,languageWidth=insideWidth-294;
control(d,L"STATIC",en?L"Language":L"Sprache",0,LanguageHeading,languageLeft,behaviorTop+12,languageWidth,22);
auto lang=control(d,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,Language,languageLeft,behaviorTop+38,languageWidth,86);
SendMessageW(lang,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Deutsch"));
SendMessageW(lang,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"English"));
SendMessageW(lang,CB_SETCURSEL,en?1:0,0);
control(d,L"STATIC",en?L"Diagnostics":L"Diagnose",0,DiagnosticsHeading,inside,diagnosticsTop+12,insideWidth,22);
control(d,L"STATIC",en
 ?L"The report helps diagnose launch, detection and display problems. It includes GameCompReady and Windows versions, hardware and display details, driver versions, detected and selected apps, and launch events and error codes."
 :L"Der Bericht hilft bei Start-, Erkennungs- und Anzeigeproblemen. Er enthält GameCompReady- und Windows-Versionen, Hardware- und Anzeigedaten, Treiberversionen, erkannte und ausgewählte Programme sowie Startereignisse und Fehlercodes.",
 SS_NOPREFIX,DiagnosticDetails,inside,diagnosticsTop+38,insideWidth,84);
control(d,L"STATIC",en
 ?L"The JSON stays on this PC. Only share relevant lines on GitHub."
 :L"Die JSON-Datei bleibt lokal. Teile auf GitHub nur relevante Zeilen.",
 SS_NOPREFIX,DiagnosticPrivacy,inside,diagnosticsTop+126,insideWidth,26);
control(d,L"BUTTON",en?L"Export diagnostics":L"Diagnose exportieren",BS_OWNERDRAW|WS_TABSTOP,Export,inside,diagnosticsTop+156,columnWidth,32);
control(d,L"BUTTON",en?L"Report a bug":L"Fehler melden",BS_OWNERDRAW|WS_TABSTOP,ReportBug,secondColumn,diagnosticsTop+156,columnWidth,32);
control(d,L"STATIC",en
 ?L"Clicking “Report a bug” opens the displayed URL."
 :L"Ein Klick auf „Fehler melden“ öffnet die angegebene URL.",
 SS_NOPREFIX,ReportDestinationHint,inside,diagnosticsTop+196,insideWidth,26);
auto destination=control(d,L"EDIT",bugReportUrl,ES_MULTILINE|ES_READONLY|WS_TABSTOP,
                         ReportDestination,inside,diagnosticsTop+224,insideWidth,46);
SendMessageW(destination,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,0);
if(d->updatesAvailable){
 const int top=d->updatesTop();
 control(d,L"STATIC",L"Updates",0,UpdatesHeading,inside,top+12,insideWidth,22);
 auto automatic=control(d,L"BUTTON",en?L"Install verified updates automatically":L"Geprüfte Updates automatisch installieren",
  BS_AUTOCHECKBOX|WS_TABSTOP,AutoUpdates,inside,top+38,insideWidth,25);
 SendMessageW(automatic,BM_SETCHECK,d->value.automaticUpdates?BST_CHECKED:BST_UNCHECKED,0);
 control(d,L"BUTTON",en?L"Check for updates":L"Nach Updates suchen",BS_OWNERDRAW|WS_TABSTOP,CheckUpdates,inside,top+70,columnWidth,32);
}
if(d->transferProfiles){
 const int top=d->profilesTop();
 control(d,L"STATIC",en?L"Profiles":L"Profile",0,ProfilesHeading,inside,top+12,insideWidth,22);
 control(d,L"BUTTON",en?L"Export all profiles":L"Alle Profile exportieren",BS_OWNERDRAW|WS_TABSTOP,ExportProfiles,inside,top+38,columnWidth,32);
 control(d,L"BUTTON",en?L"Import profiles":L"Profile importieren",BS_OWNERDRAW|WS_TABSTOP,ImportProfiles,secondColumn,top+38,columnWidth,32);
}
control(d,L"BUTTON",en?L"Save":L"Speichern",BS_OWNERDRAW|WS_TABSTOP,Save,contentWidth-margin-212,d->footerTop(),100,footerHeight);
control(d,L"BUTTON",en?L"Cancel":L"Abbrechen",BS_OWNERDRAW|WS_TABSTOP,Cancel,contentWidth-margin-100,d->footerTop(),100,footerHeight);
d->tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,w,nullptr,reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(w,GWLP_HINSTANCE)),nullptr);
for(size_t i=0;i<d->monitors.size()&&i<6;++i)addTip(d,GetDlgItem(w,MonitorButton+static_cast<int>(i)),i,(en?L"Launcher monitor ":L"Launcher-Monitor ")+std::to_wstring(i+1)+L" ("+d->labels[i]+L")");
const wchar_t* positionDe[]={L"Startposition: links",L"Startposition: rechts"};const wchar_t* positionEn[]={L"Start position: left",L"Start position: right"};for(int i=0;i<positionCount;++i)addTip(d,GetDlgItem(w,PositionButton+i),6+static_cast<size_t>(i),en?positionEn[i]:positionDe[i]);for(int id:{Monitor,Position,Language,Tray,Auto,ExitAfter,Save,Cancel,Export,ReportBug,CheckUpdates,AutoUpdates,ExportProfiles,ImportProfiles}){HWND child=GetDlgItem(w,id);if(child)SetWindowSubclass(child,hoverProc,1,0);}d->layout.update(w,d->dpi);return 0;}
case WM_DPICHANGED:{
 d->dpi=HIWORD(wp);
 modal::resize(w,modal::place(d->owner,*reinterpret_cast<RECT*>(lp),contentWidth,d->height(),d->dpi));
 setFonts(w,*d);
 d->layout.update(w,d->dpi);
 d->layout.revealFocus(w);
 return 0;}
case WM_HSCROLL:case WM_VSCROLL:if(!lp){d->layout.scroll(w,m==WM_HSCROLL?SB_HORZ:SB_VERT,wp);return 0;}break;
case WM_MOUSEWHEEL:if(d->layout.wheel(w,wp))return 0;break;
case WM_ERASEBKGND:return 1;
case WM_PAINT:{
 PAINTSTRUCT paint{};
 HDC dc=BeginPaint(w,&paint);
 FillRect(dc,&paint.rcPaint,d->bg);
 drawCards(dc,*d);
 EndPaint(w,&paint);
 return 0;
}
case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{
 HDC dc=reinterpret_cast<HDC>(wp);
 const auto id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));
 SetTextColor(dc,isHeading(id)?modal::sectionAccent:id==DiagnosticPrivacy?RGB(165,175,185):RGB(235,237,240));
 const bool footer=id==Save||id==Cancel;
 SetBkColor(dc,footer?modal::windowBackground:modal::cardBackground);
 return reinterpret_cast<LRESULT>(footer?d->bg:d->cardBrush);
}
case WM_DRAWITEM:{
 auto* it = reinterpret_cast<DRAWITEMSTRUCT*>(lp);
 if (it->CtlType != ODT_BUTTON) return FALSE;
 const bool isMonitor = it->CtlID >= MonitorButton && it->CtlID < MonitorButton + 6;
 const bool isPosition = it->CtlID >= PositionButton && it->CtlID < PositionButton + positionCount;
 if (isMonitor || isPosition) {
  const int index = static_cast<int>(it->CtlID) - (isMonitor ? MonitorButton : PositionButton);
  const bool selected = index == SendDlgItemMessageW(w, isMonitor ? Monitor : Position, CB_GETCURSEL, 0, 0);
  drawPositionButton(d, *it, isMonitor, index, selected);
  return TRUE;
 }
 bool hot=IsWindowEnabled(it->hwndItem) && GetPropW(it->hwndItem,hoverProperty);COLORREF bg=it->CtlID==Save?RGB(255,157,60):RGB(48,53,62);FillRect(it->hDC,&it->rcItem,it->CtlID==Save||it->CtlID==Cancel?d->bg:d->cardBrush);HBRUSH brush=CreateSolidBrush(bg);HPEN edge=CreatePen(PS_SOLID,1,hot?RGB(255,157,60):it->CtlID==Save?RGB(255,157,60):RGB(65,72,82));HGDIOBJ oldBrush=SelectObject(it->hDC,brush),oldEdge=SelectObject(it->hDC,edge);RoundRect(it->hDC,it->rcItem.left,it->rcItem.top,it->rcItem.right,it->rcItem.bottom,scale(d,8),scale(d,8));SelectObject(it->hDC,oldBrush);SelectObject(it->hDC,oldEdge);DeleteObject(brush);DeleteObject(edge);SetBkMode(it->hDC,TRANSPARENT);SetTextColor(it->hDC,it->CtlID==Save?RGB(20,20,20):RGB(240,242,245));wchar_t text[64]{};GetWindowTextW(it->hwndItem,text,64);RECT rect=it->rcItem;DrawTextW(it->hDC,text,-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(controlfocus::visible(*it))controlfocus::draw(it->hDC,it->rcItem,d->dpi,it->CtlID==Save?RGB(35,25,17):RGB(235,237,240));return TRUE;}
case WM_COMMAND:{
 int id=LOWORD(wp);
 if(id==ReportBug&&HIWORD(wp)==BN_CLICKED){
  const auto opened=reinterpret_cast<INT_PTR>(ShellExecuteW(w,L"open",bugReportUrl,nullptr,nullptr,SW_SHOWNORMAL));
  if(opened<=32)MessageBoxW(w,en
   ?L"Windows could not open the bug report URL in your default browser."
   :L"Windows konnte die URL zur Fehlermeldung nicht im Standardbrowser öffnen.",
   en?L"Report a bug":L"Fehler melden",MB_OK|MB_ICONWARNING);
  return 0;
 }
 if((id==ExportProfiles||id==ImportProfiles)&&HIWORD(wp)==BN_CLICKED){
  if(d->transferProfiles)d->transferProfiles(w,id==ExportProfiles?ProfileTransfer::Export:ProfileTransfer::Import);
  return 0;
 }
 if(id==CheckUpdates){if(d->updatesAvailable){d->updatesRequested=true;DestroyWindow(w);}return 0;}if(id==Export){if(d->exportDiagnostics)d->exportDiagnostics(w);return 0;}if(id>=MonitorButton&&id<MonitorButton+6){SendDlgItemMessageW(w,Monitor,CB_SETCURSEL,id-MonitorButton,0);redraw(w,MonitorButton,6);return 0;}if(id==Monitor&&HIWORD(wp)==CBN_SELCHANGE){redraw(w,MonitorButton,6);return 0;}if(id>=PositionButton&&id<PositionButton+positionCount){SendDlgItemMessageW(w,Position,CB_SETCURSEL,id-PositionButton,0);redraw(w,PositionButton,positionCount);return 0;}if(id==Position&&HIWORD(wp)==CBN_SELCHANGE){redraw(w,PositionButton,positionCount);return 0;}if(id==Save){int i=static_cast<int>(SendDlgItemMessageW(w,Monitor,CB_GETCURSEL,0,0));d->value.monitor=i>=0&&static_cast<size_t>(i)<d->monitors.size()?d->monitors[i]:L"";const bool right=SendDlgItemMessageW(w,Position,CB_GETCURSEL,0,0)==1;d->value.corner=positionIds[right?1:0];d->value.minimize=SendDlgItemMessageW(w,Tray,BM_GETCHECK,0,0)==BST_CHECKED?L"Tray":L"Taskbar";d->value.exitAfterLaunch=SendDlgItemMessageW(w,ExitAfter,BM_GETCHECK,0,0)==BST_CHECKED;if(d->updatesAvailable)d->value.automaticUpdates=SendDlgItemMessageW(w,AutoUpdates,BM_GETCHECK,0,0)==BST_CHECKED;d->value.language=SendDlgItemMessageW(w,Language,CB_GETCURSEL,0,0)==1?L"en":L"de";d->autostart=SendDlgItemMessageW(w,Auto,BM_GETCHECK,0,0)==BST_CHECKED;d->accepted=true;DestroyWindow(w);return 0;}if(id==Cancel||id==IDCANCEL){DestroyWindow(w);return 0;}break;}
case WM_CLOSE:DestroyWindow(w);return 0;case WM_DESTROY:DeleteObject(d->font);DeleteObject(d->bold);DeleteObject(d->bg);DeleteObject(d->cardBrush);DeleteObject(d->cardPen);d->font=nullptr;d->bg=nullptr;d->window=nullptr;return 0;}return DefWindowProcW(w,m,wp,lp);}
}
bool show(HWND owner,profiles::Settings& settings,bool& autostart,void (*exportDiagnostics)(HWND),bool* checkUpdates,
          void (*transferProfiles)(HWND, ProfileTransfer)){
 Dialog d;
 d.updatesAvailable=checkUpdates!=nullptr;
 d.transferProfiles=transferProfiles;
 d.layout=modal::Layout(contentWidth,d.height());
 d.owner=owner;
 d.exportDiagnostics=exportDiagnostics;
 d.value=settings;
 d.autostart=autostart;
 d.dpi=GetDpiForWindow(owner);
 if(!d.dpi)d.dpi=96;
 HINSTANCE instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner,GWLP_HINSTANCE));
 WNDCLASSW c{};
 c.lpfnWndProc=proc;
 c.hInstance=instance;
 c.lpszClassName=L"CS2LauncherNativeSettings";
 c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
 RegisterClassW(&c);
 RECT anchor{};
 GetWindowRect(owner,&anchor);
 const auto placement=modal::place(owner,anchor,contentWidth,d.height(),d.dpi);
 const auto& r=placement.bounds;
 HWND window=CreateWindowExW(modal::extendedStyle,c.lpszClassName,settings.language==L"en"?L"Settings":L"Einstellungen",
  placement.style,r.left,r.top,r.right-r.left,r.bottom-r.top,owner,nullptr,instance,&d);
 if(!window)return false;
 HICON icon=reinterpret_cast<HICON>(SendMessageW(owner,WM_GETICON,ICON_SMALL,0));
 if(!icon)icon=reinterpret_cast<HICON>(GetClassLongPtrW(owner,GCLP_HICON));
 SendMessageW(window,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));
 SendMessageW(window,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(icon));
 BOOL dark=TRUE;
 if(FAILED(DwmSetWindowAttribute(window,20,&dark,sizeof(dark))))DwmSetWindowAttribute(window,19,&dark,sizeof(dark));
 modal::run(owner,window,d.layout);
 if(checkUpdates)*checkUpdates=d.updatesRequested;
 if(d.accepted){settings=d.value;autostart=d.autostart;}
 return d.accepted;
}
}
