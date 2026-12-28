#include "InfoDialog.h"
#include "ControlFocus.h"
#include "ModalLayout.h"
#include <algorithm>
#include <dwmapi.h>
#include <commctrl.h>
#include <shellapi.h>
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
constexpr wchar_t repositoryUrl[]=L"https://github.com/ReAlNoMo/GameCompReady";
constexpr int contentWidth=560,titleId=20,listRowHeight=21,groupsTop=108;
constexpr int publisherId=25,repositoryLinkId=26;
constexpr int fullWidth=520,halfWidth=254,margin=20,cardPadding=12,cardGap=12;
constexpr int titleHeight=22,titleAndGap=26;
constexpr int resolutionBodyHeight=84,supportBodyHeight=52,featureBodyHeight=42;
constexpr int resolutionHeight=titleAndGap+resolutionBodyHeight+4+supportBodyHeight;
constexpr int featureStep=titleAndGap+featureBodyHeight+12;
constexpr int settingsHeight=2*cardPadding+resolutionHeight+12+featureStep+titleAndGap+featureBodyHeight;
constexpr int detectionGap=12,detectionHeight=44,updatesBodyHeight=44;
constexpr int updatesHeight=2*cardPadding+titleAndGap+updatesBodyHeight;
constexpr int resolutionHeadingId=17,updatesHeadingId=18,detectionId=19,updatesBodyId=13;
constexpr int colorsHeadingId=21,colorsBodyId=22,audioHeadingId=23,audioBodyId=24;
constexpr int toolCardBodyHeight=80;
constexpr int toolCardHeight=2*cardPadding+titleAndGap+toolCardBodyHeight;
constexpr int dmtTitleId=5,islcTitleId=6,dmtBodyId=14,islcBodyId=15;
constexpr int listCardHeight(int rows,bool hasApps){
 return 2*cardPadding+titleAndGap+rows*listRowHeight+4+(hasApps?detectionGap+detectionHeight:0);
}
constexpr int toolsHeight(int count){return count?titleAndGap+count*(toolCardHeight+cardGap):0;}
constexpr int cardIds[][2]={{10,3},{11,detectionId},{resolutionHeadingId,audioBodyId},{dmtTitleId,dmtBodyId},{islcTitleId,islcBodyId},{updatesHeadingId,updatesBodyId}};
bool isSectionHeading(int id){
 return (id>=10&&id<=12)||id==resolutionHeadingId||id==updatesHeadingId||id==colorsHeadingId||id==audioHeadingId;
}
bool isGame(const std::wstring& id){
 return id==L"CS2"||id==L"PUBG"||id==L"Apex"||id==L"COD"||id==L"Overwatch"||id==L"Valorant"||id==L"VALORANT"||id==L"Siege"||id==L"CrossFire";
}
struct State {
 bool english;
 const std::vector<programs::App>& apps;
 HWND owner;
 UINT dpi;
 int closeY,listRows;
 modal::Layout layout;
 HFONT font=nullptr,heading=nullptr,groupFont=nullptr;
 HBRUSH bg=nullptr,cardBrush=nullptr;
 HPEN cardBorder=nullptr;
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
void drawCards(HWND window,HDC dc,const State& state){
 const auto scale=[&](int size){return MulDiv(size,state.dpi,96);};
 const auto oldBrush=SelectObject(dc,state.cardBrush);
 const auto oldPen=SelectObject(dc,state.cardBorder);
 auto childBounds=[&](int id,RECT& bounds){
  const HWND child=GetDlgItem(window,id);
  if(!child||!GetWindowRect(child,&bounds))return false;
  MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&bounds),2);
  return true;
 };
 const int padding=scale(cardPadding),radius=scale(8);
 for(const auto& ids:cardIds){
  RECT title{},body{};
  if(!childBounds(ids[0],title)||!childBounds(ids[1],body))continue;
  RoundRect(dc,title.left-padding,title.top-padding,title.right+padding,body.bottom+padding,radius,radius);
 }
 for(int id:{detectionId,colorsHeadingId,audioHeadingId}){
  RECT title{};
  if(!childBounds(id,title))continue;
  const int separator=title.top-scale(6);
  MoveToEx(dc,title.left,separator,nullptr);
  LineTo(dc,title.right,separator);
 }
 SelectObject(dc,oldPen);
 SelectObject(dc,oldBrush);
}

