#include "Gui.h"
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
constexpr int colorEditorLine=27,colorEditorHeight=colorEditorLine*5+8;
constexpr COLORREF colorPanel=RGB(30,33,38);
constexpr int profileNoticeSpace=23;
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
 RECT er{},br{};GetClientRect(edit,&er);GetClientRect(bar,&br);HDC dc=GetDC(edit);HFONT f=reinterpret_cast<HFONT>(SendMessageW(edit,WM_GETFONT,0,0));HGDIOBJ old=f?SelectObject(dc,f):nullptr;TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);if(old)SelectObject(dc,old);ReleaseDC(edit,dc);
 int lineHeight=std::max(1,static_cast<int>(tm.tmHeight+tm.tmExternalLeading));int visible=std::max(1,static_cast<int>((er.bottom-er.top)/lineHeight));int lines=std::max(1,static_cast<int>(SendMessageW(edit,EM_GETLINECOUNT,0,0)));int first=static_cast<int>(SendMessageW(edit,EM_GETFIRSTVISIBLELINE,0,0));int track=std::max(1,static_cast<int>(br.bottom-br.top));int thumb=std::min(track,std::max(16,MulDiv(track,std::min(lines,visible),lines)));int maximum=std::max(0,lines-visible);int top=maximum?MulDiv(std::min(first,maximum),track-thumb,maximum):0;return {lines,visible,first,top,thumb,track};
}
void moveLog(HWND bar,HWND edit,int y,int offset){auto m=scrollMetrics(bar,edit);int maximum=std::max(0,m.lines-m.visible);int available=std::max(1,m.track-m.thumb);int wanted=std::clamp(MulDiv(std::clamp(y-offset,0,available),maximum,available),0,maximum);SendMessageW(edit,EM_LINESCROLL,0,wanted-m.first);InvalidateRect(bar,nullptr,FALSE);}
LRESULT CALLBACK darkScrollProc(HWND bar,UINT msg,WPARAM wp,LPARAM lp){HWND edit=reinterpret_cast<HWND>(GetWindowLongPtrW(bar,GWLP_USERDATA));static int dragOffset=0;switch(msg){case WM_ERASEBKGND:return 1;case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(bar,&ps);RECT r{};GetClientRect(bar,&r);HBRUSH bg=CreateSolidBrush(RGB(30,33,38));FillRect(dc,&r,bg);DeleteObject(bg);if(edit){auto m=scrollMetrics(bar,edit);RECT thumb{r.left+2,m.top+2,r.right-2,m.top+m.thumb-2};if(m.lines>m.visible&&thumb.right>thumb.left&&thumb.bottom>thumb.top){HBRUSH b=CreateSolidBrush(GetPropW(bar,L"CS2ScrollHover")?RGB(255,159,69):RGB(83,89,98));FillRect(dc,&thumb,b);DeleteObject(b);}}EndPaint(bar,&ps);return 0;}case WM_LBUTTONDOWN:if(edit){auto m=scrollMetrics(bar,edit);int y=GET_Y_LPARAM(lp);dragOffset=(y>=m.top&&y<m.top+m.thumb)?y-m.top:m.thumb/2;SetCapture(bar);moveLog(bar,edit,y,dragOffset);}return 0;case WM_MOUSEMOVE:if(edit){auto m=scrollMetrics(bar,edit);int y=GET_Y_LPARAM(lp);bool hot=m.lines>m.visible && y>=m.top && y<m.top+m.thumb;bool was=GetPropW(bar,L"CS2ScrollHover")!=nullptr;if(hot!=was){if(hot){SetPropW(bar,L"CS2ScrollHover",reinterpret_cast<HANDLE>(1));TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,bar,0};TrackMouseEvent(&track);}else RemovePropW(bar,L"CS2ScrollHover");InvalidateRect(bar,nullptr,FALSE);}if(GetCapture()==bar)moveLog(bar,edit,y,dragOffset);}return 0;case WM_MOUSELEAVE:if(RemovePropW(bar,L"CS2ScrollHover"))InvalidateRect(bar,nullptr,FALSE);return 0;case WM_NCDESTROY:RemovePropW(bar,L"CS2ScrollHover");return DefWindowProcW(bar,msg,wp,lp);case WM_LBUTTONUP:if(GetCapture()==bar)ReleaseCapture();return 0;case WM_MOUSEWHEEL:if(edit){SendMessageW(edit,WM_MOUSEWHEEL,wp,lp);InvalidateRect(bar,nullptr,FALSE);}return 0;default:return DefWindowProcW(bar,msg,wp,lp);}}
LRESULT CALLBACK logEditProc(HWND edit,UINT msg,WPARAM wp,LPARAM lp){LRESULT result=CallWindowProcW(logOriginal,edit,msg,wp,lp);if(msg==WM_MOUSEWHEEL||msg==WM_KEYUP||msg==WM_VSCROLL||msg==WM_SIZE||msg==WM_SETTEXT||msg==EM_REPLACESEL){HWND bar=reinterpret_cast<HWND>(GetPropW(edit,L"CS2DarkLogScroll"));if(bar)InvalidateRect(bar,nullptr,FALSE);}return result;}
}
View::~View(){if(font_)DeleteObject(font_);if(appFont_)DeleteObject(appFont_);if(titleFont_)DeleteObject(titleFont_);if(valueFont_)DeleteObject(valueFont_);if(headingFont_)DeleteObject(headingFont_);if(sectionFont_)DeleteObject(sectionFont_);}
HWND View::make(const wchar_t* type,const wchar_t* text,DWORD style,int id){HWND h=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|((wcscmp(type,L"BUTTON")==0 && (style & BS_TYPEMASK)==BS_PUSHBUTTON)?((style & ~BS_TYPEMASK)|BS_OWNERDRAW):style),0,0,10,10,parent_,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance_,nullptr);SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(font_),TRUE);return h;}
void View::create(HWND p,HINSTANCE i){parent_=p;instance_=i;hover_=std::make_unique<hover::Tracker>(p);font_=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); appFont_=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); titleFont_=CreateFontW(-28,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); valueFont_=CreateFontW(-21,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");headingFont_=CreateFontW(-16,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");sectionFont_=CreateFontW(-14,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI"); for(auto& group:groups_)group=make(L"STATIC",L"",SS_NOPREFIX,0);title_=make(L"STATIC",L"GameCompReady",SS_OWNERDRAW,Title); SendMessageW(title_,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont_),TRUE);version_=make(L"STATIC",L"Native Entwicklungsversion",0,0);diagnostic_=make(L"BUTTON",L"Informationen",BS_PUSHBUTTON,Diagnostics);language_=make(L"BUTTON",L"DE",BS_PUSHBUTTON,Language);scan_=make(L"BUTTON",L"Installierte Programme suchen",BS_PUSHBUTTON,Scan);profileLabel_=make(L"STATIC",L"Profil:",0,0);profileNotice_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX|SS_ENDELLIPSIS,0);appsTitle_=make(L"STATIC",L"Programme",0,0);appsCount_=make(L"STATIC",L"",0,0);missingToggle_=make(L"BUTTON",L"",BS_PUSHBUTTON,MissingToggle);profile_=make(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,Profile);comboOriginal=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(profile_,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(darkComboProc)));name_=make(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,ProfileName);nameOriginal=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(name_,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(nameEditProc)));create_=make(L"BUTTON",L"+",BS_PUSHBUTTON,ProfileCreate);save_=make(L"BUTTON",L"Speichern",BS_PUSHBUTTON,ProfileSave);del_=make(L"BUTTON",L"Löschen",BS_PUSHBUTTON,ProfileDelete);apply_=make(L"BUTTON",L"CS2-Auflösung übernehmen",BS_AUTOCHECKBOX,ApplyResolution);checkboxstyle::attach(apply_);game_=make(L"STATIC",L"CS2-Auflösung: –",0,0);original_=make(L"STATIC",L"Ursprüngliche Auflösung",0,0);displayHeading_=make(L"STATIC",L"Anzeigeoptionen",0,0);displayAdapter_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX|SS_ENDELLIPSIS,0);gameNumber_=make(L"STATIC",L"–",0,0);originalNumber_=make(L"STATIC",L"–",0,0);gameHint_=make(L"STATIC",L"",0,0);originalHint_=make(L"STATIC",L"",0,0);logTitle_=make(L"STATIC",L"Startprotokoll",0,0);SendMessageW(gameNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);SendMessageW(originalNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);log_=logview::create(parent_,instance_,0,font_);richLog_=log_!=nullptr;if(!log_){log_=make(L"EDIT",L"",WS_BORDER|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL,0);if(log_)SetWindowTextW(log_,L"Farbiges Protokoll nicht verfügbar / Colored log unavailable.\r\n");}WNDCLASSW sc{};sc.lpfnWndProc=darkScrollProc;sc.hInstance=instance_;sc.lpszClassName=scrollClass;sc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&sc);logScroll_=CreateWindowExW(0,scrollClass,L"",WS_CHILD|WS_VISIBLE,0,0,10,10,parent_,nullptr,instance_,nullptr);SetWindowLongPtrW(logScroll_,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(log_));SetPropW(log_,L"CS2DarkLogScroll",logScroll_);logOriginal=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(log_,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(logEditProc)));statusLabel_=make(L"STATIC",L"Status",0,0);summary_=make(L"STATIC",L"",SS_RIGHT,0);status_=make(L"STATIC",L"Bereit",0,0);shortcut_=make(L"BUTTON",L"Desktoplink",BS_PUSHBUTTON,Shortcut);settings_=make(L"BUTTON",L"Einstellungen",BS_PUSHBUTTON,Settings);restore_=make(L"BUTTON",L"Anzeige zurücksetzen",BS_PUSHBUTTON,Restore);run_=make(L"BUTTON",L"RUN",BS_PUSHBUTTON,Run); for(HWND h:{appsTitle_,logTitle_,displayHeading_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);for(HWND h:{groups_[0],groups_[1],groups_[2],groups_[3],groups_[4],game_,original_,profileLabel_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE); HMODULE lib=LoadLibraryExW(L"comctl32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32); if(lib){auto address=GetProcAddress(lib,"InitCommonControlsEx"); using InitFn=BOOL(WINAPI*)(const INITCOMMONCONTROLSEX*); InitFn init=nullptr; static_assert(sizeof(init)==sizeof(address),"pointer size");std::memcpy(&init,&address,sizeof(init));INITCOMMONCONTROLSEX initInfo{sizeof(initInfo),ICC_WIN95_CLASSES};if(init)init(&initInfo);tooltip_=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,parent_,nullptr,instance_,nullptr); hover_->attachAction(missingToggle_);hover_->attachAction(scan_);hover_->attachAction(profile_);hover_->attachAction(name_);hover_->attachRowPart(apply_,0,apply_);HWND controls[]={create_,save_,del_,settings_,shortcut_,restore_,run_,diagnostic_,language_};for(HWND control:controls){hover_->attachAction(control);TOOLINFOW tool{};tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;tool.hwnd=parent_;tool.uId=reinterpret_cast<UINT_PTR>(control);tool.lpszText=const_cast<wchar_t*>(L" ");SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tool));} TOOLINFOW missingTip{};missingTip.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));missingTip.uFlags=TTF_IDISHWND|TTF_SUBCLASS;missingTip.hwnd=parent_;missingTip.uId=reinterpret_cast<UINT_PTR>(missingToggle_);missingTip.lpszText=const_cast<wchar_t*>(L"Nicht gefunden; kann installiert sein");SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&missingTip)); TOOLINFOW logo{};logo.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));logo.uFlags=TTF_SUBCLASS;logo.hwnd=parent_;logo.uId=1;logo.lpszText=const_cast<wchar_t*>(L"GameCompReady");SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&logo));}}
void View::layout(int w,int h){
 UINT dpi=GetDpiForWindow(parent_);if(!dpi)dpi=96;
 if(dpi!=dpi_){dpi_=dpi;
 HFONT old=font_,oldApp=appFont_,oldTitle=titleFont_,oldValue=valueFont_,oldHeading=headingFont_,oldSection=sectionFont_;
 font_=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 appFont_=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");for(HWND label:labels_)SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(appFont_),TRUE);
 valueFont_=CreateFontW(-MulDiv(21,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 titleFont_=CreateFontW(-MulDiv(28,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 headingFont_=CreateFontW(-MulDiv(16,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");sectionFont_=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 EnumChildWindows(parent_,[](HWND child,LPARAM value)->BOOL{SendMessageW(child,WM_SETFONT,static_cast<WPARAM>(value),TRUE);return TRUE;},reinterpret_cast<LPARAM>(font_));SendMessageW(title_,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont_),TRUE);SendMessageW(gameNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);SendMessageW(originalNumber_,WM_SETFONT,reinterpret_cast<WPARAM>(valueFont_),TRUE);for(HWND h:{appsTitle_,logTitle_,displayHeading_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont_),TRUE);for(HWND h:{groups_[0],groups_[1],groups_[2],groups_[3],groups_[4],game_,original_,profileLabel_})SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);for(HWND label:labels_)SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(appFont_),TRUE);if(colorHeading_)SendMessageW(colorHeading_,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);if(old)DeleteObject(old);if(oldApp)DeleteObject(oldApp);if(oldTitle)DeleteObject(oldTitle);if(oldValue)DeleteObject(oldValue);if(oldHeading)DeleteObject(oldHeading);if(oldSection)DeleteObject(oldSection);}
 w=MulDiv(w,96,dpi);h=MulDiv(h,96,dpi);logicalWidth_=w;int viewport=h;const bool compactHeader=w<460;headerOffset_=compactHeader?62:w<710?44:0;
 const int margin=24,gap=12;
 const bool stacked=w<710;
 const int left=stacked?w-2*margin:std::max(180,(w-2*margin-gap)*45/100);
 const int rx=stacked?margin:margin+left+gap,rw=std::max(100,w-rx-margin);
 const int nameOffset=w<410?44:0, profileOffset=nameOffset+profileNoticeSpace;
 int footerOffset=w<460?50:0;int visibleHeight=0,missingHeight=0;rowHeights_.assign(apps_.size(),35);int measureLeft=left;HDC measureDC=GetDC(parent_);HGDIOBJ measureOld=measureDC?SelectObject(measureDC,appFont_):nullptr;for(size_t i=0;i<apps_.size();++i){wchar_t text[512]{};GetWindowTextW(labels_[i],text,512);RECT needed{0,0,std::max(1,MulDiv(measureLeft-90,dpi_,96)),0};if(measureDC){DrawTextW(measureDC,text,-1,&needed,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);int logical=MulDiv(needed.bottom,96,dpi_);rowHeights_[i]=std::max(35,logical+16);}}if(measureDC){if(measureOld)SelectObject(measureDC,measureOld);ReleaseDC(parent_,measureDC);}bool groupPresent[5]{};for(size_t i=0;i<appDefinitions_.size();++i){if(!appDefinitions_[i].available){missingHeight+=rowHeights_[i]+4;continue;}int group=(i<2||i>=11)?0:i<4?1:(i==5||i==6)?3:i<9?2:4;groupPresent[group]=true;visibleHeight+=rowHeights_[i]+4;}int groupsCount=0;for(bool present:groupPresent)if(present)++groupsCount;int listBottom=240+visibleHeight+groupsCount*23+36+(missingExpanded_?missingHeight:0);resolutionLogY_=(resolutionRows_.empty()?462:std::max(462,358+static_cast<int>(resolutionRows_.size())*56+18))+displayDetailsSpace;leftPanelHeight_=listBottom-176+16;
 const int colorRequirementHeight=rw<400?38:22;
 colorRowHeight_=rw<330?42:32;
 colorTop_=resolutionLogY_-12;
 colorHeight_=colorHeading_?colorRequirementHeight+(colorRows_.empty()?58:
     36+static_cast<int>(colorRows_.size())*colorRowHeight_+(colorOpen_>=0?colorEditorHeight:0)):0;
 if(colorHeight_)resolutionLogY_+=colorHeight_+12;
 rightOffset_=stacked?leftPanelHeight_+gap:0;
 int rightBottom=rightOffset_+resolutionLogY_+250;contentHeight_=std::max(h,std::max({970,listBottom+150,rightBottom+150})+headerOffset_+footerOffset+profileOffset);h=contentHeight_-headerOffset_-footerOffset-profileOffset;
 scrollY_=std::clamp(scrollY_,0,std::max(0,contentHeight_-viewport));
 SCROLLINFO si{sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS,0,contentHeight_-1,static_cast<UINT>(viewport),scrollY_,0};
 SCROLLINFO previous{sizeof(previous),SIF_RANGE|SIF_PAGE|SIF_POS,0,0,0,0,0};
 if(!GetScrollInfo(parent_,SB_VERT,&previous)||previous.nMax!=si.nMax
     ||previous.nPage!=si.nPage||previous.nPos!=si.nPos)SetScrollInfo(parent_,SB_VERT,&si,TRUE);
 auto place=[this,profileOffset](HWND x,int a,int b,int c,int d){int left=MulDiv(a,dpi_,96),top=MulDiv(b+(b>=101?headerOffset_:0)+(b>=176&&x!=profileNotice_?profileOffset:0)-scrollY_,dpi_,96),width=std::max(1,MulDiv(c,dpi_,96)),height=std::max(1,MulDiv(d,dpi_,96));RECT old{};GetWindowRect(x,&old);MapWindowPoints(nullptr,parent_,reinterpret_cast<POINT*>(&old),2);if(old.left!=left||old.top!=top||old.right-old.left!=width||(x!=profile_&&old.bottom-old.top!=height))SetWindowPos(x,nullptr,left,top,width,height,SWP_NOZORDER|SWP_NOACTIVATE);};
 const int scanWidth=compactHeader?std::min(246,std::max(1,w-2*margin-100)):246;
 const int scanLeft=w-margin-scanWidth-(headerOffset_?0:98);
 const int titleRight=compactHeader?w-margin:headerOffset_?w-margin-96:scanLeft-8;
 const int titleWidth=titleRight-(margin+44);
 place(title_,margin+44,27,std::max(1,std::min(300,titleWidth)),36);
 place(version_,margin,70,compactHeader?w-2*margin:headerOffset_?std::max(40,w-292):340,20);
 place(language_,compactHeader?margin:w-margin-88,compactHeader?92:33,88,36);
 place(scan_,scanLeft,compactHeader?92:headerOffset_?74:33,scanWidth,36);
 const int profileNameX=margin+std::max(180,(w-60)*45/100)+gap;
 place(profileLabel_,margin+12,120,52,22);place(profile_,margin+64,114,nameOffset?w-margin-88:profileNameX-margin-76,250);const int profileHeight=MulDiv(26,dpi_,96);if(SendMessageW(profile_,CB_GETITEMHEIGHT,static_cast<WPARAM>(-1),0)!=profileHeight)SendMessageW(profile_,CB_SETITEMHEIGHT,static_cast<WPARAM>(-1),profileHeight);place(name_,nameOffset?margin+12:profileNameX,114+nameOffset,nameOffset?w-210:std::max(80,w-profileNameX-margin-154),32);place(create_,w-margin-150,114+nameOffset,42,32);place(save_,w-margin-100,114+nameOffset,42,32);place(del_,w-margin-50,114+nameOffset,42,32);
 place(profileNotice_,margin+12,158+nameOffset,w-2*margin-24,20);
 place(appsTitle_,margin+16,190,left-32,22);place(appsCount_,margin+16,212,left-32,20);int y=240;std::vector<hover::Row> rows(apps_.size()+1);rowPositions_.assign(apps_.size(),-1);
 auto showRow=[&](size_t i){
  rowPositions_[i]=y;
  int rowHeight=rowHeights_[i];
  place(apps_[i],margin+16,y+(rowHeight-28)/2,22,28);
  if(icons_[i])place(icons_[i],margin+42,y+(rowHeight-16)/2,16,16);
  place(labels_[i],margin+66,y+5,left-90,rowHeight-10);
  for(HWND child:{apps_[i],icons_[i],labels_[i]})setVisible(child,true);
  int top=y-1+headerOffset_+profileOffset-scrollY_;
  RECT rect{MulDiv(32,dpi_,96),MulDiv(top,dpi_,96),MulDiv(32+left-16,dpi_,96),MulDiv(top+rowHeight,dpi_,96)};
  rows[i]={rect,apps_[i]};
  y+=rowHeight+4;
 };
 if(!missingExpanded_)for(size_t i=0;i<apps_.size();++i)if(!appDefinitions_[i].available)
  for(HWND child:{apps_[i],icons_[i],labels_[i]})setVisible(child,false);
 std::vector<size_t> order;order.reserve(apps_.size());for(size_t i=0;i<apps_.size();++i)order.push_back(i);std::stable_sort(order.begin(),order.end(),[this](size_t a,size_t b){return _wcsicmp(appDefinitions_[a].name.c_str(),appDefinitions_[b].name.c_str())<0;});
 for(int group=0;group<5;++group){bool any=false;for(size_t i:order){int g=(i<2||i>=11)?0:i<4?1:(i==5||i==6)?3:i<9?2:4;if(g!=group||!appDefinitions_[i].available)continue;if(!any){place(groups_[group],margin+16,y,left-32,21);setVisible(groups_[group],true);y+=23;any=true;}showRow(i);}if(!any)setVisible(groups_[group],false);}
 missingY_=y;place(missingToggle_,margin+16,y,left-32,32);setVisible(missingToggle_,true);y+=36;
 if(missingExpanded_)for(size_t i:order)if(!appDefinitions_[i].available)showRow(i);
 int applyTop=342+displayDetailsSpace+rightOffset_+headerOffset_+profileOffset-scrollY_;
 RECT applyRect{MulDiv(rx+20,dpi_,96),MulDiv(applyTop,dpi_,96),MulDiv(rx+rw-20,dpi_,96),MulDiv(applyTop+32,dpi_,96)};
 rows[apps_.size()]={applyRect,apply_};
 if(hover_)hover_->setRows(std::move(rows));
 auto placeRight=[&](HWND control,int x,int y,int width,int height){place(control,x,y+rightOffset_,width,height);};
 placeRight(displayHeading_,rx+16,184,rw-32,22);
 placeRight(original_,rx+20,195+displayHeadingSpace,rw-40,20);
 placeRight(originalNumber_,rx+20,217+displayHeadingSpace,rw-40,27);
 placeRight(displayAdapter_,rx+20,246+displayHeadingSpace,rw-40,displayAdapterSpace);
 placeRight(originalHint_,rx+20,246+displayDetailsSpace,rw-40,23);
 placeRight(game_,rx+20,289+displayDetailsSpace,rw-40,20);
 setVisible(gameNumber_,false);
 setVisible(apply_,false);
 placeRight(gameHint_,rx+20,313+displayDetailsSpace,rw-40,42);
 for(size_t i=0;i<resolutionRows_.size();++i){
  const int top=358+displayDetailsSpace+static_cast<int>(i)*56;
  const int textOffset=74;
  placeRight(resolutionChecks_[i],rx+24,top,22,28);
  placeRight(resolutionIcons_[i],rx+52,top+6,16,16);
  placeRight(resolutionLabels_[i],rx+textOffset,top+4,rw-textOffset-20,44);
  setVisible(resolutionValues_[i],false);
 }
 if(colorHeading_){
  placeRight(colorHeading_,rx+20,colorTop_+7,rw-40,20);
  placeRight(colorRequirement_,rx+20,colorTop_+30,rw-40,colorRequirementHeight);
  int top=colorTop_+32+colorRequirementHeight;
  setVisible(colorEmptyHint_,colorRows_.empty());
  if(colorRows_.empty())placeRight(colorEmptyHint_,rx+20,top,rw-40,22);
  for(size_t i=0;i<colorRows_.size();++i){
   placeRight(colorChecks_[i],rx+24,top+(colorRowHeight_-27)/2,22,27);
   placeRight(colorExpand_[i],rx+49,top+1,rw-69,colorRowHeight_-3);
   top+=colorRowHeight_;
   if(static_cast<int>(i)!=colorOpen_)continue;
   const int labelWidth=std::min(124,std::max(75,(rw-37)/3));
   for(const auto& input:colorInputs_){
    placeRight(input.label,rx+30,top+5,labelWidth,21);
    placeRight(input.slider,rx+32+labelWidth,top,rw-labelWidth-110,colorEditorLine);
    placeRight(input.entry,rx+rw-70,top+2,49,22);
    top+=colorEditorLine;
   }
   top+=colorEditorHeight-colorEditorLine*static_cast<int>(colorInputs_.size());
  }
  for(const auto& input:colorInputs_)for(HWND control:{input.label,input.slider,input.entry})setVisible(control,colorOpen_>=0);
 }
 const int logHeight=std::max(100,h-rightOffset_-resolutionLogY_-166);
 placeRight(logTitle_,rx+16,resolutionLogY_+12,rw-32,23);
 placeRight(log_,rx+16,resolutionLogY_+40,rw-47,logHeight);
 placeRight(logScroll_,rx+rw-29,resolutionLogY_+40,13,logHeight);
 place(statusLabel_,margin+12,h-104,45,28);place(status_,margin+58,h-104,std::max(80,w/2-70),28);place(summary_,w/2,h-104,w/2-margin-12,28);place(shortcut_,margin,h-62,42,42);place(settings_,margin+50,h-62,42,42);place(diagnostic_,margin+100,h-62,42,42);place(restore_,w-margin-262,h-62+footerOffset,185,42);place(run_,w-margin-70,h-70+footerOffset,64,58);
 if(tooltip_){TOOLINFOW logo{};logo.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));logo.hwnd=parent_;logo.uId=1;logo.rect={MulDiv(26,dpi_,96),MulDiv(29-scrollY_,dpi_,96),MulDiv(60,dpi_,96),MulDiv(63-scrollY_,dpi_,96)};SendMessageW(tooltip_,TTM_NEWTOOLRECTW,0,reinterpret_cast<LPARAM>(&logo));}
 updateDecorations();
}
void View::updateDecorations(){
 auto px=[this](int n){return MulDiv(n,dpi_,96);};
 const int w=logicalWidth_,profileOffset=(w<410?44:0)+profileNoticeSpace,h=contentHeight_-headerOffset_-(w<460?50:0)-profileOffset;
 const int left=rightOffset_?w-48:std::max(180,(w-60)*45/100),rx=rightOffset_?24:36+left,rw=std::max(100,w-rx-24);
 std::vector<Decoration> next;
 next.reserve(9+apps_.size());
 auto box=[&](int x,int y,int width,int height,COLORREF fill,COLORREF border,int radius,int row=-1){
  if(y>=176)y+=profileOffset;
  if(y>=101)y+=headerOffset_;
  next.push_back({{px(x),px(y-scrollY_),px(x+width),px(y+height-scrollY_)},fill,border,px(radius),row});
 };
 box(24,18,42,4,RGB(255,157,60),RGB(255,157,60),1);
 box(24,101,w-48,62+profileOffset,RGB(30,33,38),RGB(53,58,66),8);
 box(24,176,left,rightOffset_?leftPanelHeight_:h-297,RGB(30,33,38),RGB(53,58,66),8);
 box(rx,176+rightOffset_,rw,resolutionLogY_-188,RGB(30,33,38),RGB(53,58,66),8);
 box(rx,resolutionLogY_+rightOffset_,rw,h-rightOffset_-resolutionLogY_-121,RGB(30,33,38),RGB(53,58,66),8);
 for(size_t i=0;i<rowPositions_.size();++i){
  if(rowPositions_[i]<0)next.push_back({});
  else box(32,rowPositions_[i]-1,left-16,rowHeights_[i],RGB(30,33,38),RGB(53,58,66),6,static_cast<int>(i));
 }
 box(rx+12,189+displayHeadingSpace+rightOffset_,rw-24,82+displayAdapterSpace,RGB(30,33,38),RGB(65,72,82),7);
 box(rx+12,283+displayDetailsSpace+rightOffset_,rw-24,resolutionRows_.empty()?155:colorTop_-295-displayDetailsSpace,RGB(35,34,32),RGB(163,88,25),7);
 if(colorHeight_)box(rx+12,colorTop_+rightOffset_,rw-24,colorHeight_,colorPanel,RGB(65,72,82),7);
 box(24,h-112,w-48,39,RGB(30,33,38),RGB(65,72,82),7);

 for(size_t i=0;i<std::max(next.size(),decorations_.size());++i){
  const auto* old=i<decorations_.size()?&decorations_[i]:nullptr;
  const auto* now=i<next.size()?&next[i]:nullptr;
  if(old&&now&&EqualRect(&old->bounds,&now->bounds)&&old->fill==now->fill
      &&old->border==now->border&&old->radius==now->radius&&old->row==now->row)continue;
  if(old&&!IsRectEmpty(&old->bounds))InvalidateRect(parent_,&old->bounds,FALSE);
  if(now&&!IsRectEmpty(&now->bounds))InvalidateRect(parent_,&now->bounds,FALSE);
 }
 decorations_=std::move(next);
 RECT logo{px(26),px(29-scrollY_),px(60),px(63-scrollY_)};
 if(!EqualRect(&logoBounds_,&logo)){
  if(!IsRectEmpty(&logoBounds_))InvalidateRect(parent_,&logoBounds_,FALSE);
  InvalidateRect(parent_,&logo,FALSE);
  logoBounds_=logo;
 }
}
void View::paint(HDC dc) const {
 for(const auto& part:decorations_){
  const auto& bounds=part.bounds;
  if(IsRectEmpty(&bounds)||!RectVisible(dc,&bounds))continue;
  COLORREF border=part.border;
  if(part.row>=0&&static_cast<size_t>(part.row)<apps_.size()){
   const bool selected=SendMessageW(apps_[part.row],BM_GETCHECK,0,0)==BST_CHECKED;
   if(hover_&&hover_->rowHovered(part.row))border=RGB(255,159,69);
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
 if(hover_){
  for(size_t i=0;i<apps_.size();++i)hover_->refreshRow(static_cast<int>(i));
  hover_->setRows({});
 }
 availableCount_=static_cast<size_t>(std::count_if(apps.begin(),apps.end(),[](const App& a){return a.available;}));
 for(HWND control:apps_)DestroyWindow(control);
 for(HWND icon:icons_)if(icon){
  if(tooltip_){
   TOOLINFOW tool{};
   tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));
   tool.uFlags=TTF_IDISHWND;
   tool.hwnd=parent_;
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
  HWND check=make(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,AppFirst+row);
  checkboxstyle::attach(check);
  EnableWindow(check,app.available&&app.startable&&app.selectable);
  SendMessageW(check,BM_SETCHECK,app.selected&&app.startable?BST_CHECKED:BST_UNCHECKED,0);
  apps_.push_back(check);
  HWND label=make(L"STATIC",app.name.c_str(),SS_LEFT|SS_NOTIFY,0);
  labels_.push_back(label);
  SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(appFont_),TRUE);
  enableClick(label,check);

  HWND icon=nullptr;
  if(app.icon!=uiicons::CategoryIcon::None){
   icon=make(L"STATIC",L"",SS_OWNERDRAW|SS_NOTIFY,AppIconFirst+row);
   enableClick(icon,check);
   if(tooltip_){
    iconTooltips_.push_back(app.name);
    TOOLINFOW tool{};
    tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));
    tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
    tool.hwnd=parent_;
    tool.uId=reinterpret_cast<UINT_PTR>(icon);
    tool.lpszText=iconTooltips_.back().data();
    SendMessageW(tooltip_,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tool));
   }
  }
  icons_.push_back(icon);
  if(hover_){
   hover_->attachRowPart(check,row,check);
   hover_->attachRowPart(label,row,check);
   if(icon)hover_->attachRowPart(icon,row,check);
  }
 }
 if(hover_)hover_->attachRowPart(apply_,static_cast<int>(apps_.size()),apply_);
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
 setText(displayAdapter_,name.empty()?(english_?L"Graphics adapter unavailable":L"Grafikkarte nicht erkannt"):name.c_str());
}
void View::setProfileUnsaved(bool unsaved){
 const bool repaint=profileUnsaved_!=unsaved;
 profileUnsaved_=unsaved;
 setText(profileNotice_,!unsaved?L"":english_?L"Unsaved changes. Save this profile."
                                            :L"Ungespeicherte Änderungen. Profil speichern.");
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
   HWND check=make(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,ResolutionFirst+row);
   checkboxstyle::attach(check);
   HWND label=make(L"STATIC",L"",SS_LEFT|SS_NOTIFY,0);
   HWND value=make(L"STATIC",L"",SS_LEFT|SS_NOTIFY,0);
   HWND icon=make(L"STATIC",L"",SS_OWNERDRAW|SS_NOTIFY,ResolutionIconFirst+row);
   for(HWND control:{label,value,icon})enableClick(control,check);
   resolutionChecks_.push_back(check);
   resolutionLabels_.push_back(label);
   resolutionValues_.push_back(value);
   resolutionIcons_.push_back(icon);
  }
 }
 for(size_t i=0;i<rows.size();++i){if(!same||rows[i].name!=resolutionRows_[i].name||rows[i].value!=resolutionRows_[i].value){std::wstring line=rows[i].name+L" | "+rows[i].value;SetWindowTextW(resolutionLabels_[i],line.c_str());}if(!same||rows[i].value!=resolutionRows_[i].value)SetWindowTextW(resolutionValues_[i],rows[i].value.c_str());bool checked=rows[i].checked&&rows[i].selectable;if((SendMessageW(resolutionChecks_[i],BM_GETCHECK,0,0)==BST_CHECKED)!=checked)SendMessageW(resolutionChecks_[i],BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);if((IsWindowEnabled(resolutionChecks_[i])!=FALSE)!=rows[i].selectable){EnableWindow(resolutionChecks_[i],rows[i].selectable);InvalidateRect(resolutionIcons_[i],nullptr,FALSE);}if((IsWindowEnabled(resolutionValues_[i])!=FALSE)!=rows[i].selectable)EnableWindow(resolutionValues_[i],rows[i].selectable);}
 resolutionRows_=rows;if(!same){if(!rows.empty()){SetWindowTextW(game_,english_?L"Game Resolutions":L"Spielauflösungen");SetWindowTextW(gameHint_,english_?L"Apply the game resolution to the main display to speed up switching between game and desktop.":L"Spielauflösung auf den Hauptmonitor übernehmen, um den Wechsel zwischen Spiel und Desktop zu beschleunigen.");}RECT client{};GetClientRect(parent_,&client);layout(client.right,client.bottom);}
}
std::vector<std::wstring> View::selectedGameResolutions()const{std::vector<std::wstring> result;for(size_t i=0;i<resolutionRows_.size();++i)if(resolutionRows_[i].selectable&&SendMessageW(resolutionChecks_[i],BM_GETCHECK,0,0)==BST_CHECKED)result.push_back(resolutionRows_[i].id);return result;}
bool View::canSelectGameResolution(const std::wstring& game)const{
 return std::any_of(resolutionRows_.begin(),resolutionRows_.end(),[&](const ResolutionRow& row){
  return row.id==game&&row.selectable;
 });
}
void View::updateColorLabels(){
 setText(colorHeading_,english_?L"Game Custom Colors":L"Benutzerdefinierte Spielfarben");
 setText(colorRequirement_,english_?L"AMD Software: Adrenalin Edition must be installed."
                                   :L"AMD Software: Adrenalin Edition muss installiert sein.");
 setText(colorEmptyHint_,english_?L"No installed games found.":L"Keine installierten Spiele gefunden.");
 const auto names=english_?colorNamesEn:colorNamesDe;
 for(size_t i=0;i<colorInputs_.size();++i){
  setText(colorInputs_[i].label,names[i]);
  setText(colorInputs_[i].slider,names[i]);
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
 for(const auto& input:colorInputs_){
  if(!input.slider)continue;
  const bool enabled=colorEditingEnabled_&&colorOpen_>=0;
  setEnabled(input.slider,enabled);
  setEnabled(input.entry,enabled);
 }
}
void View::setColorEditingEnabled(bool enabled){
 if(colorEditingEnabled_==enabled)return;
 colorEditingEnabled_=enabled;
 updateColorAvailability();
}
void View::setGameColors(const std::vector<ColorRow>& rows,const amdgamecolors::Limits& limits){
 const bool first=!colorHeading_;
 const std::wstring opened=colorOpen_>=0?colorRows_[colorOpen_].id:L"";
 const bool same=rows.size()==colorRows_.size() && std::equal(rows.begin(),rows.end(),colorRows_.begin(),
                    [](const ColorRow& a,const ColorRow& b){return a.id==b.id;});
 colorSyncing_=true;
 if(first){
  colorHeading_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0);
  SendMessageW(colorHeading_,WM_SETFONT,reinterpret_cast<WPARAM>(sectionFont_),TRUE);
  colorRequirement_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0);
  colorEmptyHint_=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,0);
  for(size_t i=0;i<colorInputs_.size();++i){
   const int offset=static_cast<int>(i);
   auto& field=colorInputs_[i];
   field.label=make(L"STATIC",L"",SS_LEFT|SS_NOPREFIX|SS_ENDELLIPSIS,0);
   field.slider=make(TRACKBAR_CLASSW,L"",TBS_HORZ|TBS_NOTICKS|WS_TABSTOP,ColorSliderFirst+offset);
   SetWindowSubclass(field.slider,colorTrackProc,1,0);
   field.entry=make(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP|WS_BORDER,ColorEditFirst+offset);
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
   HWND check=make(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,ColorCheckFirst+offset);
   checkboxstyle::attach(check);
   colorChecks_.push_back(check);
   HWND expand=make(L"BUTTON",L"",BS_PUSHBUTTON|WS_TABSTOP,ColorExpandFirst+offset);
   if(hover_)hover_->attachAction(expand);
   colorExpand_.push_back(expand);
  }
 }
 colorRows_=rows;
 colorLimits_=limits;
 const bool valid=std::all_of(limits.begin(),limits.end(),[](const auto& range){return colorTicks(range)>0;});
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
 if(first||!same||oldOpen!=colorOpen_){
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
  SendMessageW(field.slider,TBM_SETRANGEMAX,TRUE,colorTicks(range));
  SendMessageW(field.slider,TBM_SETLINESIZE,0,1);
  SendMessageW(field.slider,TBM_SETPAGESIZE,0,std::max(1,colorTicks(range)/12));
  setColorInput(i,colorRows_[colorOpen_].values[i],true);
 }
}
void View::validateColorInput(size_t index,bool commit){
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
 if(colorOpen_>=0&&colorEditingEnabled_){
  const int position=static_cast<int>(SendMessageW(control,TBM_GETPOS,0,0));
  setColorInput(index,colorValue(colorLimits_[index],position),true);
  InvalidateRect(control,nullptr,FALSE);
 }
 return true;
}
void View::setResolution(const std::wstring& g,const std::wstring& o,bool saved){gameValue_=g; originalValue_=o; originalSaved_=saved; setText(game_,english_?L"Game Resolutions":L"Spielauflösungen");setText(original_,english_?L"Main Display · Original Resolution":L"Hauptmonitor · Ursprüngliche Auflösung");setText(gameNumber_,g.c_str());setText(originalNumber_,o.c_str());setText(gameHint_,!resolutionRows_.empty()?(english_?L"Apply the game resolution to the main display to speed up switching between game and desktop.":L"Spielauflösung auf den Hauptmonitor übernehmen, um den Wechsel zwischen Spiel und Desktop zu beschleunigen."):(english_?L"No installed games found.":L"Keine installierten Spiele gefunden."));setText(originalHint_,saved?(english_?L"Saved Windows mode before switching.":L"Gesicherter Windows-Modus vor dem Wechsel."):(english_?L"Current mode. No previous mode saved.":L"Aktueller Modus. Keine Sicherung vorhanden."));}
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
 setText(displayHeading_,en?L"Display Options":L"Anzeigeoptionen");
 if(colorHeading_)updateColorLabels();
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
   tool.hwnd=parent_;
   tool.uId=reinterpret_cast<UINT_PTR>(control);
   tool.lpszText=const_cast<wchar_t*>(text);
   SendMessageW(tooltip_,TTM_UPDATETIPTEXTW,0,reinterpret_cast<LPARAM>(&tool));
  };
  tip(create_,en?L"Create profile":L"Profil erstellen");
  tip(save_,en?L"Save profile":L"Profil speichern");
  tip(del_,en?L"Delete profile":L"Profil löschen");
  tip(settings_,en?L"Settings":L"Einstellungen");
  tip(shortcut_,en?L"Create desktop shortcut":L"Desktop-Verknüpfung erstellen");
  tip(restore_,en?L"Restore display":L"Anzeige zurücksetzen");
  tip(run_,en?L"Start selected apps":L"Ausgewählte Programme starten");
  tip(diagnostic_,en?L"Info / Supported apps":L"Info / Unterstützte Programme");
  tip(language_,en?L"Change language":L"Sprache wechseln");
  tip(missingToggle_,en?L"Not found; it may still be installed":L"Nicht gefunden; kann installiert sein");
 }
 const wchar_t* de[]={L"Spiel & Plattform",L"FACEIT",L"Sprachchat",L"Sprachchat - Alternativen",L"Desktop-Werkzeuge"};
 const wchar_t* english[]={L"Game & Platform",L"FACEIT",L"Voice Chat",L"Voice Chat - Alternatives",L"Desktop Tools"};
 for(int i=0;i<5;++i)setText(groups_[i],en?english[i]:de[i]);
 setText(apply_,en?L"Apply game resolution to main display":L"Spielauflösung auf Hauptmonitor übernehmen");
 setResolution(gameValue_,originalValue_,originalSaved_);
 setText(scan_,en?L"Detect installed apps":L"Installierte Programme suchen");
 setText(save_,en?L"Save":L"Speichern");
 setText(del_,en?L"Delete":L"Löschen");
 setText(settings_,en?L"Settings":L"Einstellungen");
 setText(diagnostic_,en?L"Information":L"Informationen");
 setText(shortcut_,en?L"Desktop shortcut":L"Desktoplink");
 setText(restore_,en?L"Restore display":L"Anzeige zurücksetzen");
 if(initial||appLabelsChanged){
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
 bool game=control==game_||control==gameNumber_||control==gameHint_||std::find(resolutionLabels_.begin(),resolutionLabels_.end(),control)!=resolutionLabels_.end()||std::find(resolutionValues_.begin(),resolutionValues_.end(),control)!=resolutionValues_.end();bool heading=control==colorHeading_||control==displayHeading_||control==appsTitle_||control==logTitle_||control==game_||control==original_||control==profileLabel_;bool group=std::find(std::begin(groups_),std::end(groups_),control)!=std::end(groups_);SetTextColor(dc,(control==gameNumber_||control==statusLabel_||control==profileNotice_||heading)?RGB(255,159,69):group?RGB(255,190,125):RGB(235,237,240));bool header=control==title_||control==version_;SetBkColor(dc,header?RGB(17,19,22):game?RGB(35,34,32):RGB(30,33,38));static HBRUSH brush=CreateSolidBrush(RGB(30,33,38)),gameBrush=CreateSolidBrush(RGB(35,34,32)),headerBrush=CreateSolidBrush(RGB(17,19,22));return header?headerBrush:game?gameBrush:brush;}
