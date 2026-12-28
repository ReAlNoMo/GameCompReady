#include "LauncherPane.h"

#include "Gui.h"
#include "LauncherGeometry.h"
#include "CheckboxStyle.h"
#include "ControlFocus.h"
#include "UiIcons.h"
#include <algorithm>
#include <commctrl.h>
#include <windowsx.h>
#include <cstring>
#include <cwchar>
namespace gui {
namespace { WNDPROC staticProc=nullptr; LRESULT CALLBACK clickableStatic(HWND h,UINT msg,WPARAM wp,LPARAM lp){ if(msg==WM_NCHITTEST)return HTCLIENT; if(msg==WM_LBUTTONUP){ HWND button=reinterpret_cast<HWND>(GetWindowLongPtrW(h,GWLP_USERDATA)); if(button && IsWindowEnabled(button))SendMessageW(button,BM_CLICK,0,0); return 0;} return CallWindowProcW(staticProc,h,msg,wp,lp);} void enableClick(HWND h,HWND button){SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(button)); auto old=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(h,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(clickableStatic))); if(!staticProc)staticProc=old;} }
namespace {
constexpr int displayHeadingSpace=26, displayAdapterSpace=22;
constexpr int displayDetailsSpace=displayHeadingSpace+displayAdapterSpace;
constexpr int colorEditorLine=27;
constexpr COLORREF colorPanel=RGB(30,33,38);
constexpr COLORREF customCardFill=RGB(35,34,32), customCardBorder=RGB(163,88,25);
constexpr wchar_t resolutionHintEn[]=L"Apply the game resolution to the main display to speed up switching between game and desktop.";
constexpr wchar_t resolutionHintDe[]=L"Spielauflösung auf den Hauptmonitor übernehmen, um den Wechsel zwischen Spiel und Desktop zu beschleunigen.";
constexpr wchar_t colorRequirementEn[]=L"Requires AMD Adrenalin Edition or an NVIDIA graphics driver.";
constexpr wchar_t colorRequirementDe[]=L"Erfordert AMD Adrenalin Edition oder einen NVIDIA-Grafiktreiber.";
constexpr const wchar_t* colorNamesEn[]={L"Color temperature",L"Brightness",L"Hue",L"Contrast",L"Saturation"};
constexpr const wchar_t* colorNamesDe[]={L"Farbtemperatur",L"Helligkeit",L"Farbton",L"Kontrast",L"Sättigung"};
constexpr wchar_t scrollClass[] = L"MiniScripts.CS2Launcher.DarkLogScroll";
WNDPROC logOriginal=nullptr;
WNDPROC nameOriginal=nullptr;
WNDPROC comboOriginal=nullptr;

bool setText(HWND control,const wchar_t* text) {
 const int length=static_cast<int>(wcslen(text));
 if(GetWindowTextLengthW(control)==length){
  std::wstring current(static_cast<size_t>(length)+1,L'\0');
  if(GetWindowTextW(control,current.data(),length+1)==length
      && current.compare(0,length,text)==0)return false;
 }
 return SetWindowTextW(control,text)!=FALSE;
}

void setVisible(HWND control,bool visible) {
 if(control&&((GetWindowLongPtrW(control,GWL_STYLE)&WS_VISIBLE)!=0)!=visible)
  ShowWindow(control,visible?SW_SHOWNA:SW_HIDE);
}
void setEnabled(HWND control,bool enabled) {
 if((IsWindowEnabled(control)!=FALSE)!=enabled)EnableWindow(control,enabled);
}
int colorTicks(const amdgamecolors::Range& range) {
 if(range.step<=0 || range.min>=range.max)return 0;
 return static_cast<int>(std::min<long long>((static_cast<long long>(range.max)-range.min)/range.step,1000000));
}
int colorPosition(const amdgamecolors::Range& range,long long value) {
 const auto clamped=std::clamp(value,static_cast<long long>(range.min),static_cast<long long>(range.max));
 return static_cast<int>(std::min<long long>(colorTicks(range),(clamped-range.min+range.step/2)/range.step));
}
int colorValue(const amdgamecolors::Range& range,int position) {
 return static_cast<int>(range.min+static_cast<long long>(position)*range.step);
}
LRESULT CALLBACK colorTrackProc(HWND track,UINT message,WPARAM wp,LPARAM lp,UINT_PTR subclass,DWORD_PTR){
 if(message==WM_ERASEBKGND)return 1;
 if(message==WM_PAINT){
  PAINTSTRUCT paint{};
  HDC dc=BeginPaint(track,&paint);
  RECT bounds{},channel{},thumb{};
  GetClientRect(track,&bounds);
  SendMessageW(track,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
  SendMessageW(track,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
  const UINT dpi=GetDpiForWindow(track);
  const int centerY=(bounds.top+bounds.bottom)/2;
  const int tip=(thumb.left+thumb.right)/2;
  const int half=std::max(1,MulDiv(2,dpi,96));
  const int knob=std::max(2,MulDiv(4,dpi,96));
  const bool enabled=IsWindowEnabled(track)!=FALSE;
  const auto fill=[&](const RECT& r,COLORREF color){
   HBRUSH brush=CreateSolidBrush(color);FillRect(dc,&r,brush);DeleteObject(brush);
  };
  fill(bounds,colorPanel);
  fill({channel.left,centerY-half,channel.right,centerY+half},RGB(65,72,82));
  if(tip>channel.left)fill({channel.left,centerY-half,tip,centerY+half},enabled?RGB(255,159,69):RGB(118,79,45));
  HBRUSH cap=CreateSolidBrush(enabled?RGB(235,237,240):RGB(130,136,144));
  HGDIOBJ oldBrush=SelectObject(dc,cap),oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
  Ellipse(dc,tip-knob,centerY-knob,tip+knob+1,centerY+knob+1);
  SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(cap);
  if(controlfocus::visible(track))controlfocus::draw(dc,bounds,dpi);
  EndPaint(track,&paint);
  return 0;
 }
 if(message==WM_NCDESTROY)RemoveWindowSubclass(track,colorTrackProc,subclass);
 const auto result=DefSubclassProc(track,message,wp,lp);
 if(message==TBM_SETPOS||message==TBM_SETRANGEMAX||message==WM_ENABLE||message==WM_SETFOCUS||
    message==WM_KILLFOCUS||message==WM_UPDATEUISTATE||message==WM_SIZE)InvalidateRect(track,nullptr,FALSE);
 return result;
}

void roundedBorder(HDC dc,const RECT& bounds,COLORREF color,UINT dpi){HPEN pen=CreatePen(PS_SOLID,std::max(1,MulDiv(1,dpi?dpi:96,96)),color);HGDIOBJ oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));int radius=MulDiv(7,dpi?dpi:96,96);RoundRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,radius,radius);SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);}

