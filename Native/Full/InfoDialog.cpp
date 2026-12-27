#include "InfoDialog.h"
#include "ControlFocus.h"
#include "ModalLayout.h"
#include <algorithm>
#include <dwmapi.h>
#include <commctrl.h>
#include <string>
namespace infodialog { namespace {
constexpr wchar_t buttonHotProperty[]=L"GameCompReady.Info.Hot";
LRESULT CALLBACK buttonHover(HWND h,UINT message,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
 if(message==WM_MOUSEMOVE&&!GetPropW(h,buttonHotProperty)){
  SetPropW(h,buttonHotProperty,reinterpret_cast<HANDLE>(1));
  TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,h,0};
  TrackMouseEvent(&track);
  InvalidateRect(h,nullptr,FALSE);
 }
 if(message==WM_MOUSELEAVE&&RemovePropW(h,buttonHotProperty))InvalidateRect(h,nullptr,FALSE);
 if(message==WM_NCDESTROY){
  RemovePropW(h,buttonHotProperty);
  RemoveWindowSubclass(h,buttonHover,id);
 }
 return DefSubclassProc(h,message,wp,lp);
}
constexpr int contentWidth=560,titleId=20,listRowHeight=21,groupsTop=58;
constexpr int toolsOffset=198,recommendationsHeight=82;
constexpr int resolutionHeadingId=17,recommendationsHeadingId=18;
constexpr int toolCardWidth=254,toolCardPadding=12,toolCardBodyHeight=166;
constexpr int toolCardTopOffset=24,toolTitleHeight=20,toolTextGap=4;
constexpr int toolCardHeight=2*toolCardPadding+toolTitleHeight+toolTextGap+toolCardBodyHeight;
constexpr int toolsHeight=toolCardTopOffset+toolCardHeight+14;
constexpr int dmtTitleId=5,islcTitleId=6,dmtBodyId=14,islcBodyId=15;
constexpr COLORREF windowBackground=RGB(23,26,30),toolCardBackground=RGB(30,33,38);
bool isSectionHeading(int id){
 return (id>=10&&id<=12)||id==resolutionHeadingId||id==recommendationsHeadingId;
}
bool isGame(const std::wstring& id){
 return id==L"CS2"||id==L"PUBG"||id==L"Apex"||id==L"COD"||id==L"Overwatch"||id==L"Valorant"||id==L"VALORANT"||id==L"Siege"||id==L"CrossFire";
}
struct State {
 bool english;
 const std::vector<programs::App>& apps;
 HWND owner;
 UINT dpi;
 int closeY;
 modal::Layout layout;
 HFONT font=nullptr,heading=nullptr,groupFont=nullptr;
 HBRUSH bg=nullptr,toolCardBrush=nullptr;
 HPEN toolCardBorder=nullptr;
};
void setFonts(HWND window,State& state){
 auto font=[&](int size,int weight){
  return CreateFontW(-MulDiv(size,state.dpi,96),0,0,0,weight,FALSE,FALSE,FALSE,
   DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 };
 const HFONT normal=font(14,FW_NORMAL),heading=font(19,FW_BOLD),group=font(14,FW_SEMIBOLD);
 if(!normal||!heading||!group){
  if(normal)DeleteObject(normal);
  if(heading)DeleteObject(heading);
  if(group)DeleteObject(group);
  return;
 }
 for(HWND child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
  int id=GetDlgCtrlID(child);
  const bool groupHeading=isSectionHeading(id)||id==dmtTitleId||id==islcTitleId;
  HFONT selected=id==titleId?heading:groupHeading?group:normal;
  SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(selected),FALSE);
 }
 if(state.font)DeleteObject(state.font);
 if(state.heading)DeleteObject(state.heading);
 if(state.groupFont)DeleteObject(state.groupFont);
 state.font=normal;
 state.heading=heading;
 state.groupFont=group;
}
void drawToolCards(HWND window,HDC dc,const State& state){
 const auto scale=[&](int size){return MulDiv(size,state.dpi,96);};
 const auto oldBrush=SelectObject(dc,state.toolCardBrush);
 const auto oldPen=SelectObject(dc,state.toolCardBorder);
 for(int id:{dmtTitleId,islcTitleId}){
  const HWND title=GetDlgItem(window,id);
  RECT bounds{};
  if(!title||!GetWindowRect(title,&bounds))continue;
  MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&bounds),2);
  const int left=bounds.left-scale(toolCardPadding),top=bounds.top-scale(toolCardPadding);
  const int radius=scale(8);
  RoundRect(dc,left,top,left+scale(toolCardWidth),top+scale(toolCardHeight),radius,radius);
 }
 SelectObject(dc,oldPen);
 SelectObject(dc,oldBrush);
}

LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
 auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,GWLP_USERDATA));
 if(msg==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
 if(!s)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){
 case WM_CREATE:{
  s->bg=CreateSolidBrush(windowBackground);
  s->toolCardBrush=CreateSolidBrush(toolCardBackground);
  s->toolCardBorder=CreatePen(PS_SOLID,1,RGB(65,72,82));
  HINSTANCE h=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(w,GWLP_HINSTANCE));
  auto make=[&](const wchar_t* type,const wchar_t* text,DWORD style,int x,int y,int width,int height,int id){
   HWND c=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),h,nullptr);
   s->layout.add(c,x,y,width,height);
   return c;
  };
  make(L"STATIC",s->english?L"Supported Applications and Information":L"Unterstützte Programme und Infos",0,20,18,520,30,titleId);
  std::vector<std::wstring> games,apps;
  const programs::App* dmt=nullptr;
  const programs::App* islc=nullptr;
  for(const auto& app:s->apps){
   const auto& id=app.id;
   if(id==L"DMT"){dmt=&app;continue;}
   if(id==L"ISLC"){islc=&app;continue;}
   (isGame(id)?games:apps).push_back(app.name);
  }
  auto sorted=[](std::vector<std::wstring>& values){std::sort(values.begin(),values.end(),[](const std::wstring& a,const std::wstring& b){return _wcsicmp(a.c_str(),b.c_str())<0;});};sorted(games);sorted(apps);
  auto body=[](const std::vector<std::wstring>& values){std::wstring text;for(const auto& name:values){if(!text.empty())text+=L"\r\n";text+=L"•  ";text+=name;}return text;};
  auto section=[&](const wchar_t* text,int x,int y,int id){
   make(L"STATIC",text,SS_LEFT,x,y,254,22,id);
  };
  auto group=[&](const wchar_t* title,const std::vector<std::wstring>& values,int x,int y,int titleId,int bodyId){if(values.empty())return y;section(title,x,y,titleId);int height=static_cast<int>(values.size())*listRowHeight+4;auto text=body(values);make(L"EDIT",text.c_str(),ES_MULTILINE|ES_READONLY,x,y+23,254,height,bodyId);return y+23+height+8;};
  const int gamesEnd=group(s->english?L"Games":L"Spiele",games,20,groupsTop,10,3);
  const int appsEnd=group(s->english?L"Apps":L"Programme",apps,286,groupsTop,11,4);
  const int detailsY=std::max(gamesEnd,appsEnd);
  make(L"STATIC",s->english?L"Some installed apps may not be detected.":L"Installierte Apps werden nicht immer erkannt.",SS_LEFT,20,detailsY,520,24,19);
  make(L"STATIC",s->english?L"Game Custom Resolution":L"Benutzerdefinierte Spielauflösung",SS_LEFT,20,detailsY+31,520,22,resolutionHeadingId);
  make(L"STATIC",s->english
   ?L"GameCompReady can apply the saved game resolution to your main monitor. When the game and desktop use the same resolution, Windows can switch between them faster because it does not have to change the display resolution."
   :L"GameCompReady kann die gespeicherte Spielauflösung auf den Hauptmonitor übernehmen. Nutzen Spiel und Desktop dieselbe Auflösung, kann der Wechsel zwischen Spiel und Desktop schneller gehen, weil Windows die Bildschirmauflösung dabei nicht umstellen muss.",
   SS_LEFT,20,detailsY+56,520,82,2);
  make(L"STATIC",s->english
   ?L"“(not supported)” means Windows cannot use that game resolution on the main display. The checkbox is disabled."
   :L"„(nicht unterstützt)“ bedeutet, dass Windows diese Spielauflösung auf dem Hauptmonitor nicht anwenden kann. Das Kästchen ist deshalb gesperrt.",
   SS_LEFT,20,detailsY+140,520,50,16);
  const int toolsY=detailsY+toolsOffset;
  if(dmt||islc){
   section(s->english?L"Tools":L"Werkzeuge",20,toolsY,12);
   const auto card=[&](const programs::App& app,int x,int title,int body,const wchar_t* text){
    const int left=x+toolCardPadding,top=toolsY+toolCardTopOffset+toolCardPadding;
    const int width=toolCardWidth-2*toolCardPadding;
    make(L"STATIC",app.name.c_str(),SS_LEFT,left,top,width,toolTitleHeight,title);
    make(L"STATIC",text,SS_LEFT,left,top+toolTitleHeight+toolTextGap,width,toolCardBodyHeight,body);
   };
   if(dmt){
    card(*dmt,20,dmtTitleId,dmtBodyId,s->english
     ?L"Set a hotkey for the cursor lock in DMT. With the lock active, the pointer cannot leave the main monitor in the CS2 menu (Esc). This prevents accidentally switching out of CS2 by clicking another monitor."
     :L"Richte in DMT eine Tastenkombination für die Cursorsperre ein. Ist sie aktiv, kann der Zeiger im CS2-Menü (Esc) den Hauptmonitor nicht verlassen. So verhinderst du versehentliches Raustabben durch Klicks auf andere Monitore.");
   }
   if(islc){
    card(*islc,dmt?286:20,islcTitleId,islcBodyId,s->english
     ?L"Monitors Windows' standby RAM cache and clears it at set thresholds or on demand. This may help if stutter is memory-related. An optional setting requests a custom timer resolution."
     :L"Überwacht den Windows-Standbycache im RAM und leert ihn bei eingestellten Grenzwerten oder manuell. Das kann bei speicherbedingten Rucklern helfen. Die Timerauflösung ist optional einstellbar.");
   }
  }
  const int recommendationsY=toolsY+(dmt||islc?toolsHeight:0);
  make(L"STATIC",s->english?L"Recommendations":L"Empfehlungen",SS_LEFT,20,recommendationsY,520,22,recommendationsHeadingId);
  make(L"STATIC",s->english?L"Start Steam with Windows so game updates can download before you play.":L"Steam mit Windows starten, damit Spiele-Updates schon vor dem Spielen geladen werden können.",SS_LEFT,20,recommendationsY+25,520,45,13);
  HWND close=make(L"BUTTON",s->english?L"Close":L"Schließen",WS_TABSTOP|BS_OWNERDRAW,440,s->closeY,100,36,IDOK);
  SetWindowSubclass(close,buttonHover,1,0);
  setFonts(w,*s);
  s->layout.update(w,s->dpi);
  return 0;}
 case WM_DPICHANGED:{
  s->dpi=HIWORD(wp);
  modal::resize(w,modal::place(s->owner,*reinterpret_cast<RECT*>(lp),contentWidth,s->closeY+50,s->dpi));
  setFonts(w,*s);
  s->layout.update(w,s->dpi);
  s->layout.revealFocus(w);
  return 0;}
 case WM_HSCROLL:case WM_VSCROLL:if(!lp){s->layout.scroll(w,msg==WM_HSCROLL?SB_HORZ:SB_VERT,wp);return 0;}break;
 case WM_MOUSEWHEEL:if(s->layout.wheel(w,wp))return 0;break;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
  PAINTSTRUCT paint{};
  HDC dc=BeginPaint(w,&paint);
  FillRect(dc,&paint.rcPaint,s->bg);
  drawToolCards(w,dc,*s);
  EndPaint(w,&paint);
  return 0;
 }
 case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:{
  HDC dc=reinterpret_cast<HDC>(wp);
  const int id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));
  const bool toolTitle=id==dmtTitleId||id==islcTitleId;
  const bool tool=toolTitle||id==dmtBodyId||id==islcBodyId;
  const bool section=isSectionHeading(id);
  SetTextColor(dc,toolTitle?RGB(255,190,125):(id==titleId||section)?RGB(255,159,69):RGB(235,237,240));
  SetBkColor(dc,tool?toolCardBackground:windowBackground);
  return reinterpret_cast<LRESULT>(tool?s->toolCardBrush:s->bg);
 }
 case WM_DRAWITEM:{auto* d=reinterpret_cast<DRAWITEMSTRUCT*>(lp);if(d->CtlID!=IDOK)break;bool hot=GetPropW(d->hwndItem,buttonHotProperty)!=nullptr;COLORREF color=(d->itemState&ODS_SELECTED)?RGB(220,125,40):hot?RGB(255,184,100):RGB(255,159,69);HBRUSH b=CreateSolidBrush(color);HPEN pen=CreatePen(PS_SOLID,1,hot?RGB(255,225,180):color);HGDIOBJ ob=SelectObject(d->hDC,b),op=SelectObject(d->hDC,pen);int radius=MulDiv(8,GetDpiForWindow(w),96);RoundRect(d->hDC,d->rcItem.left,d->rcItem.top,d->rcItem.right,d->rcItem.bottom,radius,radius);SelectObject(d->hDC,ob);SelectObject(d->hDC,op);DeleteObject(pen);DeleteObject(b);SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,RGB(18,20,24));wchar_t text[64]{};GetWindowTextW(d->hwndItem,text,64);DrawTextW(d->hDC,text,-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(controlfocus::visible(*d))controlfocus::draw(d->hDC,d->rcItem,GetDpiForWindow(d->hwndItem),RGB(35,25,17));return TRUE;}
 case WM_COMMAND:if(LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL){DestroyWindow(w);return 0;}break;
 case WM_CLOSE:DestroyWindow(w);return 0;
 case WM_DESTROY:
  DeleteObject(s->font);
  DeleteObject(s->heading);
  DeleteObject(s->groupFont);
  DeleteObject(s->bg);
  DeleteObject(s->toolCardBrush);
  DeleteObject(s->toolCardBorder);
  return 0;
 }return DefWindowProcW(w,msg,wp,lp);
}
}
void show(HWND owner,bool english,const std::vector<programs::App>& apps){
 int gameCount=0,appCount=0;
 bool hasTools=false;
 for(const auto& app:apps){
  if(isGame(app.id))++gameCount;
  else if(app.id==L"DMT"||app.id==L"ISLC")hasTools=true;
  else ++appCount;
 }
 const int longestList=std::max(gameCount,appCount);
 const int groupsEnd=groupsTop+(longestList?35+listRowHeight*longestList:0);
 const int closeY=groupsEnd+toolsOffset+(hasTools?toolsHeight:0)+recommendationsHeight;
 UINT dpi=GetDpiForWindow(owner);
 if(!dpi)dpi=96;
 State state{english,apps,owner,dpi,closeY,modal::Layout{contentWidth,closeY+50}};
 HINSTANCE instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner,GWLP_HINSTANCE));
 WNDCLASSW c{};
 c.lpfnWndProc=proc;
 c.hInstance=instance;
 c.lpszClassName=L"GameCompReady.Info";
 c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
 RegisterClassW(&c);
 RECT anchor{};
 GetWindowRect(owner,&anchor);
 const auto placement=modal::place(owner,anchor,contentWidth,closeY+50,dpi);
 const auto& r=placement.bounds;
 HWND window=CreateWindowExW(modal::extendedStyle,c.lpszClassName,english?L"Information":L"Informationen",
  placement.style,r.left,r.top,r.right-r.left,r.bottom-r.top,owner,nullptr,instance,&state);
 if(!window)return;
 HICON icon=reinterpret_cast<HICON>(SendMessageW(owner,WM_GETICON,ICON_SMALL,0));
 if(!icon)icon=reinterpret_cast<HICON>(GetClassLongPtrW(owner,GCLP_HICONSM));
 if(icon){
  SendMessageW(window,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));
  SendMessageW(window,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(icon));
 }
 BOOL dark=TRUE;
 if(FAILED(DwmSetWindowAttribute(window,20,&dark,sizeof(dark))))DwmSetWindowAttribute(window,19,&dark,sizeof(dark));
 modal::run(owner,window,state.layout);
}
}