bool View::drawButton(const DRAWITEMSTRUCT& item)const{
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
  static HBRUSH resolutionBackground=CreateSolidBrush(RGB(35,34,32));
  FillRect(item.hDC,&item.rcItem,resolution?resolutionBackground:appBackground);
  const auto icon=resolution?uiicons::CategoryIcon::Game:appDefinitions_[index].icon;
  uiicons::drawCategory(item.hDC,item.rcItem,dpi_,icon,IsWindowEnabled(checks[index])!=FALSE);
  return true;
 }
 if(item.CtlType==ODT_BUTTON && item.CtlID>=ColorExpandFirst && item.CtlID<ColorSliderFirst){
  const size_t index=item.CtlID-ColorExpandFirst;
  if(index>=colorExpand_.size() || colorExpand_[index]!=item.hwndItem)return false;
  const bool enabled=IsWindowEnabled(item.hwndItem)!=FALSE;
  const bool hot=enabled&&hover_&&hover_->actionHovered(item.hwndItem);
  const bool open=static_cast<int>(index)==colorOpen_;
  const auto ink=enabled?RGB(235,237,240):RGB(165,175,185);
  const RECT bounds=item.rcItem;
  HBRUSH fill=CreateSolidBrush(hot?RGB(39,44,52):colorPanel);
  FillRect(item.hDC,&bounds,fill);DeleteObject(fill);
  RECT arrow=bounds;
  arrow.left=arrow.right-MulDiv(20,dpi_,96);
  if(enabled)uiicons::draw(item.hDC,arrow,dpi_,open?uiicons::Icon::ChevronDown:uiicons::Icon::ChevronRight,
                          open||hot?RGB(255,159,69):ink,13);
  RECT icon=bounds;
  icon.left+=MulDiv(3,dpi_,96);
  icon.right=icon.left+MulDiv(16,dpi_,96);
  uiicons::drawCategory(item.hDC,icon,dpi_,uiicons::CategoryIcon::Game,enabled);
  RECT label=bounds;
  label.left+=MulDiv(25,dpi_,96);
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
  const bool hot=enabled&&hover_&&hover_->actionHovered(item.hwndItem);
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
void View::setAppState(size_t i,bool checked,bool enabled){if(i>=apps_.size())return;if(i<appDefinitions_.size()&&!appDefinitions_[i].startable){checked=false;enabled=false;}bool oldChecked=SendMessageW(apps_[i],BM_GETCHECK,0,0)==BST_CHECKED;bool oldEnabled=IsWindowEnabled(apps_[i])!=FALSE;if(oldChecked!=checked)SendMessageW(apps_[i],BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);if(oldEnabled!=enabled){EnableWindow(apps_[i],enabled);if(icons_[i])InvalidateRect(icons_[i],nullptr,FALSE);}if((oldChecked!=checked||oldEnabled!=enabled)&&hover_)hover_->refreshRow(static_cast<int>(i));}
bool View::scroll(WPARAM command){RECT r{};GetClientRect(parent_,&r);int page=MulDiv(r.bottom,96,dpi_);int maxPos=std::max(0,contentHeight_-page);const int previous=scrollY_;switch(LOWORD(command)){case SB_LINEUP:scrollY_-=30;break;case SB_LINEDOWN:scrollY_+=30;break;case SB_PAGEUP:scrollY_-=page;break;case SB_PAGEDOWN:scrollY_+=page;break;case SB_THUMBTRACK:case SB_THUMBPOSITION:{SCROLLINFO si{sizeof(si),SIF_TRACKPOS,0,0,0,0,0};GetScrollInfo(parent_,SB_VERT,&si);scrollY_=si.nTrackPos;break;}case SB_TOP:scrollY_=0;break;case SB_BOTTOM:scrollY_=maxPos;break;default:return false;}scrollY_=std::clamp(scrollY_,0,maxPos);if(scrollY_!=previous)layout(r.right,r.bottom);return true;}
void View::refreshAppRow(size_t i){if(hover_&&i<apps_.size())hover_->refreshRow(static_cast<int>(i));}
void View::toggleMissing(){missingExpanded_=!missingExpanded_;InvalidateRect(missingToggle_,nullptr,FALSE);RECT r{};GetClientRect(parent_,&r);layout(r.right,r.bottom);}
void View::mouseMessage(UINT message,LPARAM coordinates){if(hover_)hover_->handleParentMouse(message,coordinates);}
void View::setApplyResolution(bool checked){
 if(applyResolution()!=checked)SendMessageW(apply_,BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);
}
bool View::applyResolution()const{return SendMessageW(apply_,BM_GETCHECK,0,0)==BST_CHECKED;}
}