LRESULT CALLBACK darkComboProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_ERASEBKGND)return 1;
 LRESULT result=0;
 if(msg==WM_PAINT){
  PAINTSTRUCT paint{};
  HDC dc=BeginPaint(h,&paint);
  RECT bounds{};
  GetClientRect(h,&bounds);
  const UINT dpi=GetDpiForWindow(h);
  const int arrowWidth=MulDiv(24,dpi?dpi:96,96);
  static HBRUSH background=CreateSolidBrush(RGB(17,19,22));
  FillRect(dc,&bounds,background);
  RECT text=bounds;
  text.left+=MulDiv(9,dpi?dpi:96,96);
  text.right-=arrowWidth+1;
  wchar_t value[512]{};
  GetWindowTextW(h,value,512);
  HFONT font=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));
  HGDIOBJ oldFont=font?SelectObject(dc,font):nullptr;
  SetBkMode(dc,TRANSPARENT);
  SetTextColor(dc,RGB(235,237,240));
  DrawTextW(dc,value,-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
  if(oldFont)SelectObject(dc,oldFont);
  RECT arrow{bounds.right-arrowWidth,bounds.top,bounds.right,bounds.bottom};
  uiicons::draw(dc,arrow,dpi,uiicons::Icon::ChevronDown,RGB(165,175,185),14);
  EndPaint(h,&paint);
 }else result=CallWindowProcW(comboOriginal,h,msg,wp,lp);
 if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS)InvalidateRect(h,nullptr,FALSE);
 if(msg==WM_PAINT||msg==WM_NCPAINT){
  HDC border=GetWindowDC(h);
  if(border){
   RECT bounds{};
   GetWindowRect(h,&bounds);
   OffsetRect(&bounds,-bounds.left,-bounds.top);
   roundedBorder(border,bounds,hover::actionHot(h)||GetFocus()==h?RGB(255,159,69):RGB(72,79,88),GetDpiForWindow(h));
   ReleaseDC(h,border);
  }
 }
 return result;
}
LRESULT CALLBACK nameEditProc(HWND edit,UINT msg,WPARAM wp,LPARAM lp){
 LRESULT result=CallWindowProcW(nameOriginal,edit,msg,wp,lp);
 if(msg==WM_PAINT && GetWindowTextLengthW(edit)==0 && GetFocus()!=edit){HDC dc=GetDC(edit);if(dc){RECT r{};GetClientRect(edit,&r);r.left+=5;HFONT font=reinterpret_cast<HFONT>(SendMessageW(edit,WM_GETFONT,0,0));HGDIOBJ old=font?SelectObject(dc,font):nullptr;SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(165,175,185));const wchar_t* text=GetPropW(edit,L"CS2English")?L"New profile name":L"Neuer Profilname";DrawTextW(dc,text,-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);if(old)SelectObject(dc,old);ReleaseDC(edit,dc);}}
 if(msg==WM_PAINT || msg==WM_NCPAINT){HDC border=GetWindowDC(edit);if(border){RECT bounds{};GetWindowRect(edit,&bounds);OffsetRect(&bounds,-bounds.left,-bounds.top);roundedBorder(border,bounds,hover::actionHot(edit)?RGB(255,159,69):RGB(72,79,88),GetDpiForWindow(edit));ReleaseDC(edit,border);}}
 if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS)InvalidateRect(edit,nullptr,TRUE);
 return result;
}
struct ScrollMetrics {int lines,visible,first,top,thumb,track;};
ScrollMetrics scrollMetrics(HWND bar,HWND edit) {
 RECT er{},br{};SendMessageW(edit,EM_GETRECT,0,reinterpret_cast<LPARAM>(&er));GetClientRect(bar,&br);HDC dc=GetDC(edit);HFONT f=reinterpret_cast<HFONT>(SendMessageW(edit,WM_GETFONT,0,0));HGDIOBJ old=f?SelectObject(dc,f):nullptr;TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);if(old)SelectObject(dc,old);ReleaseDC(edit,dc);
 int lineHeight=std::max(1,static_cast<int>(tm.tmHeight+tm.tmExternalLeading));int visible=std::max(1,static_cast<int>((er.bottom-er.top)/lineHeight));int lines=std::max(1,static_cast<int>(SendMessageW(edit,EM_GETLINECOUNT,0,0)));int first=static_cast<int>(SendMessageW(edit,EM_GETFIRSTVISIBLELINE,0,0));int track=std::max(1,static_cast<int>(br.bottom-br.top));int thumb=std::min(track,std::max(16,MulDiv(track,std::min(lines,visible),lines)));int maximum=std::max(0,lines-visible);int top=maximum?MulDiv(std::min(first,maximum),track-thumb,maximum):0;return {lines,visible,first,top,thumb,track};
}
void moveLog(HWND bar,HWND edit,int y,int offset){auto m=scrollMetrics(bar,edit);int maximum=std::max(0,m.lines-m.visible);int available=std::max(1,m.track-m.thumb);int wanted=std::clamp(MulDiv(std::clamp(y-offset,0,available),maximum,available),0,maximum);SendMessageW(edit,EM_LINESCROLL,0,wanted-m.first);InvalidateRect(bar,nullptr,FALSE);}
LRESULT CALLBACK darkScrollProc(HWND bar,UINT msg,WPARAM wp,LPARAM lp){HWND edit=reinterpret_cast<HWND>(GetWindowLongPtrW(bar,GWLP_USERDATA));static int dragOffset=0;switch(msg){case WM_ERASEBKGND:return 1;case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(bar,&ps);RECT r{};GetClientRect(bar,&r);HBRUSH bg=CreateSolidBrush(RGB(30,33,38));FillRect(dc,&r,bg);DeleteObject(bg);if(edit){auto m=scrollMetrics(bar,edit);RECT thumb{r.left+2,m.top+2,r.right-2,m.top+m.thumb-2};if(m.lines>m.visible&&thumb.right>thumb.left&&thumb.bottom>thumb.top){HBRUSH b=CreateSolidBrush(GetPropW(bar,L"CS2ScrollHover")?RGB(255,159,69):RGB(83,89,98));FillRect(dc,&thumb,b);DeleteObject(b);}}EndPaint(bar,&ps);return 0;}case WM_LBUTTONDOWN:if(edit){auto m=scrollMetrics(bar,edit);int y=GET_Y_LPARAM(lp);dragOffset=(y>=m.top&&y<m.top+m.thumb)?y-m.top:m.thumb/2;SetCapture(bar);moveLog(bar,edit,y,dragOffset);}return 0;case WM_MOUSEMOVE:if(edit){auto m=scrollMetrics(bar,edit);int y=GET_Y_LPARAM(lp);bool hot=m.lines>m.visible && y>=m.top && y<m.top+m.thumb;bool was=GetPropW(bar,L"CS2ScrollHover")!=nullptr;if(hot!=was){if(hot){SetPropW(bar,L"CS2ScrollHover",reinterpret_cast<HANDLE>(1));TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,bar,0};TrackMouseEvent(&track);}else RemovePropW(bar,L"CS2ScrollHover");InvalidateRect(bar,nullptr,FALSE);}if(GetCapture()==bar)moveLog(bar,edit,y,dragOffset);}return 0;case WM_MOUSELEAVE:if(RemovePropW(bar,L"CS2ScrollHover"))InvalidateRect(bar,nullptr,FALSE);return 0;case WM_NCDESTROY:RemovePropW(bar,L"CS2ScrollHover");return DefWindowProcW(bar,msg,wp,lp);case WM_LBUTTONUP:if(GetCapture()==bar)ReleaseCapture();return 0;case WM_MOUSEWHEEL:if(edit){SendMessageW(edit,WM_MOUSEWHEEL,wp,lp);InvalidateRect(bar,nullptr,FALSE);}return 0;default:return DefWindowProcW(bar,msg,wp,lp);}}
void updateLogScrollbar(HWND edit){
 HWND bar=reinterpret_cast<HWND>(GetPropW(edit,L"CS2DarkLogScroll"));
 if(!bar)return;
 const auto metrics=scrollMetrics(bar,edit);
 const bool overflow=metrics.lines>metrics.visible;
 if(overflow!=(bool(GetWindowLongPtrW(bar,GWL_STYLE)&WS_VISIBLE))){
  if(!overflow&&GetCapture()==bar)ReleaseCapture();
  ShowWindow(bar,overflow?SW_SHOWNA:SW_HIDE);
 }
 if(overflow)InvalidateRect(bar,nullptr,FALSE);
}
LRESULT CALLBACK logEditProc(HWND edit,UINT msg,WPARAM wp,LPARAM lp){
 const auto result=CallWindowProcW(logOriginal,edit,msg,wp,lp);
 if(msg==WM_MOUSEWHEEL||msg==WM_KEYUP||msg==WM_VSCROLL||msg==WM_SIZE||msg==WM_SETTEXT||
    msg==EM_REPLACESEL||msg==WM_SETFONT||msg==EM_SCROLLCARET)updateLogScrollbar(edit);
 return result;
}
}
View::~View(){if(font_)DeleteObject(font_);if(appFont_)DeleteObject(appFont_);if(titleFont_)DeleteObject(titleFont_);if(valueFont_)DeleteObject(valueFont_);if(headingFont_)DeleteObject(headingFont_);if(sectionFont_)DeleteObject(sectionFont_);}
HWND View::make(const wchar_t* type,const wchar_t* text,DWORD style,int id,HWND owner){HWND h=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|((wcscmp(type,L"BUTTON")==0 && (style & BS_TYPEMASK)==BS_PUSHBUTTON)?((style & ~BS_TYPEMASK)|BS_OWNERDRAW):style),0,0,10,10,owner?owner:parent_,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance_,nullptr);SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(font_),TRUE);return h;}
bool View::create(HWND p,HINSTANCE i){parent_=p;instance_=i;
appPane_.window=launcherpane::create(p,i,AppsPane,this,paneInput);
displayPane_.window=launcherpane::create(p,i,DisplayPane,this,paneInput);
logPane_.window=launcherpane::create(p,i,LogPane,this,paneInput);
if(!appPane_.window||!displayPane_.window||!logPane_.window)return false;
hover_=std::make_unique<hover::Tracker>(p);
appsHover_=std::make_unique<hover::Tracker>(appPane_.window);font_=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); appFont_=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); titleFont_=CreateFontW(-28,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); valueFont_=CreateFontW(-21,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");headingFont_=CreateFontW(-16,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");sectionFont_=CreateFontW(-14,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); for(auto& group:groups_)group=make(L"STATIC",L"",SS_NOPREFIX,0,appPane_.window);title_=make(L"STATIC",L"GameCompReady",SS_OWNERDRAW,Title); SendMessageW(title_,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont_),TRUE);version_=make(L"STATIC",L"Native Entwicklungsversion",0,0);diagnostic_=make(L"BUTTON",L"Informationen",BS_PUSHBUTTON,Diagnostics);language_=make(L"BUTTON",L"DE",BS_PUSHBUTTON,Language);scan_=make(L"BUTTON",L"Installierte Programme suchen",BS_PUSHBUTTON,Scan);profileLabel_=make(L"STATIC",L"Profil:",0,0);appsTitle_=make(L"STATIC",L"Programme",0,0);appsCount_=make(L"STATIC",L"",0,0);missingToggle_=make(L"BUTTON",L"",BS_PUSHBUTTON,MissingToggle,appPane_.window);profile_=make(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,Profile);comboOriginal=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(profile_,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(darkComboProc)));name_=make(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,ProfileName);nameOriginal=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(name_,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(nameEditProc)));create_=make(L"BUTTON",L"+",BS_PUSHBUTTON,ProfileCreate);save_=make(L"BUTTON",L"Speichern",BS_PUSHBUTTON,ProfileSave);del_=make(L"BUTTON",L"Löschen",BS_PUSHBUTTON,ProfileDelete);apply_=make(L"BUTTON",L"CS2-Auflösung übernehmen",BS_AUTOCHECKBOX,ApplyResolution);checkboxstyle::attach(apply_);game_=make(L"STATIC",L"CS2-Auflösung: –",0,0,displayPane_.window);original_=make(L"STATIC",L"Ursprüngliche Auflösung",0,0,displayPane_.window);displayHeading_=make(L"STATIC",L"Originaleinstellungen",0,0,displayPane_.window);displayAdapter_=make(L"STATIC",L"",SS_OWNERDRAW,0,displayPane_.window);gameNumber_=make(L"STATIC",L"–",0,0,displayPane_.window);originalNumber_=make(L"STATIC",L"–",0,0,displayPane_.window);gameHint_=make(L"STATIC",L"",0,0,displayPane_.window);originalHint_=make(L"STATIC",L"",0,0,displayPane_.window);logTitle_=make(L"STATIC",L"Startprotokoll",0,0,logPane_.window);SendMessageW(gameNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);SendMessageW(originalNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);SendMessageW(displayAdapter_,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);log_=logview::create(logPane_.window,instance_,LaunchLog,font_);richLog_=log_!=nullptr;if(!log_){log_=make(L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL,LaunchLog,logPane_.window);if(log_)SetWindowTextW(log_,L"Farbiges Protokoll nicht verfügbar / Colored log unavailable.\r\n");}WNDCLASSW sc{};sc.lpfnWndProc=darkScrollProc;sc.hInstance=instance_;sc.lpszClassName=scrollClass;sc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&sc);logScroll_=CreateWindowExW(0,scrollClass,L"",WS_CHILD,0,0,10,10,logPane_.window,nullptr,instance_,nullptr);SetWindowLongPtrW(logScroll_,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(log_));SetPropW(log_,L"CS2DarkLogScroll",logScroll_);logOriginal=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(log_,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(logEditProc)));statusLabel_=make(L"STATIC",L"Status",0,0);summary_=make(L"STATIC",L"",SS_RIGHT,0);status_=make(L"STATIC",L"Bereit",0,0);shortcut_=make(L"BUTTON",L"Desktoplink",BS_PUSHBUTTON,Shortcut);settings_=make(L"BUTTON",L"Einstellungen",BS_PUSHBUTTON,Settings);restore_=make(L"BUTTON",L"Originaleinstellungen wiederherstellen",BS_PUSHBUTTON,Restore);run_=make(L"BUTTON",L"RUN",BS_PUSHBUTTON,Run);cancel_=make(L"BUTTON",L"Start abbrechen",BS_PUSHBUTTON|WS_TABSTOP,CancelLaunch);ShowWindow(cancel_,SW_HIDE); for(HWND h:{appsTitle_,logTitle_,displayHeading_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);for(HWND group:groups_)SendMessageW(group,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);for(HWND h:{game_,original_,profileLabel_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE); HMODULE lib=LoadLibraryExW(L"comctl32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32); if(lib){auto address=GetProcAddress(lib,"InitCommonControlsEx"); using InitFn=BOOL(WINAPI*)(const INITCOMMONCONTROLSEX*); InitFn init=nullptr; static_assert(sizeof(init)==sizeof(address),"pointer size");std::memcpy(&init,&address,sizeof(init));INITCOMMONCONTROLSEX initInfo{sizeof(initInfo),ICC_WIN95_CLASSES};if(init)init(&initInfo);tooltip_=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,parent_,nullptr,instance_,nullptr); appsHover_->attachAction(missingToggle_);hover_->attachAction(scan_);hover_->attachAction(profile_);hover_->attachAction(name_);HWND controls[]={create_,save_,del_,settings_,shortcut_,restore_,run_,cancel_,diagnostic_,language_};for(HWND control:controls){hover_->attachAction(control);TOOLINFOW tool{};tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;tool.hwnd=parent_;tool.uId=reinterpret_cast<UINT_PTR>(control);tool.lpszText=const_cast<wchar_t*>(L" ");SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tool));} TOOLINFOW missingTip{};missingTip.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));missingTip.uFlags=TTF_IDISHWND|TTF_SUBCLASS;missingTip.hwnd=appPane_.window;missingTip.uId=reinterpret_cast<UINT_PTR>(missingToggle_);missingTip.lpszText=const_cast<wchar_t*>(L"Nicht gefunden; kann installiert sein");SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&missingTip)); TOOLINFOW logo{};logo.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));logo.uFlags=TTF_SUBCLASS;logo.hwnd=parent_;logo.uId=1;logo.lpszText=const_cast<wchar_t*>(L"GameCompReady");SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&logo));}return true;}
void View::layout(int w,int h){
 UINT dpi=GetDpiForWindow(parent_);if(!dpi)dpi=96;
 if(dpi!=dpi_){dpi_=dpi;
 HFONT old=font_,oldApp=appFont_,oldTitle=titleFont_,oldValue=valueFont_,oldHeading=headingFont_,oldSection=sectionFont_;
 font_=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 appFont_=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");for(HWND label:labels_)SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(appFont_),TRUE);
 valueFont_=CreateFontW(-MulDiv(21,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 titleFont_=CreateFontW(-MulDiv(28,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 headingFont_=CreateFontW(-MulDiv(16,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");sectionFont_=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 EnumChildWindows(parent_,[](HWND child,LPARAM value)->BOOL{SendMessageW(child,WM_SETFONT,static_cast<WPARAM>(value),TRUE);return TRUE;},reinterpret_cast<LPARAM>(font_));SendMessageW(title_,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont_),TRUE);SendMessageW(gameNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);SendMessageW(originalNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);SendMessageW(displayAdapter_,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);for(HWND h:{appsTitle_,logTitle_,displayHeading_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);for(HWND group:groups_)SendMessageW(group,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);for(HWND h:{game_,original_,profileLabel_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);for(HWND label:labels_)SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(appFont_),TRUE);if(colorHeading_)SendMessageW(colorHeading_,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);if(audioHeading_)SendMessageW(audioHeading_,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);if(audioValue_)SendMessageW(audioValue_,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);if(old)DeleteObject(old);if(oldApp)DeleteObject(oldApp);if(oldTitle)DeleteObject(oldTitle);if(oldValue)DeleteObject(oldValue);if(oldHeading)DeleteObject(oldHeading);if(oldSection)DeleteObject(oldSection);}
 w=MulDiv(w,96,dpi);
 h=MulDiv(h,96,dpi);
 constexpr int margin=geometry::windowMargin,gap=geometry::columnGap;
 const bool stacked=w<710,compactHeader=w<460;
 const int headerOffset=compactHeader?62:stacked?44:0;
 const int nameOffset=w<410?44:0;
 const int profileOffset=nameOffset;
 const int footerOffset=w<550?50:0;
 const int combinedWidth=w-2*margin-gap;
 const int desired=geometry::appsColumnWidth+geometry::displayColumnWidth;
 const int left=stacked?w-2*margin:combinedWidth>=desired
  ?geometry::appsColumnWidth+(combinedWidth-desired)/3
  :MulDiv(combinedWidth,geometry::appsColumnWidth,desired);
 const int rx=stacked?margin:margin+left+gap,rw=std::max(1,w-rx-margin);
 const int mainTop=176+headerOffset+profileOffset;
 const int mainBottom=std::max(mainTop+40,h-121-footerOffset);
 const int mainHeight=mainBottom-mainTop;
 const int leftHeight=stacked?(mainHeight-gap)*46/100:mainHeight;
 const int rightTop=stacked?mainTop+leftHeight+gap:mainTop;
 const int leftPaneWidth=std::max(1,left-12),rightPaneHeight=std::max(1,mainBottom-rightTop);
 const int appWidth=std::max(1,leftPaneWidth-17);
 auto px=[this](int value){return MulDiv(value,dpi_,96);};
 auto place=[&](HWND control,int x,int y,int width,int height,Pane* pane=nullptr){
  if(!control)return;
  RECT old{};
  GetWindowRect(control,&old);
  MapWindowPoints(nullptr,GetParent(control),reinterpret_cast<POINT*>(&old),2);
  const int left=px(x),top=px(y)-(pane?pane->offset:0),cx=std::max(1,px(width)),cy=std::max(1,px(height));
  if(old.left==left&&old.top==top&&old.right-old.left==cx&&(control==profile_||old.bottom-old.top==cy))return;
  SetWindowPos(control,nullptr,left,top,cx,cy,SWP_NOZORDER|SWP_NOACTIVATE|(pane?SWP_NOREDRAW:0));
  if(pane)pane->dirty=true;
 };
 auto positionPane=[&](Pane& pane,int x,int y,int width,int height,int contentHeight){
  pane.page=px(height);
  pane.limit=std::max(0,px(contentHeight)-pane.page);
  pane.offset=std::clamp(pane.offset,0,pane.limit);
  place(pane.window,x,y,width,height);
 };
 auto show=[&](Pane& pane,HWND child,bool visible){
  if(!child||(bool(GetWindowLongPtrW(child,GWL_STYLE)&WS_VISIBLE)==visible))return;
  SetWindowPos(child,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW|
               (visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
  pane.dirty=true;
 };
 const int scanWidth=compactHeader?std::min(246,std::max(1,w-2*margin-100)):246;
 const int scanLeft=w-margin-scanWidth-(headerOffset?0:98);
 const int titleRight=compactHeader?w-margin:headerOffset?w-margin-96:scanLeft-8;
 place(title_,margin+44,27,std::max(1,std::min(300,titleRight-(margin+44))),36);
 place(version_,margin,70,compactHeader?w-2*margin:headerOffset?std::max(40,w-292):340,20);
 place(language_,compactHeader?margin:w-margin-88,compactHeader?92:33,88,36);
 place(scan_,scanLeft,compactHeader?92:headerOffset?74:33,scanWidth,36);
 const int profileNameX=margin+std::max(180,(w-60)*45/100)+gap;
 place(profileLabel_,margin+12,120+headerOffset,52,22);
 place(profile_,margin+64,114+headerOffset,nameOffset?w-margin-88:profileNameX-margin-76,250);
 const int profileHeight=px(26);
 if(SendMessageW(profile_,CB_GETITEMHEIGHT,static_cast<WPARAM>(-1),0)!=profileHeight)
  SendMessageW(profile_,CB_SETITEMHEIGHT,static_cast<WPARAM>(-1),profileHeight);
 const int actionsY=114+headerOffset+nameOffset;
 place(name_,nameOffset?margin+12:profileNameX,actionsY,nameOffset?w-210:std::max(80,w-profileNameX-margin-154),32);
 place(create_,w-margin-150,actionsY,42,32);place(save_,w-margin-100,actionsY,42,32);place(del_,w-margin-50,actionsY,42,32);
 place(appsTitle_,margin+16,mainTop+14,left-32,22);
 place(appsCount_,margin+16,mainTop+36,left-32,20);
 const int footerY=h-112-footerOffset;
 place(statusLabel_,margin+12,footerY+8,45,28);
 place(status_,margin+58,footerY+8,std::max(80,w/2-70),28);
 place(summary_,w/2,footerY+8,w/2-margin-12,28);
 place(shortcut_,margin,footerY+50,42,42);
 place(settings_,margin+50,footerY+50,42,42);
 place(diagnostic_,margin+100,footerY+50,42,42);
 const int restoreWidth=std::min(272,std::max(1,w-2*margin-77));
 place(restore_,w-margin-77-restoreWidth,h-62,restoreWidth,42);
 place(cancel_,w-margin-190,h-64,190,46);
 place(run_,w-margin-70,h-70,64,58);

 auto box=[&](std::vector<Decoration>& parts,int x,int y,int width,int height,COLORREF fill,COLORREF border,
              int radius,int offset=0,int row=-1){
  parts.push_back({{px(x),px(y)-offset,px(x+width),px(y+height)-offset},fill,border,px(radius),row});
 };
 std::vector<Decoration> fixed;
 constexpr COLORREF edge=RGB(53,58,66);
 box(fixed,24,18,42,4,RGB(255,157,60),RGB(255,157,60),1);
 box(fixed,24,101+headerOffset,w-48,62+profileOffset,colorPanel,edge,8);
 box(fixed,margin,mainTop,left,leftHeight,colorPanel,edge,8);
 box(fixed,24,footerY,w-48,39,colorPanel,RGB(65,72,82),7);

 const RECT logo{px(26),px(29),px(60),px(63)};
 if(!EqualRect(&logoBounds_,&logo)){
  if(!IsRectEmpty(&logoBounds_))InvalidateRect(parent_,&logoBounds_,FALSE);
  logoBounds_=logo;
  InvalidateRect(parent_,&logoBounds_,FALSE);
 }

 std::vector<int> heights(apps_.size(),35);
 if(HDC dc=GetDC(appPane_.window)){
  const auto font=SelectObject(dc,appFont_);
  for(size_t i=0;i<apps_.size();++i){
   wchar_t text[512]{};
   GetWindowTextW(labels_[i],text,512);
   // Keep a small reserve for font rounding at fractional scales.
   RECT needed{0,0,std::max(1,px(appWidth-73)),0};
   DrawTextW(dc,text,-1,&needed,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
   heights[i]=std::max(35,MulDiv(needed.bottom,96,dpi_)+16);
  }
  SelectObject(dc,font);
  ReleaseDC(appPane_.window,dc);
 }
 std::vector<size_t> order;
 for(size_t i=0;i<apps_.size();++i)order.push_back(i);
 std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b){
  return _wcsicmp(appDefinitions_[a].name.c_str(),appDefinitions_[b].name.c_str())<0;
 });
 std::vector<int> appY(apps_.size(),-1);
 std::array<int,static_cast<size_t>(AppGroup::Count)> groupY;
 groupY.fill(-1);
 constexpr int listTop=2, groupGap=10, groupHeadingHeight=21, headingGap=7;
 int listY=listTop;
 for(size_t group=0;group<groupY.size();++group)for(size_t i:order){
  if(appDefinitions_[i].group!=static_cast<AppGroup>(group)||!appDefinitions_[i].available)continue;
  if(groupY[group]<0){
   if(listY>listTop)listY+=groupGap;
   groupY[group]=listY;
   listY+=groupHeadingHeight+headingGap;
  }
  appY[i]=listY;listY+=heights[i]+4;
 }
 const int missingY=listY+(listY>listTop?groupGap:0);
 listY=missingY+36;
 if(missingExpanded_)for(size_t i:order)if(!appDefinitions_[i].available){
  appY[i]=listY;listY+=heights[i]+4;
 }
 positionPane(appPane_,margin+6,mainTop+58,leftPaneWidth,std::max(1,leftHeight-64),listY+2);
 std::vector<Decoration> appParts;
 std::vector<hover::Row> rows(apps_.size());
 for(size_t i=0;i<apps_.size();++i){
  const int y=appY[i],height=heights[i];
  for(HWND child:{apps_[i],icons_[i],labels_[i]})show(appPane_,child,y>=0);
  if(y<0)continue;
  place(apps_[i],10,y+(height-28)/2,22,28,&appPane_);
  place(icons_[i],36,y+(height-16)/2,16,16,&appPane_);
  place(labels_[i],60,y+5,appWidth-65,height-10,&appPane_);
  box(appParts,2,y-1,appWidth-2,height,colorPanel,edge,6,appPane_.offset,static_cast<int>(i));
  rows[i]={appParts.back().bounds,apps_[i]};
 }
 for(size_t i=0;i<groupY.size();++i){
  show(appPane_,groups_[i],groupY[i]>=0);
  if(groupY[i]>=0)place(groups_[i],10,groupY[i],appWidth-10,groupHeadingHeight,&appPane_);
 }
 place(missingToggle_,10,missingY,appWidth-12,32,&appPane_);
 if(appsHover_)appsHover_->setRows(std::move(rows));
 setDecorations(appPane_.window,appPane_.decorations,std::move(appParts));

 const int rightHeading=displayHeadingSpace;
 const int detail=displayDetailsSpace;
 const int rightWidth=std::max(1,rw-16);
 const int resolutionTop=283+detail;
 const int hintTop=resolutionTop+30;
 int audioChoiceHeight=29,audioStatusHeight=19,audioValueHeight=22;
 int hintHeight=resolutionRows_.empty()?22:42;
 std::vector<int> resolutionHeights(resolutionRows_.size(),30);
 if(HDC dc=GetDC(displayPane_.window)){
  const auto font=SelectObject(dc,font_);
  auto measure=[&](const std::wstring& label,int width){
   RECT bounds{0,0,std::max(1,px(width)),0};
   DrawTextW(dc,label.c_str(),-1,&bounds,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
   return MulDiv(bounds.bottom,96,dpi_)+3;
  };
  if(audioExpand_){
   const auto text=[](HWND control){
    std::wstring label(GetWindowTextLengthW(control)+1,L'\0');
    label.resize(GetWindowTextW(control,label.data(),static_cast<int>(label.size())));
    return label;
   };
   audioChoiceHeight=std::max(29,measure(text(audioExpand_),rightWidth-67)+7);
   audioStatusHeight=measure(text(audioStatus_),rightWidth-40);
   SelectObject(dc,headingFont_);
   audioValueHeight=std::max(22,measure(text(audioValue_),rightWidth-40));
   SelectObject(dc,font_);
  }
  if(!resolutionRows_.empty()){
   hintHeight=measure(english_?resolutionHintEn:resolutionHintDe,rightWidth-40);
   for(size_t i=0;i<resolutionRows_.size();++i)
    resolutionHeights[i]=std::max(30,measure(resolutionRows_[i].name+L" | "+resolutionRows_[i].value,rightWidth-94)+8);
  }
  SelectObject(dc,font);
  ReleaseDC(displayPane_.window,dc);
 }
 const int resolutionRowsTop=hintTop+hintHeight;
 int resolutionBottom=resolutionRowsTop+8;
 for(int height:resolutionHeights)resolutionBottom+=height;
 colorRowHeight_=rightWidth<330?42:32;
 int requirementHeight=38;
 if(colorRequirement_&&!colorRows_.empty()){
  if(HDC dc=GetDC(displayPane_.window)){
   const auto old=SelectObject(dc,font_);
   int needed=22;
   for(const auto* text:{colorRequirementEn,colorRequirementDe}){
    RECT fit{0,0,std::max(1,px(rightWidth-40)),0};
    DrawTextW(dc,text,-1,&fit,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
    needed=std::max(needed,MulDiv(fit.bottom,96,dpi_)+4);
   }
   requirementHeight=needed;
   SelectObject(dc,old);
   ReleaseDC(displayPane_.window,dc);
  }
 }
 const auto editorFields=std::count_if(colorLimits_.begin(),colorLimits_.end(),[](const auto& range){return colorTicks(range)>0;});
 const int editorHeight=static_cast<int>(editorFields)*colorEditorLine+8;
 const int colorTop=resolutionBottom+12;
 const int colorHeight=!colorHeading_?0:colorRows_.empty()?58:
     requirementHeight+36+static_cast<int>(colorRows_.size())*colorRowHeight_+(colorOpen_>=0?editorHeight:0);
 const int audioTop=(colorHeight?colorTop+colorHeight:resolutionBottom)+12;
 const int audioValueTop=audioTop+28;
 const int audioStatusTop=audioValueTop+audioValueHeight;
 const int audioChoiceTop=audioStatusTop+audioStatusHeight+5;
 const int audioRowsTop=audioChoiceTop+audioChoiceHeight;
 const int audioHeight=audioHeading_?audioRowsTop-audioTop+(audioOpen_?static_cast<int>(audioButtons_.size())*27:0)+6:0;
 const int displayHeight=audioTop+audioHeight+(audioHeight?12:0)-176;
 const int cardGap=std::min(12,rightPaneHeight/12);
 const int cardBudget=std::max(3,rightPaneHeight-cardGap);
 const int logMinimum=std::clamp(cardBudget/4,1,145);
 const int displayPage=std::min(displayHeight,cardBudget-logMinimum);
 const int logPage=cardBudget-displayPage;
 const int logTop=rightTop+displayPage+cardGap;
 setDecorations(parent_,decorations_,std::move(fixed));
 positionPane(displayPane_,rx,rightTop,rw,displayPage,displayHeight);
 positionPane(logPane_,rx,logTop,rw,logPage,logPage);
 auto right=[&](HWND control,int x,int y,int width,int height){place(control,x,y-176,width,height,&displayPane_);};
 right(displayHeading_,16,184,rightWidth-32,22);
 right(original_,20,195+rightHeading,rightWidth-40,20);
 right(originalNumber_,20,217+rightHeading,rightWidth-40,27);
 right(displayAdapter_,20,246+rightHeading,rightWidth-40,displayAdapterSpace);
 right(originalHint_,20,246+detail,rightWidth-40,23);
 right(game_,20,289+detail,rightWidth-40,20);
 show(displayPane_,gameNumber_,false);
 setVisible(apply_,false);
 right(gameHint_,20,hintTop,rightWidth-40,hintHeight);
 int rowTop=resolutionRowsTop;
 for(size_t i=0;i<resolutionRows_.size();++i){
  const int height=resolutionHeights[i];
  right(resolutionChecks_[i],24,rowTop+(height-28)/2,22,28);
  right(resolutionIcons_[i],52,rowTop+(height-16)/2,16,16);
  right(resolutionLabels_[i],74,rowTop+(height==30?7:4),rightWidth-94,height-4);
  show(displayPane_,resolutionValues_[i],false);
  rowTop+=height;
 }
 if(colorHeading_){
  right(colorHeading_,20,colorTop+7,rightWidth-40,20);
  show(displayPane_,colorRequirement_,!colorRows_.empty());
  if(!colorRows_.empty())right(colorRequirement_,20,colorTop+30,rightWidth-40,requirementHeight);
  int top=colorTop+32+requirementHeight;
  show(displayPane_,colorEmptyHint_,colorRows_.empty());
  if(colorRows_.empty())right(colorEmptyHint_,20,colorTop+30,rightWidth-40,22);
  for(size_t i=0;i<colorRows_.size();++i){
   right(colorChecks_[i],24,top+(colorRowHeight_-27)/2,22,27);
   right(colorExpand_[i],49,top+1,rightWidth-69,colorRowHeight_-3);
   top+=colorRowHeight_;
   if(static_cast<int>(i)!=colorOpen_)continue;
   const int labelWidth=std::min(124,std::max(75,(rightWidth-37)/3));
   for(size_t field=0;field<colorInputs_.size();++field){
    if(!colorTicks(colorLimits_[field]))continue;
    const auto& input=colorInputs_[field];
    right(input.label,30,top+5,labelWidth,21);
    right(input.slider,32+labelWidth,top,rightWidth-labelWidth-110,colorEditorLine);
    right(input.entry,rightWidth-70,top+2,49,22);
    top+=colorEditorLine;
   }
   top+=8;
  }
  for(size_t field=0;field<colorInputs_.size();++field){
   const auto& input=colorInputs_[field];
   for(HWND control:{input.label,input.slider,input.entry})
    show(displayPane_,control,colorOpen_>=0&&colorTicks(colorLimits_[field])>0);
  }
 }
 if(audioHeight){
  right(audioHeading_,20,audioTop+7,rightWidth-40,20);
  right(audioValue_,20,audioValueTop,rightWidth-40,audioValueHeight);
  right(audioStatus_,20,audioStatusTop,rightWidth-40,audioStatusHeight);
  right(audioExpand_,20,audioChoiceTop,rightWidth-40,audioChoiceHeight);
  for(size_t i=0;i<audioButtons_.size();++i){
   show(displayPane_,audioButtons_[i],audioOpen_);
   if(audioOpen_)right(audioButtons_[i],22,audioRowsTop+static_cast<int>(i)*27,rightWidth-46,26);
  }
 }
 const int logBodyTop=std::clamp(logPage/2,24,40);
 const int logHeight=std::max(1,logPage-logBodyTop-8);
 place(logTitle_,16,10,rightWidth-32,23,&logPane_);
 place(log_,16,logBodyTop,rightWidth-27,logHeight,&logPane_);
 place(logScroll_,rightWidth-9,logBodyTop,13,logHeight,&logPane_);
 updateLogScrollbar(log_);
 const auto frame=RGB(65,72,82);
 const int shift=displayPane_.offset;
 std::vector<Decoration> rightParts;
 box(rightParts,0,0,rw,displayPage,colorPanel,edge,8);
 box(rightParts,12,13+rightHeading,rightWidth-24,82+displayAdapterSpace,colorPanel,frame,7,shift);
 box(rightParts,12,107+detail,rightWidth-24,resolutionBottom-resolutionTop,
     customCardFill,customCardBorder,7,shift);
 if(colorHeight)box(rightParts,12,colorTop-176,rightWidth-24,colorHeight,colorPanel,frame,7,shift);
 if(audioHeight)box(rightParts,12,audioTop-176,rightWidth-24,audioHeight,customCardFill,customCardBorder,7,shift);
 setDecorations(displayPane_.window,displayPane_.decorations,std::move(rightParts));
 std::vector<Decoration> logParts;
 box(logParts,0,0,rw,logPage,colorPanel,edge,8);
 setDecorations(logPane_.window,logPane_.decorations,std::move(logParts));

 for(Pane* pane:{&appPane_,&displayPane_,&logPane_}){
  if(pane->dirty)RedrawWindow(pane->window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
  pane->dirty=false;
 }
}
void View::setDecorations(HWND window,std::vector<Decoration>& previous,std::vector<Decoration> next){
 for(size_t i=0;i<std::max(next.size(),previous.size());++i){
  const auto* old=i<previous.size()?&previous[i]:nullptr;
  const auto* now=i<next.size()?&next[i]:nullptr;
  if(old&&now&&EqualRect(&old->bounds,&now->bounds)&&old->fill==now->fill
      &&old->border==now->border&&old->radius==now->radius&&old->row==now->row)continue;
  if(old&&!IsRectEmpty(&old->bounds))InvalidateRect(window,&old->bounds,FALSE);
  if(now&&!IsRectEmpty(&now->bounds))InvalidateRect(window,&now->bounds,FALSE);
 }
 previous=std::move(next);
}
void View::paintDecorations(HDC dc,const std::vector<Decoration>& parts,bool appRows) const {
 for(const auto& part:parts){
  const auto& bounds=part.bounds;
  if(IsRectEmpty(&bounds)||!RectVisible(dc,&bounds))continue;
  COLORREF border=part.border;
  if(appRows&&part.row>=0&&static_cast<size_t>(part.row)<apps_.size()){
   const bool selected=SendMessageW(apps_[part.row],BM_GETCHECK,0,0)==BST_CHECKED;
   if(appsHover_&&appsHover_->rowHovered(part.row))border=RGB(255,159,69);
   else if(selected)border=RGB(187,103,34);
  }
  HBRUSH brush=CreateSolidBrush(part.fill);
  HPEN pen=CreatePen(PS_SOLID,1,border);
  HGDIOBJ oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,pen);
  RoundRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,part.radius,part.radius);
  SelectObject(dc,oldBrush);
  SelectObject(dc,oldPen);
  DeleteObject(brush);
  DeleteObject(pen);
 }
}
void View::paint(HDC dc) const {
 paintDecorations(dc,decorations_,false);
 if(!IsRectEmpty(&logoBounds_)&&RectVisible(dc,&logoBounds_)&&!uiicons::drawLaunch(dc,logoBounds_,dpi_,true)){
  const int size=MulDiv(32,dpi_,96);
  HICON icon=static_cast<HICON>(LoadImageW(instance_,MAKEINTRESOURCEW(101),IMAGE_ICON,size,size,LR_DEFAULTCOLOR));
  if(icon){DrawIconEx(dc,logoBounds_.left,logoBounds_.top,icon,size,size,0,nullptr,DI_NORMAL);DestroyIcon(icon);}
 }
}
void View::setApps(const std::vector<App>& apps){
 bool same=apps.size()==appDefinitions_.size() && apps.size()==apps_.size();
 for(size_t i=0;same&&i<apps.size();++i) same=apps[i].name==appDefinitions_[i].name && apps[i].icon==appDefinitions_[i].icon && apps[i].dependencyName==appDefinitions_[i].dependencyName;
 if(same){
  bool availabilityChanged=false;for(size_t i=0;i<apps.size();++i)if(appDefinitions_[i].available!=apps[i].available)availabilityChanged=true;
  availableCount_=static_cast<size_t>(std::count_if(apps.begin(),apps.end(),[](const App& a){return a.available;}));
  appDefinitions_=apps;
  bool labelChanged=false;
  for(size_t i=0;i<apps.size();++i){
   setAppState(i,apps[i].selected,apps[i].available&&apps[i].selectable);
   labelChanged|=updateAppLabel(i);
  }
  updateDetectionCount();
  if(availabilityChanged||labelChanged){RECT r{};GetClientRect(parent_,&r);layout(r.right,r.bottom);}
  return;
 }
 appDefinitions_=apps;
 if(appsHover_){
  for(size_t i=0;i<apps_.size();++i)appsHover_->refreshRow(static_cast<int>(i));
  appsHover_->setRows({});
 }
 availableCount_=static_cast<size_t>(std::count_if(apps.begin(),apps.end(),[](const App& a){return a.available;}));
 for(HWND control:apps_)DestroyWindow(control);
 for(HWND icon:icons_)if(icon){
  if(tooltip_){
   TOOLINFOW tool{};
   tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));
   tool.uFlags=TTF_IDISHWND;
   tool.hwnd=appPane_.window;
   tool.uId=reinterpret_cast<UINT_PTR>(icon);
   SendMessageW(tooltip_,TTM_DELTOOLW,0,reinterpret_cast<LPARAM>(&tool));
  }
  DestroyWindow(icon);
 }
 for(HWND label:labels_)DestroyWindow(label);
 apps_.clear();
 icons_.clear();
 labels_.clear();
 iconTooltips_.clear();
 iconTooltips_.reserve(apps.size());
 for(const auto& app:apps){
  const int row=static_cast<int>(apps_.size());
  HWND check=make(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,AppFirst+row,appPane_.window);
  checkboxstyle::attach(check);
  EnableWindow(check,app.available&&app.startable&&app.selectable);
  SendMessageW(check,BM_SETCHECK,app.selected&&app.startable?BST_CHECKED:BST_UNCHECKED,0);
  apps_.push_back(check);
  HWND label=make(L"STATIC",app.name.c_str(),SS_LEFT|SS_NOTIFY,0,appPane_.window);
  labels_.push_back(label);
  SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(appFont_),TRUE);
  enableClick(label,check);

  HWND icon=nullptr;
  if(app.icon!=uiicons::CategoryIcon::None){
   icon=make(L"STATIC",L"",SS_OWNERDRAW|SS_NOTIFY,AppIconFirst+row,appPane_.window);
   enableClick(icon,check);
   if(tooltip_){
    iconTooltips_.push_back(app.name);
    TOOLINFOW tool{};
    tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));
    tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
    tool.hwnd=appPane_.window;
    tool.uId=reinterpret_cast<UINT_PTR>(icon);
    tool.lpszText=iconTooltips_.back().data();
    SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tool));
   }
  }
  icons_.push_back(icon);
  if(appsHover_){
   appsHover_->attachRowPart(check,row,check);
   appsHover_->attachRowPart(label,row,check);
   if(icon)appsHover_->attachRowPart(icon,row,check);
  }
 }
 for(size_t i=0;i<apps_.size();++i)updateAppLabel(i);
 if(!languageInitialized_)setLanguage(english_);
 else {
  updateDetectionCount();
  RECT client{};
  GetClientRect(parent_,&client);
  layout(client.right,client.bottom);
 }
}
void View::setVersion(const std::wstring& text){setText(version_,text.c_str());}
void View::setDisplayAdapter(const std::wstring& name){
 displayAdapterName_=name;
 if(setText(displayAdapter_,name.empty()?(english_?L"Graphics adapter unavailable":L"Grafikkarte nicht erkannt"):name.c_str()))
  InvalidateRect(displayAdapter_,nullptr,FALSE);
}
void View::setProfileUnsaved(bool unsaved){
 const bool repaint=profileUnsaved_!=unsaved;
 profileUnsaved_=unsaved;
 if(repaint)InvalidateRect(save_,nullptr,FALSE);
}
void View::setProfiles(const std::vector<std::wstring>& names,const std::wstring& active){
 if(names!=profileNames_){
  SendMessageW(profile_,CB_RESETCONTENT,0,0);
  for(const auto& name:names)SendMessageW(profile_,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));
  profileNames_=names;
 }
 auto found=std::find(names.begin(),names.end(),active);
 const LRESULT selected=names.empty()?CB_ERR:found==names.end()?0:found-names.begin();
 if(SendMessageW(profile_,CB_GETCURSEL,0,0)!=selected)SendMessageW(profile_,CB_SETCURSEL,selected,0);
}
void View::setGameResolutions(const std::vector<ResolutionRow>& rows){
 bool same=rows.size()==resolutionRows_.size();for(size_t i=0;same&&i<rows.size();++i)same=rows[i].id==resolutionRows_[i].id;
 if(!same){
  for(HWND h:resolutionChecks_)DestroyWindow(h);
  for(HWND h:resolutionLabels_)DestroyWindow(h);
  for(HWND h:resolutionValues_)DestroyWindow(h);
  for(HWND h:resolutionIcons_)DestroyWindow(h);
  resolutionChecks_.clear();
  resolutionLabels_.clear();
  resolutionValues_.clear();
  resolutionIcons_.clear();
  for(size_t i=0;i<rows.size();++i){
   const int row=static_cast<int>(i);
   HWND check=make(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,ResolutionFirst+row,displayPane_.window);
   checkboxstyle::attach(check,customCardFill);
   HWND label=make(L"STATIC",L"",SS_LEFT|SS_NOTIFY,0,displayPane_.window);
   HWND value=make(L"STATIC",L"",SS_LEFT|SS_NOTIFY,0,displayPane_.window);
   HWND icon=make(L"STATIC",L"",SS_OWNERDRAW|SS_NOTIFY,ResolutionIconFirst+row,displayPane_.window);
   for(HWND control:{label,value,icon})enableClick(control,check);
   resolutionChecks_.push_back(check);
   resolutionLabels_.push_back(label);
   resolutionValues_.push_back(value);
   resolutionIcons_.push_back(icon);
  }
 }
 for(size_t i=0;i<rows.size();++i){if(!same||rows[i].name!=resolutionRows_[i].name||rows[i].value!=resolutionRows_[i].value){std::wstring line=rows[i].name+L" | "+rows[i].value;SetWindowTextW(resolutionLabels_[i],line.c_str());}if(!same||rows[i].value!=resolutionRows_[i].value)SetWindowTextW(resolutionValues_[i],rows[i].value.c_str());bool checked=rows[i].checked&&rows[i].selectable;if((SendMessageW(resolutionChecks_[i],BM_GETCHECK,0,0)==BST_CHECKED)!=checked)SendMessageW(resolutionChecks_[i],BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);if((IsWindowEnabled(resolutionChecks_[i])!=FALSE)!=rows[i].selectable){EnableWindow(resolutionChecks_[i],rows[i].selectable);InvalidateRect(resolutionIcons_[i],nullptr,FALSE);}if((IsWindowEnabled(resolutionValues_[i])!=FALSE)!=rows[i].selectable)EnableWindow(resolutionValues_[i],rows[i].selectable);}
 const bool geometryChanged=!same||!std::equal(rows.begin(),rows.end(),resolutionRows_.begin(),
  [](const ResolutionRow& a,const ResolutionRow& b){return a.name==b.name&&a.value==b.value;});
 resolutionRows_=rows;if(geometryChanged){setText(gameHint_,rows.empty()?(english_?L"No game selected.":L"Kein Spiel ausgewählt."):(english_?resolutionHintEn:resolutionHintDe));RECT client{};GetClientRect(parent_,&client);layout(client.right,client.bottom);}
}
std::vector<std::wstring> View::selectedGameResolutions()const{std::vector<std::wstring> result;for(size_t i=0;i<resolutionRows_.size();++i)if(resolutionRows_[i].selectable&&SendMessageW(resolutionChecks_[i],BM_GETCHECK,0,0)==BST_CHECKED)result.push_back(resolutionRows_[i].id);return result;}
bool View::canSelectGameResolution(const std::wstring& game)const{
 return std::any_of(resolutionRows_.begin(),resolutionRows_.end(),[&](const ResolutionRow& row){
  return row.id==game&&row.selectable;
 });
}
void View::updateColorLabels(){
 setText(colorHeading_,english_?L"Game Custom Colors":L"Benutzerdefinierte Spielfarben");
 setText(colorRequirement_,english_?colorRequirementEn:colorRequirementDe);
 setText(colorEmptyHint_,english_?L"No game selected.":L"Kein Spiel ausgewählt.");
 const auto names=english_?colorNamesEn:colorNamesDe;
 for(size_t i=0;i<colorInputs_.size();++i){
  const auto* label=nvidiaColors_&&i==4?L"Digital Vibrance":names[i];
  setText(colorInputs_[i].label,label);
  setText(colorInputs_[i].slider,label);
 }
 for(size_t i=0;i<colorRows_.size();++i){
  const auto& row=colorRows_[i];
  const std::wstring name=row.selectable?row.name:
      row.name+(english_?L" (not supported)":L" (nicht unterstützt)");
  const std::wstring check=(english_?L"Apply custom colors: ":L"Benutzerfarben anwenden: ")+row.name;
  setText(colorExpand_[i],name.c_str());
  setText(colorChecks_[i],check.c_str());
 }
}
void View::updateColorAvailability(){
 for(size_t i=0;i<colorRows_.size();++i){
  const bool enabled=colorEditingEnabled_&&colorRows_[i].selectable;
  setEnabled(colorChecks_[i],enabled);
  setEnabled(colorExpand_[i],enabled);
  const auto checked=colorRows_[i].checked&&colorRows_[i].selectable?BST_CHECKED:BST_UNCHECKED;
  if(SendMessageW(colorChecks_[i],BM_GETCHECK,0,0)!=checked)SendMessageW(colorChecks_[i],BM_SETCHECK,checked,0);
 }
 for(size_t i=0;i<colorInputs_.size();++i){
  const auto& input=colorInputs_[i];
  if(!input.slider)continue;
  const bool enabled=colorEditingEnabled_&&colorOpen_>=0&&colorTicks(colorLimits_[i])>0;
  setEnabled(input.slider,enabled);
  setEnabled(input.entry,enabled);
 }
}
void View::updateAudioLabels(){
 setText(audioHeading_,english_?L"Game Custom Audio":L"Benutzerdefinierte Spielaudioausgabe");
 using gameaudio::OutputSource;
 auto value=originalAudio_.name;
 const wchar_t* status=nullptr;
 switch(originalAudio_.source){
 case OutputSource::Current:
  if(value.empty())value=english_?L"No default output":L"Kein Standardausgang";
  status=english_?L"Current Windows default. No previous output saved.":L"Aktueller Windows-Standard. Kein früherer Ausgang gespeichert.";
  break;
 case OutputSource::Saved:
  status=english_?L"Saved Windows default for restore.":L"Gespeicherter Windows-Standard für die Wiederherstellung.";
  break;
 case OutputSource::SavedDisconnected:
  status=english_?L"Reconnect the saved output to restore it.":L"Gespeicherten Ausgang zur Wiederherstellung verbinden.";
  break;
 case OutputSource::Unknown:
  status=english_?L"Could not read the original audio output.":L"Der ursprüngliche Audioausgang konnte nicht gelesen werden.";
  break;
 }
 if(value.empty())value=english_?L"Output unavailable":L"Ausgang nicht verfügbar";
 setText(audioValue_,value.c_str());
 setText(audioStatus_,status);
 setText(audioExpand_,english_?L"Choose audio output for gaming:":L"Audioausgang fürs Spielen wählen:");
 setText(audioButtons_.front(),english_?L"Keep Windows Default":L"Windows-Standard beibehalten");
 if(audioUnavailable_)setText(audioButtons_.back(),
  english_?L"Saved output unavailable":L"Gespeicherter Ausgang nicht verfügbar");
}

void View::setAudioOutputs(const std::vector<gameaudio::Endpoint>& endpoints,const std::wstring& selected,
                           gameaudio::OriginalOutput original){
 const bool originalChanged=originalAudio_.name!=original.name||originalAudio_.source!=original.source;
 originalAudio_=std::move(original);
 const bool unavailable=!selected.empty()&&std::none_of(endpoints.begin(),endpoints.end(),
  [&](const auto& device){return device.id==selected;});
 const bool rebuild=!audioHeading_||audioUnavailable_!=unavailable
  ||endpoints.size()+(unavailable?1:0)!=audioOutputs_.size()
  ||(unavailable&&audioOutputs_.back().id!=selected)
  ||!std::equal(endpoints.begin(),endpoints.end(),audioOutputs_.begin(),
   [](const auto& a,const auto& b){return a.id==b.id&&a.name==b.name;});
 if(rebuild){
  if(!audioHeading_){
   audioHeading_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0,displayPane_.window);
   SendMessageW(audioHeading_,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);
   audioValue_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0,displayPane_.window);
   SendMessageW(audioValue_,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);
   audioStatus_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0,displayPane_.window);
   audioExpand_=make(L"BUTTON",L"",BS_PUSHBUTTON|WS_TABSTOP|WS_GROUP,AudioExpand,displayPane_.window);
   if(hover_)hover_->attachAction(audioExpand_);
  }
  if(isAudioControl(GetFocus()))SetFocus(audioExpand_);
  for(HWND button:audioButtons_)DestroyWindow(button);
  if(audioGroupEnd_)DestroyWindow(audioGroupEnd_);
  audioButtons_.clear();
  audioOutputs_=endpoints;
  audioUnavailable_=unavailable;
  if(unavailable)audioOutputs_.push_back({selected,L""});
  const auto count=audioOutputs_.size()+1;
  for(size_t i=0;i<count;++i){
   const auto* label=i?audioOutputs_[i-1].name.c_str():L"";
   const DWORD style=BS_AUTORADIOBUTTON|(i==0?WS_GROUP|WS_TABSTOP:0);
   const HWND button=make(L"BUTTON",label,style,AudioFirst+static_cast<int>(i),displayPane_.window);
   checkboxstyle::attach(button,customCardFill);
   audioButtons_.push_back(button);
  }
  audioGroupEnd_=make(L"STATIC",L"",WS_GROUP,0,displayPane_.window);
  ShowWindow(audioGroupEnd_,SW_HIDE);
  setAudioEditingEnabled(audioEditingEnabled_);
 }
 if(rebuild||originalChanged)updateAudioLabels();
 for(size_t i=0;i<audioButtons_.size();++i){
  const bool checked=i?audioOutputs_[i-1].id==selected:selected.empty();
  if((SendMessageW(audioButtons_[i],BM_GETCHECK,0,0)==BST_CHECKED)!=checked)
   SendMessageW(audioButtons_[i],BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);
 }
 if(unavailable)
  SetWindowLongPtrW(audioButtons_.front(),GWL_STYLE,GetWindowLongPtrW(audioButtons_.front(),GWL_STYLE)|WS_TABSTOP);
 if(rebuild||originalChanged){
  RECT client{};
  GetClientRect(parent_,&client);
  layout(client.right,client.bottom);
 }
}

bool View::toggleAudioOutputs(HWND control){
 if(!control||control!=audioExpand_)return false;
 if(!audioEditingEnabled_)return true;
 if(audioOpen_&&isAudioControl(GetFocus()))SetFocus(audioExpand_);
 audioOpen_=!audioOpen_;
 InvalidateRect(audioExpand_,nullptr,FALSE);
 RECT client{};
 GetClientRect(parent_,&client);
 layout(client.right,client.bottom);
 revealFocusedControl();
 return true;
}

bool View::isAudioControl(HWND control) const{
 return std::find(audioButtons_.begin(),audioButtons_.end(),control)!=audioButtons_.end();
}

bool View::selectAudioControl(HWND control){
 if(!audioOpen_||!isAudioControl(control)||!IsWindowEnabled(control))return false;
 // Windows may leave a disabled radio checked when another button is clicked.
 for(HWND button:audioButtons_){
  const auto checked=button==control?BST_CHECKED:BST_UNCHECKED;
  if(SendMessageW(button,BM_GETCHECK,0,0)!=checked)SendMessageW(button,BM_SETCHECK,checked,0);
 }
 return true;
}

std::wstring View::selectedAudioOutput() const{
 for(size_t i=1;i<audioButtons_.size();++i)
  if(SendMessageW(audioButtons_[i],BM_GETCHECK,0,0)==BST_CHECKED)return audioOutputs_[i-1].id;
 return {};
}

std::wstring View::selectedAudioName() const{
 for(size_t i=1;i<audioButtons_.size();++i)
  if(SendMessageW(audioButtons_[i],BM_GETCHECK,0,0)==BST_CHECKED)return audioOutputs_[i-1].name;
 return {};
}

void View::setLaunchInProgress(bool running){
 setVisible(restore_,!running);
 setVisible(run_,!running);
 setVisible(cancel_,running);
 if(running)EnableWindow(cancel_,TRUE);
}

void View::setAudioEditingEnabled(bool enabled){
 audioEditingEnabled_=enabled;
 if(audioExpand_)EnableWindow(audioExpand_,enabled);
 for(size_t i=0;i<audioButtons_.size();++i)
  EnableWindow(audioButtons_[i],enabled&&(!audioUnavailable_||i+1<audioButtons_.size()));
}

void View::setColorEditingEnabled(bool enabled){
 if(colorEditingEnabled_==enabled)return;
 colorEditingEnabled_=enabled;
 updateColorAvailability();
}
void View::setGameColors(const std::vector<ColorRow>& rows,const amdgamecolors::Limits& limits,bool nvidia){
 const bool first=!colorHeading_;
 const std::wstring opened=colorOpen_>=0?colorRows_[colorOpen_].id:L"";
 const bool same=rows.size()==colorRows_.size() && std::equal(rows.begin(),rows.end(),colorRows_.begin(),
                    [](const ColorRow& a,const ColorRow& b){return a.id==b.id;});
 colorSyncing_=true;
 if(first){
  colorHeading_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0,displayPane_.window);
  SendMessageW(colorHeading_,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);
  colorRequirement_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0,displayPane_.window);
  colorEmptyHint_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0,displayPane_.window);
  for(size_t i=0;i<colorInputs_.size();++i){
   const int offset=static_cast<int>(i);
   auto& field=colorInputs_[i];
   field.label=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX|SS_ENDELLIPSIS,0,displayPane_.window);
   field.slider=make(TRACKBAR_CLASSW,L"",TBS_HORZ|TBS_NOTICKS|WS_TABSTOP,ColorSliderFirst+offset,displayPane_.window);
   SetWindowSubclass(field.slider,colorTrackProc,1,0);
   field.entry=make(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP|WS_BORDER,ColorEditFirst+offset,displayPane_.window);
   SendMessageW(field.entry,EM_SETLIMITTEXT,11,0);
   for(HWND control:{field.label,field.slider,field.entry})setVisible(control,false);
  }
 }
 if(!same){
  for(HWND button:colorChecks_)DestroyWindow(button);
  for(HWND button:colorExpand_)DestroyWindow(button);
  colorChecks_.clear();
  colorExpand_.clear();
  for(size_t i=0;i<rows.size();++i){
   const int offset=static_cast<int>(i);
   HWND check=make(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,ColorCheckFirst+offset,displayPane_.window);
   checkboxstyle::attach(check);
   colorChecks_.push_back(check);
   HWND expand=make(L"BUTTON",L"",BS_PUSHBUTTON|WS_TABSTOP,ColorExpandFirst+offset,displayPane_.window);
   if(hover_)hover_->attachAction(expand);
   colorExpand_.push_back(expand);
  }
 }
 colorRows_=rows;
 const bool fieldsChanged=!std::equal(limits.begin(),limits.end(),colorLimits_.begin(),[](const auto& a,const auto& b){
  return (colorTicks(a)>0)==(colorTicks(b)>0);
 });
 colorLimits_=limits;
 nvidiaColors_=nvidia;
 const bool valid=std::any_of(limits.begin(),limits.end(),[](const auto& range){return colorTicks(range)>0;});
 if(!valid)for(auto& row:colorRows_)row.selectable=false;
 const int oldOpen=colorOpen_;
 colorOpen_=-1;
 if(!opened.empty()){
  auto open=std::find_if(colorRows_.begin(),colorRows_.end(),[&](const ColorRow& row){return row.id==opened&&row.selectable;});
  if(open!=colorRows_.end())colorOpen_=static_cast<int>(open-colorRows_.begin());
 }
 updateColorLabels();
 updateColorAvailability();
 colorSyncing_=false;
 syncColorEditor();
 if(first||!same||fieldsChanged||oldOpen!=colorOpen_){
  RECT client{};GetClientRect(parent_,&client);layout(client.right,client.bottom);
 }
}
void View::setColorInput(size_t index,int value,bool updateEntry){
 auto& field=colorInputs_[index];
 const auto& range=colorLimits_[index];
 const int position=colorPosition(range,value);
 colorRows_[colorOpen_].values[index]=colorValue(range,position);
 if(SendMessageW(field.slider,TBM_GETPOS,0,0)!=position)SendMessageW(field.slider,TBM_SETPOS,TRUE,position);
 if(updateEntry){
  const bool previous=colorSyncing_;
  colorSyncing_=true;
  const auto text=std::to_wstring(colorRows_[colorOpen_].values[index]);
  setText(field.entry,text.c_str());
  colorSyncing_=previous;
 }
}
void View::syncColorEditor(){
 if(colorOpen_<0)return;
 for(size_t i=0;i<colorInputs_.size();++i){
  const auto& field=colorInputs_[i];
  const auto& range=colorLimits_[i];
  if(!colorTicks(range))continue;
  SendMessageW(field.slider,TBM_SETRANGEMAX,TRUE,colorTicks(range));
  SendMessageW(field.slider,TBM_SETLINESIZE,0,1);
  SendMessageW(field.slider,TBM_SETPAGESIZE,0,std::max(1,colorTicks(range)/12));
  setColorInput(i,colorRows_[colorOpen_].values[i],true);
 }
}
void View::validateColorInput(size_t index,bool commit){
 if(!colorTicks(colorLimits_[index]))return;
 wchar_t text[16]{};
 GetWindowTextW(colorInputs_[index].entry,text,16);
 wchar_t* end=nullptr;
 const long long value=std::wcstoll(text,&end,10);
 const auto& range=colorLimits_[index];
 if(end!=text&&!*end&&(commit||(value>=range.min&&value<=range.max))){
  const auto safe=static_cast<int>(std::clamp(value,static_cast<long long>(range.min),static_cast<long long>(range.max)));
  setColorInput(index,safe,commit);
 }else if(commit)setColorInput(index,colorRows_[colorOpen_].values[index],true);
}
bool View::commitColorEdit(){
 if(colorOpen_<0||!colorEditingEnabled_)return false;
 const auto focused=GetFocus();
 for(size_t i=0;i<colorInputs_.size();++i){
  if(colorInputs_[i].entry!=focused)continue;
  const auto before=colorRows_[colorOpen_].values[i];
  validateColorInput(i,true);
  return before!=colorRows_[colorOpen_].values[i];
 }
 return false;
}
std::vector<ColorRow> View::gameColors() const{
 auto rows=colorRows_;
 for(size_t i=0;i<rows.size();++i)
  if(rows[i].selectable)rows[i].checked=SendMessageW(colorChecks_[i],BM_GETCHECK,0,0)==BST_CHECKED;
 return rows;
}
bool View::handleColorCommand(WPARAM command, LPARAM control){
 const int id=LOWORD(command),code=HIWORD(command);
 const HWND source=reinterpret_cast<HWND>(control);
 if(!source)return false;
 if(id>=ColorCheckFirst && id<ColorExpandFirst && code==BN_CLICKED){
  const auto index=static_cast<size_t>(id-ColorCheckFirst);
  if(index>=colorRows_.size()||source!=colorChecks_[index])return false;
  if(colorEditingEnabled_&&colorRows_[index].selectable)
   colorRows_[index].checked=SendMessageW(source,BM_GETCHECK,0,0)==BST_CHECKED;
  return true;
 }
 if(id>=ColorExpandFirst && id<ColorSliderFirst && code==BN_CLICKED){
  const int index=id-ColorExpandFirst;
  if(static_cast<size_t>(index)>=colorRows_.size()||source!=colorExpand_[index])return false;
  if(!colorEditingEnabled_||!colorRows_[index].selectable)return true;
  const int prior=colorOpen_;
  colorOpen_=index==colorOpen_?-1:index;
  if(prior>=0)InvalidateRect(colorExpand_[prior],nullptr,FALSE);
  InvalidateRect(source,nullptr,FALSE);
  updateColorAvailability();
  syncColorEditor();
  RECT client{};GetClientRect(parent_,&client);layout(client.right,client.bottom);
  return true;
 }
 if(id>=ColorEditFirst && id<ColorEditFirst+static_cast<int>(colorInputs_.size()) && (code==EN_CHANGE||code==EN_KILLFOCUS)){
  const auto index=static_cast<size_t>(id-ColorEditFirst);
  if(source!=colorInputs_[index].entry)return false;
  if(!colorSyncing_&&colorOpen_>=0&&colorEditingEnabled_)validateColorInput(index,code==EN_KILLFOCUS);
  return true;
 }
 return false;
}
bool View::handleColorScroll(HWND control){
 if(!control)return false;
 const int id=GetDlgCtrlID(control);
 if(id<ColorSliderFirst || id>=ColorSliderFirst+static_cast<int>(colorInputs_.size()))return false;
 const auto index=static_cast<size_t>(id-ColorSliderFirst);
 if(control!=colorInputs_[index].slider)return false;
 if(colorOpen_>=0&&colorEditingEnabled_&&colorTicks(colorLimits_[index])){
  const int position=static_cast<int>(SendMessageW(control,TBM_GETPOS,0,0));
  setColorInput(index,colorValue(colorLimits_[index],position),true);
  InvalidateRect(control,nullptr,FALSE);
 }
 return true;
}
void View::setResolution(const std::wstring& g,const std::wstring& o,bool saved){gameValue_=g; originalValue_=o; originalSaved_=saved; setText(game_,english_?L"Game Custom Resolution":L"Benutzerdefinierte Spielauflösung");setText(original_,english_?L"Main Display · Original Resolution":L"Hauptmonitor · Ursprüngliche Auflösung");setText(gameNumber_,g.c_str());if(setText(originalNumber_,o.c_str()))InvalidateRect(displayAdapter_,nullptr,FALSE);setText(gameHint_,!resolutionRows_.empty()?(english_?resolutionHintEn:resolutionHintDe):(english_?L"No game selected.":L"Kein Spiel ausgewählt."));setText(originalHint_,saved?(english_?L"Saved Windows mode before switching.":L"Gesicherter Windows-Modus vor dem Wechsel."):(english_?L"Current mode. No previous mode saved.":L"Aktueller Modus. Keine Sicherung vorhanden."));}
void View::log(const std::wstring& line,logview::Kind kind){if(!log_)return;if(richLog_){logview::append(log_,line,kind);return;}int n=GetWindowTextLengthW(log_);SendMessageW(log_,EM_SETSEL,n,n);std::wstring s=line+L"\r\n";SendMessageW(log_,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(s.c_str()));}
void View::logHeading(const std::wstring& line){log(line,logview::Kind::Heading);}
void View::clearLog(){if(log_){SetWindowTextW(log_,L"");if(!richLog_)log(english_?L"Colored log unavailable.":L"Farbiges Protokoll nicht verfügbar.");}}
void View::status(const std::wstring& t){setText(status_,t.c_str());}
void View::setSummary(unsigned started,unsigned already,unsigned notices){hasSummary_=true;summaryStarted_=started;summaryAlready_=already;summaryNotices_=notices;auto s=std::to_wstring(started)+(english_?L" started  ·  ":L" gestartet  ·  ")+std::to_wstring(already)+(english_?L" already running  ·  ":L" bereits aktiv  ·  ")+std::to_wstring(notices)+(english_?L" with notices":L" mit Hinweisen");setText(summary_,s.c_str());}
std::vector<int> View::selectedApps()const{std::vector<int> result;for(size_t i=0;i<apps_.size();i++)if(appDefinitions_[i].startable&&SendMessageW(apps_[i],BM_GETCHECK,0,0)==BST_CHECKED)result.push_back(static_cast<int>(i));return result;}
bool View::updateAppLabel(size_t i){
 if(i>=appDefinitions_.size()||i>=labels_.size())return false;
 const auto& app=appDefinitions_[i];
 std::wstring text=app.name;
 if(!app.startable)text+=english_?L" - Launch not supported":L" - Start nicht unterstützt";
 else if(!app.dependencyName.empty())text+=L" - "+app.dependencyName+(english_?L" required":L" erforderlich");
 return setText(labels_[i],text.c_str());
}
void View::updateDetectionCount(){
 const std::wstring count=std::to_wstring(availableCount_)+(english_?L" of ":L" von ")
     +std::to_wstring(apps_.size())+(english_?L" detected":L" erkannt");
 setText(appsCount_,count.c_str());
 const std::wstring missing=std::wstring(english_?L"Not Installed":L"Nicht installiert")
     +L" ("+std::to_wstring(apps_.size()-availableCount_)+L")";
 setText(missingToggle_,missing.c_str());
}
void View::setLanguage(bool en){
 if(languageInitialized_&&en==english_)return;
 const bool initial=!languageInitialized_;
 languageInitialized_=true;
 english_=en;
 setText(displayHeading_,en?L"Original Settings":L"Originaleinstellungen");
 if(colorHeading_)updateColorLabels();
 if(audioHeading_)updateAudioLabels();
 if(displayAdapterName_.empty())setDisplayAdapter(L"");
 updateDetectionCount();
 bool appLabelsChanged=false;
 for(size_t i=0;i<appDefinitions_.size();++i)appLabelsChanged|=updateAppLabel(i);
 if(en)SetPropW(name_,L"CS2English",reinterpret_cast<HANDLE>(1));
 else RemovePropW(name_,L"CS2English");
 if(GetWindowTextLengthW(name_)==0&&GetFocus()!=name_)InvalidateRect(name_,nullptr,TRUE);
 if(hasSummary_)setSummary(summaryStarted_,summaryAlready_,summaryNotices_);
 setText(profileLabel_,en?L"Profile:":L"Profil:");
 setProfileUnsaved(profileUnsaved_);
 setText(appsTitle_,en?L"Apps":L"Programme");
 setText(language_,en?L"EN":L"DE");
 setText(logTitle_,en?L"Launch Log":L"Startprotokoll");
 if(tooltip_){
  auto tip=[&](HWND control,const wchar_t* text){
   TOOLINFOW tool{};
   tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));
   tool.uFlags=TTF_IDISHWND;
   tool.hwnd=GetParent(control);
   tool.uId=reinterpret_cast<UINT_PTR>(control);
   tool.lpszText=const_cast<wchar_t*>(text);
   SendMessageW(tooltip_,TTM_UPDATETIPTEXTW,0,reinterpret_cast<LPARAM>(&tool));
  };
  tip(create_,en?L"Create profile":L"Profil erstellen");
  tip(save_,en?L"Save profile":L"Profil speichern");
  tip(del_,en?L"Delete profile":L"Profil löschen");
  tip(settings_,en?L"Settings":L"Einstellungen");
  tip(shortcut_,en?L"Create desktop shortcut":L"Desktop-Verknüpfung erstellen");
  tip(restore_,en?L"Restore display, colors and audio":L"Anzeige, Farben und Audio zurücksetzen");
  tip(cancel_,en?L"Stop launching and restore session settings":L"Start abbrechen und Sitzungseinstellungen zurücksetzen");
  tip(run_,en?L"Start selected apps":L"Ausgewählte Programme starten");
  tip(diagnostic_,en?L"Info / Supported apps":L"Info / Unterstützte Programme");
  tip(language_,en?L"Change language":L"Sprache wechseln");
  tip(missingToggle_,en?L"Not found; it may still be installed":L"Nicht gefunden; kann installiert sein");
 }
 const wchar_t* de[]={L"Spiele",L"Plattformen",L"FACEIT",L"Sprachchat",L"Sprachchat - Alternativen",L"Desktop-Werkzeuge"};
 const wchar_t* english[]={L"Games",L"Platforms",L"FACEIT",L"Voice Chat",L"Voice Chat - Alternatives",L"Desktop Tools"};
 for(size_t i=0;i<std::size(groups_);++i)setText(groups_[i],en?english[i]:de[i]);
 setText(apply_,en?L"Apply game resolution to main display":L"Spielauflösung auf Hauptmonitor übernehmen");
 setResolution(gameValue_,originalValue_,originalSaved_);
 setText(scan_,en?L"Detect installed apps":L"Installierte Programme suchen");
 setText(save_,en?L"Save":L"Speichern");
 setText(del_,en?L"Delete":L"Löschen");
 setText(settings_,en?L"Settings":L"Einstellungen");
 setText(diagnostic_,en?L"Information":L"Informationen");
 setText(shortcut_,en?L"Desktop shortcut":L"Desktoplink");
 setText(restore_,en?L"Restore Original Settings":L"Originaleinstellungen wiederherstellen");
 setText(cancel_,en?L"Cancel launch":L"Start abbrechen");
 if(initial||appLabelsChanged||!resolutionRows_.empty()||audioExpand_){
  RECT client{};
  GetClientRect(parent_,&client);
  layout(client.right,client.bottom);
 }
}
HBRUSH View::controlColor(HDC dc,HWND control)const{
 const int id=GetDlgCtrlID(control);
 if(id>=ColorEditFirst && id<ColorEditFirst+static_cast<int>(colorInputs_.size())){
  static HBRUSH input=CreateSolidBrush(RGB(17,19,22));
  SetBkColor(dc,RGB(17,19,22));SetTextColor(dc,RGB(235,237,240));return input;
 }
 const bool highlighted=control==audioHeading_||control==audioValue_||control==audioStatus_||control==audioExpand_
  ||control==game_||control==gameNumber_||control==gameHint_||std::find(resolutionLabels_.begin(),resolutionLabels_.end(),control)!=resolutionLabels_.end()||std::find(resolutionValues_.begin(),resolutionValues_.end(),control)!=resolutionValues_.end();bool heading=control==audioHeading_||control==colorHeading_||control==displayHeading_||control==appsTitle_||control==logTitle_||control==game_||control==original_||control==profileLabel_;bool group=std::find(std::begin(groups_),std::end(groups_),control)!=std::end(groups_);SetTextColor(dc,(control==gameNumber_||control==statusLabel_||heading)?RGB(255,159,69):group?RGB(255,190,125):RGB(235,237,240));bool header=control==title_||control==version_;SetBkColor(dc,header?RGB(17,19,22):highlighted?customCardFill:colorPanel);static HBRUSH brush=CreateSolidBrush(colorPanel),highlightedBrush=CreateSolidBrush(customCardFill),headerBrush=CreateSolidBrush(RGB(17,19,22));return header?headerBrush:highlighted?highlightedBrush:brush;}