void drawRepositoryLink(const DRAWITEMSTRUCT& item,const State& state){
 const auto dc=item.hDC;
 FillRect(dc,&item.rcItem,state.bg);
 const int saved=SaveDC(dc);
 SelectObject(dc,state.font);
 SetBkMode(dc,TRANSPARENT);
 const auto ink=GetPropW(item.hwndItem,buttonHotProperty)?RGB(255,195,130):RGB(255,159,69);
 SetTextColor(dc,ink);
 RECT text=item.rcItem;
 DrawTextW(dc,repositoryUrl,-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
 SIZE extent{};
 GetTextExtentPoint32W(dc,repositoryUrl,lstrlenW(repositoryUrl),&extent);
 const auto underlineY=(text.top+text.bottom+extent.cy)/2-1;
 const RECT underline{text.left,underlineY,std::min(text.right,text.left+extent.cx),underlineY+1};
 SetDCBrushColor(dc,ink);
 FillRect(dc,&underline,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
 if(controlfocus::visible(item))controlfocus::draw(dc,item.rcItem,state.dpi);
 RestoreDC(dc,saved);
}

LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
 auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,GWLP_USERDATA));
 if(msg==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
 if(!s)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){
 case WM_CREATE:{
  s->bg=CreateSolidBrush(modal::windowBackground);
  s->cardBrush=CreateSolidBrush(modal::cardBackground);
  s->cardBorder=CreatePen(PS_SOLID,1,modal::cardBorder);
  HINSTANCE h=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(w,GWLP_HINSTANCE));
  auto make=[&](const wchar_t* type,const wchar_t* text,DWORD style,int x,int y,int width,int height,int id){
   HWND c=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),h,nullptr);
   s->layout.add(c,x,y,width,height);
   return c;
  };
  make(L"STATIC",s->english?L"Supported Applications and Information":L"Unterstützte Programme und Infos",0,20,18,520,30,titleId);
  make(L"STATIC",s->english?L"Publisher: ReAlNoMo":L"Herausgeber: ReAlNoMo",SS_LEFT,20,50,520,22,publisherId);
  HWND repositoryLink=make(L"BUTTON",repositoryUrl,WS_TABSTOP|BS_OWNERDRAW,20,75,342,26,repositoryLinkId);
  SetWindowSubclass(repositoryLink,buttonHover,1,0);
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
  auto group=[&](const wchar_t* title,const std::vector<std::wstring>& values,int x,int titleId,int bodyId){
   if(values.empty())return;
   const int width=(games.empty()||apps.empty()?fullWidth:halfWidth)-2*cardPadding;
   const int left=x+cardPadding,top=groupsTop+cardPadding;
   const auto text=body(values);
   make(L"STATIC",title,SS_LEFT,left,top,width,titleHeight,titleId);
   const int rowsTop=top+titleAndGap,listHeight=s->listRows*listRowHeight+4;
   if(bodyId==4){
    make(L"EDIT",text.c_str(),ES_MULTILINE|ES_READONLY,left,rowsTop,width,listHeight,bodyId);
    make(L"STATIC",s->english?L"The scan may miss some installed apps.":L"Die Suche kann installierte Programme übersehen.",
         SS_LEFT,left,rowsTop+listHeight+detectionGap,width,detectionHeight,detectionId);
   }else{
    const int footerSpace=apps.empty()?0:detectionGap+detectionHeight;
    make(L"EDIT",text.c_str(),ES_MULTILINE|ES_READONLY,left,rowsTop,width,listHeight+footerSpace,bodyId);
   }
  };
  group(s->english?L"Games":L"Spiele",games,margin,10,3);
  group(s->english?L"Apps":L"Programme",apps,games.empty()?margin:margin+halfWidth+cardGap,11,4);
  const int settingsY=groupsTop+(s->listRows?listCardHeight(s->listRows,!apps.empty())+cardGap:0);
  const int left=margin+cardPadding,width=fullWidth-2*cardPadding;
  const int resolutionY=settingsY+cardPadding;
  make(L"STATIC",s->english?L"Game Custom Resolution":L"Benutzerdefinierte Spielauflösung",SS_LEFT,left,resolutionY,width,titleHeight,resolutionHeadingId);
  make(L"STATIC",s->english
   ?L"GameCompReady can apply the saved game resolution to your main monitor. When the game and desktop use the same resolution, Windows can switch between them faster because it does not have to change the display resolution."
   :L"GameCompReady kann die gespeicherte Spielauflösung auf den Hauptmonitor übernehmen. Nutzen Spiel und Desktop dieselbe Auflösung, kann der Wechsel zwischen Spiel und Desktop schneller gehen, weil Windows die Bildschirmauflösung dabei nicht umstellen muss.",
   SS_LEFT,left,resolutionY+titleAndGap,width,resolutionBodyHeight,2);
  make(L"STATIC",s->english
   ?L"“(not supported)” means Windows cannot use that game resolution on the main display. The checkbox is disabled."
   :L"„(nicht unterstützt)“ bedeutet, dass Windows diese Spielauflösung auf dem Hauptmonitor nicht anwenden kann. Das Kästchen ist deshalb gesperrt.",
   SS_LEFT,left,resolutionY+titleAndGap+resolutionBodyHeight+4,width,supportBodyHeight,16);
  auto feature=[&](int y,int titleId,int bodyId,const wchar_t* title,const wchar_t* text){
   make(L"STATIC",title,SS_LEFT,left,y,width,titleHeight,titleId);
   make(L"STATIC",text,SS_LEFT,left,y+titleAndGap,width,featureBodyHeight,bodyId);
  };
  const int colorsY=resolutionY+resolutionHeight+12;
  feature(colorsY,colorsHeadingId,colorsBodyId,
   s->english?L"Game Custom Colors":L"Benutzerdefinierte Spielfarben",
   s->english?L"Apply color settings for the selected game. Requires a compatible AMD or NVIDIA driver."
             :L"Übernimmt die Farben fürs ausgewählte Spiel. Benötigt einen passenden AMD- oder NVIDIA-Treiber.");
  feature(colorsY+featureStep,audioHeadingId,audioBodyId,
   s->english?L"Game Custom Audio":L"Benutzerdefinierte Spielaudioausgabe",
   s->english?L"Choose the playback device for your session. Reset restores the previous Windows output."
             :L"Wähle den Audioausgang fürs Spielen. Der Reset stellt den vorherigen Windows-Ausgang wieder her.");
  const int toolsY=settingsY+settingsHeight+cardGap;
  if(dmt||islc){
   make(L"STATIC",s->english?L"Recommended Tools":L"Empfohlene Werkzeuge",SS_LEFT,margin,toolsY,fullWidth,titleHeight,12);
   int cardY=toolsY+titleAndGap;
   const auto card=[&](const programs::App& app,int title,int body,const wchar_t* text){
    const int top=cardY+cardPadding;
    make(L"STATIC",app.name.c_str(),SS_LEFT,left,top,width,titleHeight,title);
    make(L"STATIC",text,SS_LEFT,left,top+titleAndGap,width,toolCardBodyHeight,body);
    cardY+=toolCardHeight+cardGap;
   };
   if(dmt){
    card(*dmt,dmtTitleId,dmtBodyId,s->english
     ?L"Set a hotkey for the cursor lock in DMT. With the lock active, the pointer cannot leave the main monitor in the CS2 menu (Esc). This prevents accidentally switching out of CS2 by clicking another monitor."
     :L"Richte in DMT eine Tastenkombination für die Cursorsperre ein. Ist sie aktiv, kann der Zeiger im CS2-Menü (Esc) den Hauptmonitor nicht verlassen. So verhinderst du versehentliches Raustabben durch Klicks auf andere Monitore.");
   }
   if(islc){
    card(*islc,islcTitleId,islcBodyId,s->english
     ?L"Monitors Windows' standby RAM cache and clears it at set thresholds or on demand. This may help if stutter is memory-related. An optional setting requests a custom timer resolution."
     :L"Überwacht den Windows-Standbycache im RAM und leert ihn bei eingestellten Grenzwerten oder manuell. Das kann bei speicherbedingten Rucklern helfen. Die Timerauflösung ist optional einstellbar.");
   }
  }
  const int updatesTitleY=toolsY+toolsHeight((dmt!=nullptr)+(islc!=nullptr))+cardPadding;
  make(L"STATIC",s->english?L"Game Updates":L"Spiele-Updates",SS_LEFT,left,updatesTitleY,width,titleHeight,updatesHeadingId);
  make(L"STATIC",s->english?L"Start Steam with Windows so game updates can download before you play.":L"Steam mit Windows starten, damit Spiele-Updates schon vor dem Spielen geladen werden können.",
       SS_LEFT,left,updatesTitleY+titleAndGap,width,updatesBodyHeight,updatesBodyId);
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
  drawCards(w,dc,*s);
  EndPaint(w,&paint);
  return 0;
 }
 case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:{
  HDC dc=reinterpret_cast<HDC>(wp);
  const int id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));
  const bool toolTitle=id==dmtTitleId||id==islcTitleId;
  const bool section=isSectionHeading(id);
  const bool inCard=toolTitle||id==dmtBodyId||id==islcBodyId||id==10||id==11||id==3||id==4
   ||id==resolutionHeadingId||id==2||id==16||id==colorsHeadingId||id==colorsBodyId
   ||id==audioHeadingId||id==audioBodyId||id==detectionId||id==updatesHeadingId||id==updatesBodyId;
  SetTextColor(dc,toolTitle?RGB(255,190,125):(id==titleId||section)?modal::sectionAccent:
                  id==detectionId?RGB(165,175,185):RGB(235,237,240));
  SetBkColor(dc,inCard?modal::cardBackground:modal::windowBackground);
  return reinterpret_cast<LRESULT>(inCard?s->cardBrush:s->bg);
 }
 case WM_DRAWITEM:{auto* d=reinterpret_cast<DRAWITEMSTRUCT*>(lp);if(d->CtlID==repositoryLinkId){drawRepositoryLink(*d,*s);return TRUE;}if(d->CtlID!=IDOK)break;bool hot=GetPropW(d->hwndItem,buttonHotProperty)!=nullptr;COLORREF color=(d->itemState&ODS_SELECTED)?RGB(220,125,40):hot?RGB(255,184,100):RGB(255,159,69);HBRUSH b=CreateSolidBrush(color);HPEN pen=CreatePen(PS_SOLID,1,hot?RGB(255,225,180):color);HGDIOBJ ob=SelectObject(d->hDC,b),op=SelectObject(d->hDC,pen);int radius=MulDiv(8,GetDpiForWindow(w),96);RoundRect(d->hDC,d->rcItem.left,d->rcItem.top,d->rcItem.right,d->rcItem.bottom,radius,radius);SelectObject(d->hDC,ob);SelectObject(d->hDC,op);DeleteObject(pen);DeleteObject(b);SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,RGB(18,20,24));wchar_t text[64]{};GetWindowTextW(d->hwndItem,text,64);DrawTextW(d->hDC,text,-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(controlfocus::visible(*d))controlfocus::draw(d->hDC,d->rcItem,GetDpiForWindow(d->hwndItem),RGB(35,25,17));return TRUE;}
 case WM_COMMAND:
  if(LOWORD(wp)==repositoryLinkId&&HIWORD(wp)==BN_CLICKED
     &&reinterpret_cast<HWND>(lp)==GetDlgItem(w,repositoryLinkId)){
   const auto opened=reinterpret_cast<INT_PTR>(ShellExecuteW(w,L"open",repositoryUrl,nullptr,nullptr,SW_SHOWNORMAL));
   if(opened<=32)MessageBoxW(w,s->english?L"Windows could not open the project link in your default browser."
                                       :L"Windows konnte den Projektlink nicht im Standardbrowser öffnen.",
                              L"GitHub",MB_OK|MB_ICONWARNING);
   return 0;
  }
  if(LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL){DestroyWindow(w);return 0;}
  break;
 case WM_CLOSE:DestroyWindow(w);return 0;
 case WM_DESTROY:
  DeleteObject(s->font);
  DeleteObject(s->heading);
  DeleteObject(s->groupFont);
  DeleteObject(s->bg);
  DeleteObject(s->cardBrush);
  DeleteObject(s->cardBorder);
  return 0;
 }return DefWindowProcW(w,msg,wp,lp);
}
}
void show(HWND owner,bool english,const std::vector<programs::App>& apps){
 int gameCount=0,appCount=0;
 bool hasDmt=false,hasIslc=false;
 for(const auto& app:apps){
  if(isGame(app.id))++gameCount;
  else if(app.id==L"DMT")hasDmt=true;
  else if(app.id==L"ISLC")hasIslc=true;
  else ++appCount;
 }
 const int longestList=std::max(gameCount,appCount);
 const int groupsEnd=groupsTop+(longestList?listCardHeight(longestList,appCount>0)+cardGap:0);
 const int closeY=groupsEnd+settingsHeight+cardGap+toolsHeight(hasDmt+hasIslc)+updatesHeight+cardGap;
 UINT dpi=GetDpiForWindow(owner);
 if(!dpi)dpi=96;
 State state{english,apps,owner,dpi,closeY,longestList,modal::Layout{contentWidth,closeY+50}};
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