bool View::drawButton(const DRAWITEMSTRUCT& item)const{
 if(item.CtlType==ODT_STATIC&&item.hwndItem==displayAdapter_){
  const auto dc=item.hDC;
  RECT bounds=item.rcItem;
  const int saved=SaveDC(dc);
  if(!saved)return false;
  FillRect(dc,&bounds,controlColor(dc,displayAdapter_));
  SetBkMode(dc,TRANSPARENT);
  SetTextAlign(dc,TA_LEFT|TA_TOP|TA_NOUPDATECP);
  wchar_t text[512]{};
  const int length=GetWindowTextW(displayAdapter_,text,512);
  SIZE resolution{},adapter{};
  if(!originalValue_.empty()&&originalValue_.front()>=L'0'&&originalValue_.front()<=L'9'){
   SelectObject(dc,valueFont_);
   GetTextExtentPoint32W(dc,originalValue_.c_str(),static_cast<int>(originalValue_.size()),&resolution);
  }
  SelectObject(dc,headingFont_);
  GetTextExtentPoint32W(dc,text,length,&adapter);
  const LONG width=std::min(resolution.cx,bounds.right-bounds.left);
  if(width>0&&adapter.cx>0&&SetGraphicsMode(dc,GM_ADVANCED)){
   IntersectClipRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom);
   const XFORM scale{static_cast<float>(width)/adapter.cx,0,0,1,
                    static_cast<float>(bounds.left),static_cast<float>(bounds.top)};
   if(SetWorldTransform(dc,&scale)){
    TextOutW(dc,0,(bounds.bottom-bounds.top-adapter.cy)/2,text,length);
    RestoreDC(dc,saved);
    return true;
   }
  }
  DrawTextW(dc,text,length,&bounds,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
  RestoreDC(dc,saved);
  return true;
 }

 if(item.CtlType==ODT_STATIC && item.CtlID==Title && item.hwndItem==title_){
  const int saved=SaveDC(item.hDC);
  if(!saved)return false;
  FillRect(item.hDC,&item.rcItem,controlColor(item.hDC,title_));
  SelectObject(item.hDC,titleFont_);
  SetBkMode(item.hDC,TRANSPARENT);
  SetTextAlign(item.hDC,TA_LEFT|TA_TOP|TA_NOUPDATECP);
  constexpr const wchar_t* parts[]={L"G",L"ame",L"C",L"omp",L"R",L"eady"};
  TEXTMETRICW font{};
  GetTextMetricsW(item.hDC,&font);
  int x=item.rcItem.left;
  const int y=item.rcItem.top+(item.rcItem.bottom-item.rcItem.top-font.tmHeight)/2;
  for(size_t i=0;i<std::size(parts);++i){
   const auto length=static_cast<int>(wcslen(parts[i]));
   SetTextColor(item.hDC,i%2==0?RGB(255,159,69):RGB(235,237,240));
   ExtTextOutW(item.hDC,x,y,ETO_CLIPPED,&item.rcItem,parts[i],length,nullptr);
   SIZE size{};
   GetTextExtentPoint32W(item.hDC,parts[i],length,&size);
   x+=size.cx;
  }
  RestoreDC(item.hDC,saved);
  return true;
 }
 if(item.CtlType==ODT_STATIC && item.CtlID>=AppIconFirst){
  const bool resolution=item.CtlID>=ResolutionIconFirst;
  const auto& icons=resolution?resolutionIcons_:icons_;
  const auto& checks=resolution?resolutionChecks_:apps_;
  const size_t index=item.CtlID-(resolution?ResolutionIconFirst:AppIconFirst);
  if(index>=icons.size() || icons[index]!=item.hwndItem)return false;
  static HBRUSH appBackground=CreateSolidBrush(RGB(30,33,38));
  static HBRUSH resolutionBackground=CreateSolidBrush(customCardFill);
  FillRect(item.hDC,&item.rcItem,resolution?resolutionBackground:appBackground);
  const auto icon=resolution?uiicons::CategoryIcon::Game:appDefinitions_[index].icon;
  uiicons::drawCategory(item.hDC,item.rcItem,dpi_,icon,IsWindowEnabled(checks[index])!=FALSE);
  return true;
 }
 const bool audioChoice=item.CtlID==AudioExpand&&item.hwndItem==audioExpand_;
 if(item.CtlType==ODT_BUTTON && (audioChoice||(item.CtlID>=ColorExpandFirst && item.CtlID<ColorSliderFirst))){
  const size_t index=audioChoice?0:item.CtlID-ColorExpandFirst;
  if(!audioChoice&&(index>=colorExpand_.size()||colorExpand_[index]!=item.hwndItem))return false;
  const bool enabled=IsWindowEnabled(item.hwndItem)!=FALSE;
  const bool hot=enabled&&hover_&&hover_->actionHovered(item.hwndItem);
  const bool open=audioChoice?audioOpen_:static_cast<int>(index)==colorOpen_;
  const auto ink=enabled?RGB(235,237,240):RGB(165,175,185);
  const RECT bounds=item.rcItem;
  HBRUSH fill=CreateSolidBrush(hot?RGB(39,44,52):audioChoice?customCardFill:colorPanel);
  FillRect(item.hDC,&bounds,fill);DeleteObject(fill);
  RECT arrow=bounds;
  arrow.left=arrow.right-MulDiv(20,dpi_,96);
  if(enabled)uiicons::draw(item.hDC,arrow,dpi_,open?uiicons::Icon::ChevronDown:uiicons::Icon::ChevronRight,
                          open||hot?RGB(255,159,69):ink,13);
  RECT icon=bounds;
  icon.left+=MulDiv(3,dpi_,96);
  icon.right=icon.left+MulDiv(16,dpi_,96);
  if(!audioChoice)uiicons::drawCategory(item.hDC,icon,dpi_,uiicons::CategoryIcon::Game,enabled);
  RECT label=bounds;
  label.left+=MulDiv(audioChoice?4:25,dpi_,96);
  label.right=enabled?arrow.left:bounds.right;
  wchar_t text[256]{};
  GetWindowTextW(item.hwndItem,text,256);
  HGDIOBJ oldFont=SelectObject(item.hDC,font_);
  SetBkMode(item.hDC,TRANSPARENT);SetTextColor(item.hDC,ink);
  RECT measured=label;
  DrawTextW(item.hDC,text,-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
  label.top+=std::max(0L,((bounds.bottom-bounds.top)-(measured.bottom-measured.top))/2);
  DrawTextW(item.hDC,text,-1,&label,DT_WORDBREAK|DT_END_ELLIPSIS|DT_NOPREFIX);
  SelectObject(item.hDC,oldFont);
  if(controlfocus::visible(item))controlfocus::draw(item.hDC,bounds,dpi_);
  return true;
 }
 if(item.CtlType!=ODT_BUTTON || item.CtlID>=AppFirst)return false;
 if(item.CtlID==MissingToggle){
  RECT r=item.rcItem;
  const bool enabled=!(item.itemState&ODS_DISABLED)&&IsWindowEnabled(item.hwndItem);
  const bool hot=enabled&&appsHover_&&appsHover_->actionHovered(item.hwndItem);
  const COLORREF ink=!enabled?RGB(105,110,117):hot?RGB(255,159,69):RGB(235,237,240);
  HBRUSH bg=CreateSolidBrush((item.itemState&ODS_SELECTED)?RGB(60,66,75):RGB(39,44,52));
  HPEN edge=CreatePen(PS_SOLID,1,hot?ink:RGB(65,72,82));
  HGDIOBJ oldBrush=SelectObject(item.hDC,bg),oldPen=SelectObject(item.hDC,edge);
  const int radius=MulDiv(8,dpi_,96);
  RoundRect(item.hDC,r.left,r.top,r.right,r.bottom,radius,radius);
  SelectObject(item.hDC,oldBrush);
  SelectObject(item.hDC,oldPen);
  DeleteObject(bg);
  DeleteObject(edge);
  RECT hint=r;
  hint.left+=MulDiv(6,dpi_,96);
  hint.right=hint.left+MulDiv(16,dpi_,96);
  uiicons::draw(item.hDC,hint,dpi_,missingExpanded_?uiicons::Icon::ChevronDown:uiicons::Icon::ChevronRight,ink,13);
  wchar_t text[128]{};
  GetWindowTextW(item.hwndItem,text,128);
  RECT label=r;
  label.left=hint.right+MulDiv(4,dpi_,96);
  SetBkMode(item.hDC,TRANSPARENT);
  SetTextColor(item.hDC,ink);
  DrawTextW(item.hDC,text,-1,&label,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
  if(controlfocus::visible(item))controlfocus::draw(item.hDC,r,dpi_);
  return true;
 }
 bool run=item.CtlID==Run;const bool enabled=!(item.itemState&ODS_DISABLED)&&IsWindowEnabled(item.hwndItem);const bool hot=enabled&&hover_&&hover_->actionHovered(item.hwndItem);COLORREF bg=run?RGB(17,19,22):RGB(39,44,52);
 if(item.itemState & ODS_SELECTED) bg=run?RGB(35,33,30):RGB(60,66,75);
 COLORREF border=run?bg:(hot||(enabled&&item.CtlID==ProfileSave&&profileUnsaved_))?(item.CtlID==ProfileDelete?RGB(240,100,100):RGB(255,159,69)):RGB(65,72,82);
 const bool cancel=item.CtlID==CancelLaunch;
 if(cancel){
  bg=!enabled?RGB(73,51,55):item.itemState&ODS_SELECTED?RGB(133,55,64):hot?RGB(176,82,91):RGB(153,67,76);
  border=!enabled?RGB(113,81,86):hot?RGB(236,147,153):RGB(210,120,128);
 }
 HBRUSH brush=CreateSolidBrush(bg);HPEN pen=CreatePen(PS_SOLID,1,border);HGDIOBJ oldBrush=SelectObject(item.hDC,brush),oldPen=SelectObject(item.hDC,pen);
 RECT r=item.rcItem;RoundRect(item.hDC,r.left,r.top,r.right,r.bottom,MulDiv(8,dpi_,96),MulDiv(8,dpi_,96));SelectObject(item.hDC,oldBrush);SelectObject(item.hDC,oldPen);DeleteObject(brush);DeleteObject(pen);
 if(item.CtlID==Language){
  const int w=MulDiv(23,dpi_,96),h=MulDiv(15,dpi_,96),gap=MulDiv(8,dpi_,96),x=r.left+(r.right-r.left-2*w-gap)/2,y=r.top+(r.bottom-r.top-h)/2,scale=4,W=w*scale,H=h*scale;
  HDC mem=CreateCompatibleDC(item.hDC);HBITMAP bitmap=CreateCompatibleBitmap(item.hDC,2*W+gap*scale,H);HGDIOBJ oldBitmap=SelectObject(mem,bitmap);
  RECT all{0,0,2*W+gap*scale,H};HBRUSH base=CreateSolidBrush(bg);FillRect(mem,&all,base);DeleteObject(base);
  COLORREF colors[]={enabled?RGB(18,18,18):RGB(50,50,50),enabled?RGB(221,37,51):RGB(90,90,90),enabled?RGB(255,207,57):RGB(125,125,125)};
  for(int i=0;i<3;i++){RECT stripe{0,H*i/3,W,H*(i+1)/3};HBRUSH b=CreateSolidBrush(colors[i]);FillRect(mem,&stripe,b);DeleteObject(b);}
  int ux=W+gap*scale;RECT uk{ux,0,ux+W,H};HBRUSH blue=CreateSolidBrush(enabled?RGB(33,59,121):RGB(65,65,65));FillRect(mem,&uk,blue);DeleteObject(blue);
  int saved=SaveDC(mem);IntersectClipRect(mem,ux,0,ux+W,H);HPEN white=CreatePen(PS_SOLID,std::max(1,3*H/15),enabled?RGB(255,255,255):RGB(125,125,125)),red=CreatePen(PS_SOLID,std::max(1,5*H/60),enabled?RGB(207,37,60):RGB(90,90,90));HGDIOBJ old=SelectObject(mem,white);
  auto diagonals=[&](){MoveToEx(mem,ux,0,nullptr);LineTo(mem,ux+W,H);MoveToEx(mem,ux+W,0,nullptr);LineTo(mem,ux,H);};auto cross=[&](){MoveToEx(mem,ux+W/2,0,nullptr);LineTo(mem,ux+W/2,H);MoveToEx(mem,ux,H/2,nullptr);LineTo(mem,ux+W,H/2);};diagonals();SelectObject(mem,red);diagonals();HPEN crossWhite=CreatePen(PS_SOLID,std::max(1,H/3),enabled?RGB(255,255,255):RGB(125,125,125)),crossRed=CreatePen(PS_SOLID,std::max(1,H/5),enabled?RGB(207,37,60):RGB(90,90,90));SelectObject(mem,crossWhite);cross();SelectObject(mem,crossRed);cross();SelectObject(mem,old);DeleteObject(white);DeleteObject(red);DeleteObject(crossWhite);DeleteObject(crossRed);RestoreDC(mem,saved);
  SetStretchBltMode(item.hDC,HALFTONE);SetBrushOrgEx(item.hDC,0,0,nullptr);StretchBlt(item.hDC,x,y,2*w+gap,h,mem,0,0,2*W+gap*scale,H,SRCCOPY);
  SelectObject(mem,oldBitmap);DeleteObject(bitmap);DeleteDC(mem);
  HBRUSH flagBorder=CreateSolidBrush(enabled?RGB(156,163,173):RGB(92,99,108));
  const RECT germanFlag{x,y,x+w,y+h};
  const RECT englishFlag{x+w+gap,y,x+2*w+gap,y+h};
  FrameRect(item.hDC,&germanFlag,flagBorder);
  FrameRect(item.hDC,&englishFlag,flagBorder);
  DeleteObject(flagBorder);
  if(controlfocus::visible(item))controlfocus::draw(item.hDC,r,dpi_);return true;
 } if(run && uiicons::drawLaunch(item.hDC,r,dpi_,false,hot,enabled)){if(controlfocus::visible(item))controlfocus::draw(item.hDC,r,dpi_);return true;} if(run){int cx=(r.left+r.right)/2,cy=(r.top+r.bottom)/2;int half=MulDiv(18,dpi_,96),corner=MulDiv(8,dpi_,96),thickness=std::max(1,MulDiv(3,dpi_,96));COLORREF marks=!enabled?RGB(105,110,117):hot?RGB(255,159,69):RGB(242,243,245),arrow=!enabled?RGB(105,110,117):hot?RGB(255,197,125):RGB(255,157,60);HPEN white=CreatePen(PS_SOLID,thickness,marks);HGDIOBJ old=SelectObject(item.hDC,white);for(int sx:{-1,1})for(int sy:{-1,1}){int x=cx+sx*half,y=cy+sy*half;MoveToEx(item.hDC,x-sx*corner,y,nullptr);LineTo(item.hDC,x,y);LineTo(item.hDC,x,y-sy*corner);}SelectObject(item.hDC,old);DeleteObject(white);POINT triangle[]={{cx-MulDiv(7,dpi_,96),cy-MulDiv(10,dpi_,96)},{cx-MulDiv(7,dpi_,96),cy+MulDiv(10,dpi_,96)},{cx+MulDiv(11,dpi_,96),cy}};HBRUSH orange=CreateSolidBrush(arrow);HPEN orangePen=CreatePen(PS_SOLID,1,arrow);HGDIOBJ oldBrush=SelectObject(item.hDC,orange),oldPen=SelectObject(item.hDC,orangePen);Polygon(item.hDC,triangle,3);SelectObject(item.hDC,oldBrush);SelectObject(item.hDC,oldPen);DeleteObject(orange);DeleteObject(orangePen);if(controlfocus::visible(item))controlfocus::draw(item.hDC,r,dpi_);return true;}
 if(cancel){
  const COLORREF ink=enabled?RGB(255,244,240):RGB(193,162,165);
  RECT glyph=r,label=r;
  glyph.left+=MulDiv(15,dpi_,96);
  glyph.right=glyph.left+MulDiv(22,dpi_,96);
  uiicons::draw(item.hDC,glyph,dpi_,uiicons::Icon::Stop,ink,20);
  label.left=glyph.right+MulDiv(9,dpi_,96);
  label.right-=MulDiv(10,dpi_,96);
  wchar_t text[64]{};
  GetWindowTextW(item.hwndItem,text,64);
  const auto font=SelectObject(item.hDC,sectionFont_);
  SetBkMode(item.hDC,TRANSPARENT);
  SetTextColor(item.hDC,ink);
  DrawTextW(item.hDC,text,-1,&label,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
  SelectObject(item.hDC,font);
  if(controlfocus::visible(item))controlfocus::draw(item.hDC,r,dpi_);
  return true;
 }
 using uiicons::Icon;
 const COLORREF ink=!enabled?RGB(105,110,117):item.CtlID==ProfileDelete
  ?(hot?RGB(240,100,100):RGB(241,170,170)):(hot?RGB(255,159,69):RGB(242,243,245));
 RECT glyph=r,label=r;
 auto paint=[&](Icon icon){return uiicons::draw(item.hDC,glyph,dpi_,icon,ink);};
 bool showLabel=false;
 switch(item.CtlID){
  case ProfileCreate:showLabel=!paint(Icon::Create);break;
  case ProfileSave:showLabel=!paint(Icon::Save);break;
  case ProfileDelete:showLabel=!paint(Icon::Delete);break;
  case Settings:showLabel=!paint(Icon::Settings);break;
  case Shortcut:showLabel=!paint(Icon::Shortcut);break;
  case Diagnostics:showLabel=!paint(Icon::Info);break;
  case Restore:
   glyph.left+=MulDiv(10,dpi_,96);
   glyph.right=glyph.left+MulDiv(19,dpi_,96);
   if(paint(Icon::Restore))label.left=glyph.right+MulDiv(5,dpi_,96);
   showLabel=true;
   break;
  default:showLabel=true;break;
 }
 if(showLabel){
  wchar_t text[256]{};
  GetWindowTextW(item.hwndItem,text,256);
  if(item.CtlID==Scan){
   const int icon=MulDiv(18,dpi_,96),gap=MulDiv(8,dpi_,96),padding=MulDiv(8,dpi_,96);
   RECT measured{};
   DrawTextW(item.hDC,text,-1,&measured,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX);
   const int textWidth=std::min<int>(measured.right,r.right-r.left-2*padding-icon-gap);
   if(textWidth>0){
    glyph.left=r.left+(r.right-r.left-icon-gap-textWidth)/2;
    glyph.right=glyph.left+icon;
    const COLORREF windowInk=enabled?RGB(235,237,240):ink;
    const COLORREF arrowInk=!enabled?ink:hot?RGB(255,197,125):RGB(255,159,69);
    if(uiicons::draw(item.hDC,glyph,dpi_,Icon::Scan,windowInk,18,arrowInk)){
     label.left=glyph.right+gap;
     label.right=label.left+textWidth;
    }
   }
  }
  SetBkMode(item.hDC,TRANSPARENT);
  SetTextColor(item.hDC,ink);
  DrawTextW(item.hDC,text,-1,&label,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 }
 if(controlfocus::visible(item))controlfocus::draw(item.hDC,r,dpi_);
 return true;
}
void View::setAppState(size_t i,bool checked,bool enabled){if(i>=apps_.size())return;if(i<appDefinitions_.size()&&!appDefinitions_[i].startable){checked=false;enabled=false;}bool oldChecked=SendMessageW(apps_[i],BM_GETCHECK,0,0)==BST_CHECKED;bool oldEnabled=IsWindowEnabled(apps_[i])!=FALSE;if(oldChecked!=checked)SendMessageW(apps_[i],BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);if(oldEnabled!=enabled){EnableWindow(apps_[i],enabled);if(icons_[i])InvalidateRect(icons_[i],nullptr,FALSE);}if((oldChecked!=checked||oldEnabled!=enabled)&&appsHover_)appsHover_->refreshRow(static_cast<int>(i));}
void View::setAppEditingEnabled(bool enabled){
 for(size_t i=0;i<apps_.size();++i)
  EnableWindow(apps_[i],enabled&&appDefinitions_[i].available&&appDefinitions_[i].selectable&&appDefinitions_[i].startable);
}
void View::scrollPane(Pane& pane,int offset){
 offset=std::clamp(offset,0,pane.limit);
 if(offset==pane.offset)return;
 pane.offset=offset;
 pane.dirty=true;
 RECT client{};
 GetClientRect(parent_,&client);
 layout(client.right,client.bottom);
}
RECT View::scrollThumb(const Pane& pane) const {
 RECT client{};
 GetClientRect(pane.window,&client);
 if(!pane.limit)return {};
 const int inset=MulDiv(4,dpi_,96);
 const int track=std::max(0,pane.page-2*inset);
 const int minimum=std::min(track,MulDiv(24,dpi_,96));
 const int height=std::clamp(MulDiv(track,pane.page,pane.page+pane.limit),minimum,track);
 const int top=inset+MulDiv(track-height,pane.offset,pane.limit);
 return {client.right-MulDiv(10,dpi_,96),top,client.right-inset,top+height};
}
void View::mouseWheel(WPARAM command, LPARAM screenPoint){
 if(GET_KEYSTATE_WPARAM(command)&(MK_CONTROL|MK_SHIFT))return;
 POINT cursor{GET_X_LPARAM(screenPoint),GET_Y_LPARAM(screenPoint)};
 for(Pane* pane:{&appPane_,&displayPane_,&logPane_}){
  RECT bounds{};
  if(!(GetWindowLongPtrW(pane->window,GWL_STYLE)&WS_VISIBLE)
     ||!GetWindowRect(pane->window,&bounds)||!PtInRect(&bounds,cursor))continue;
  const bool logCard=pane==&logPane_;
  if(!logCard&&!pane->limit)return;
  pane->wheel+=GET_WHEEL_DELTA_WPARAM(command);
  const int steps=pane->wheel/WHEEL_DELTA;
  pane->wheel%=WHEEL_DELTA;
  if(!steps)return;
  UINT lines=3;
  SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&lines,0);
  if(logCard){
   const auto metrics=scrollMetrics(logScroll_,log_);
   const int distance=lines==WHEEL_PAGESCROLL?metrics.visible:static_cast<int>(lines);
   const int last=std::max(0,metrics.lines-metrics.visible);
   const int target=std::clamp(metrics.first-steps*distance,0,last);
   if(target!=metrics.first){
    SendMessageW(log_,EM_LINESCROLL,0,target-metrics.first);
    InvalidateRect(logScroll_,nullptr,FALSE);
   }
   return;
  }
  const int distance=lines==WHEEL_PAGESCROLL?pane->page:MulDiv(23*static_cast<int>(lines),dpi_,96);
  scrollPane(*pane,pane->offset-steps*distance);
  break;
 }
}
void View::revealFocusedControl(){
 const auto focus=GetFocus();
 for(Pane* pane:{&appPane_,&displayPane_,&logPane_}){
  if(!pane->limit||!IsChild(pane->window,focus))continue;
  RECT bounds{};
  GetWindowRect(focus,&bounds);
  MapWindowPoints(nullptr,pane->window,reinterpret_cast<POINT*>(&bounds),2);
  if(bounds.top<0)scrollPane(*pane,pane->offset+bounds.top);
  else if(bounds.bottom>pane->page)scrollPane(*pane,pane->offset+bounds.bottom-pane->page);
  break;
 }
}
LRESULT View::paneInput(void* context,HWND window,UINT message,WPARAM wp,LPARAM lp){
 auto& view=*static_cast<View*>(context);
 const bool apps=window==view.appPane_.window;
 auto& pane=apps?view.appPane_:window==view.displayPane_.window?view.displayPane_:view.logPane_;
 if(message==WM_PAINT||message==WM_PRINTCLIENT){
  const auto dc=reinterpret_cast<HDC>(wp);
  RECT bounds{};
  GetClientRect(window,&bounds);
  static HBRUSH appBackground=CreateSolidBrush(colorPanel);
  static HBRUSH displayBackground=CreateSolidBrush(RGB(17,19,22));
  FillRect(dc,&bounds,apps?appBackground:displayBackground);
  view.paintDecorations(dc,pane.decorations,apps);
  if(!apps&&pane.limit){
   static HBRUSH trackBrush=CreateSolidBrush(RGB(42,46,53));
   const RECT track{bounds.right-MulDiv(13,view.dpi_,96),MulDiv(4,view.dpi_,96),
                    bounds.right-MulDiv(3,view.dpi_,96),bounds.bottom-MulDiv(4,view.dpi_,96)};
   FillRect(dc,&track,trackBrush);
  }
  const auto thumb=view.scrollThumb(pane);
  if(!IsRectEmpty(&thumb)){
   static HBRUSH normal=CreateSolidBrush(RGB(83,89,98)),dragging=CreateSolidBrush(RGB(255,159,69));
   FillRect(dc,&thumb,pane.drag<0?normal:dragging);
  }
  return 0;
 }
 if(message==WM_MOUSEWHEEL){view.mouseWheel(wp,lp);return 0;}
 if(message==WM_VSCROLL){
  const int increment=MulDiv(30,view.dpi_,96);
  int offset=pane.offset;
  switch(LOWORD(wp)){
   case SB_LINEUP:offset-=increment;break;
   case SB_LINEDOWN:offset+=increment;break;
   case SB_PAGEUP:offset-=pane.page;break;
   case SB_PAGEDOWN:offset+=pane.page;break;
   case SB_TOP:offset=0;break;
   case SB_BOTTOM:offset=pane.limit;break;
  }
  view.scrollPane(pane,offset);
  return 0;
 }
 const auto thumb=view.scrollThumb(pane);
 if(message==WM_LBUTTONDOWN&&pane.limit&&GET_X_LPARAM(lp)>=thumb.left-MulDiv(3,view.dpi_,96)){
  const int y=GET_Y_LPARAM(lp);
  if(y>=thumb.top&&y<thumb.bottom){
   pane.drag=y-thumb.top;
   SetCapture(window);
   InvalidateRect(window,&thumb,FALSE);
  }else view.scrollPane(pane,pane.offset+(y<thumb.top?-pane.page:pane.page));
  return 0;
 }
 if(message==WM_MOUSEMOVE&&pane.drag>=0){
  const int inset=MulDiv(4,view.dpi_,96);
  const int travel=std::max(1,pane.page-2*inset-static_cast<int>(thumb.bottom-thumb.top));
  view.scrollPane(pane,MulDiv(GET_Y_LPARAM(lp)-pane.drag-inset,pane.limit,travel));
  return 0;
 }
 if(message==WM_LBUTTONUP&&GetCapture()==window)ReleaseCapture();
 if(message==WM_CAPTURECHANGED&&pane.drag>=0){
  pane.drag=-1;
  InvalidateRect(window,&thumb,FALSE);
 }
 if(apps&&view.appsHover_)view.appsHover_->handleParentMouse(message,lp);
 return 0;
}
void View::refreshAppRow(size_t i){if(appsHover_&&i<apps_.size())appsHover_->refreshRow(static_cast<int>(i));}
void View::toggleMissing(){missingExpanded_=!missingExpanded_;InvalidateRect(missingToggle_,nullptr,FALSE);RECT r{};GetClientRect(parent_,&r);layout(r.right,r.bottom);}
void View::mouseMessage(UINT message,LPARAM coordinates){if(hover_)hover_->handleParentMouse(message,coordinates);}
void View::setApplyResolution(bool checked){
 if(applyResolution()!=checked)SendMessageW(apply_,BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);
}
bool View::applyResolution()const{return SendMessageW(apply_,BM_GETCHECK,0,0)==BST_CHECKED;}
}
