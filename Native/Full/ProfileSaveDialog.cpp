#include "ProfileSaveDialog.h"
#include "ControlFocus.h"
#include "ModalLayout.h"
#include <commctrl.h>
#include <dwmapi.h>

namespace profilesavedialog {
namespace {
constexpr wchar_t windowClass[]=L"GameCompReady.ProfileSave";
constexpr wchar_t hoverProperty[]=L"GameCompReady.ProfileSave.Hot";
constexpr int contentWidth=410, contentHeight=151;
constexpr int headingId=101, nameId=102, explanationId=103;
constexpr COLORREF background=RGB(23,26,30);
constexpr COLORREF accent=RGB(255,159,69);
constexpr COLORREF textColor=RGB(235,237,240);

struct State {
 const wchar_t* title;
 const wchar_t* explanation;
 const wchar_t* save;
 const wchar_t* discard;
 const wchar_t* cancel;
 std::wstring name;
 UINT dpi;
 int result=IDCANCEL;
 modal::Layout layout{contentWidth,contentHeight};
 HBRUSH brush=nullptr;
 HFONT normal=nullptr, heading=nullptr;
};

std::wstring displayName(const std::wstring& name){
 constexpr size_t limit=512;
 std::wstring label=name.substr(0,limit);
 if(label.size()<name.size()){
  // Do not leave an incomplete UTF-16 surrogate pair at the boundary.
  if(label.back()>=0xd800&&label.back()<=0xdbff)label.pop_back();
  label+=L"\u2026";
 }
 std::replace_if(label.begin(),label.end(),[](wchar_t c){return c<32;},L' ');
 return label;
}

LRESULT CALLBACK buttonProc(HWND button,UINT message,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
 switch(message){
 case WM_MOUSEMOVE:
  if(!GetPropW(button,hoverProperty)){
   TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,button,0};
   if(TrackMouseEvent(&track)&&SetPropW(button,hoverProperty,reinterpret_cast<HANDLE>(1)))
    InvalidateRect(button,nullptr,FALSE);
  }
  break;
 case WM_MOUSELEAVE:
  if(RemovePropW(button,hoverProperty))InvalidateRect(button,nullptr,FALSE);
  break;
 case WM_GETDLGCODE:
  if(lp&&(wp==VK_RETURN||wp==VK_ESCAPE)){
   const auto* key=reinterpret_cast<const MSG*>(lp);
   if(key->message==WM_KEYDOWN)return DLGC_WANTMESSAGE;
  }
  break;
 case WM_KEYDOWN:
  if(wp==VK_RETURN){
   SendMessageW(button,BM_CLICK,0,0);
   return 0;
  }
  if(wp==VK_ESCAPE){
   SendMessageW(GetParent(button),WM_CLOSE,0,0);
   return 0;
  }
  break;
 case WM_NCDESTROY:
  RemovePropW(button,hoverProperty);
  RemoveWindowSubclass(button,buttonProc,id);
  break;
 }
 return DefSubclassProc(button,message,wp,lp);
}

void setFonts(HWND window,State& state){
 const auto make=[&](int size,int weight){
  return CreateFontW(-MulDiv(size,state.dpi,96),0,0,0,weight,FALSE,FALSE,FALSE,
   DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 };
 const HFONT normal=make(14,FW_NORMAL), heading=make(16,FW_BOLD);
 if(!normal||!heading){
  if(normal)DeleteObject(normal);
  if(heading)DeleteObject(heading);
  return;
 }
 for(HWND child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
  const auto font=GetDlgCtrlID(child)==headingId?heading:normal;
  SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(font),FALSE);
 }
 if(state.normal)DeleteObject(state.normal);
 if(state.heading)DeleteObject(state.heading);
 state.normal=normal;
 state.heading=heading;
}

bool createControls(HWND window,State& state){
 const auto instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window,GWLP_HINSTANCE));
 const auto make=[&](const wchar_t* type,const wchar_t* label,DWORD style,int id,int x,int y,int width,int height){
  const auto child=CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|style,0,0,1,1,window,
   reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance,nullptr);
  if(child)state.layout.add(child,x,y,width,height);
  return child;
 };
 constexpr int margin=20, textWidth=contentWidth-2*margin;
 if(!make(L"STATIC",state.title,SS_LEFT|SS_NOPREFIX,headingId,margin,17,textWidth,23)
    ||!make(L"STATIC",state.name.c_str(),SS_LEFTNOWORDWRAP|SS_NOPREFIX|SS_ENDELLIPSIS,nameId,margin,45,textWidth,21)
    ||!make(L"STATIC",state.explanation,SS_LEFT|SS_NOPREFIX,explanationId,margin,72,textWidth,34))
  return false;
 constexpr int buttonWidth=111, buttonGap=8;
 constexpr int cancelX=contentWidth-margin-buttonWidth;
 const auto button=[&](const wchar_t* label,int id,int x){
  const auto child=make(L"BUTTON",label,WS_TABSTOP|BS_OWNERDRAW,id,x,105,buttonWidth,32);
  return child&&SetWindowSubclass(child,buttonProc,1,0);
 };
 return button(state.save,IDYES,cancelX-2*(buttonWidth+buttonGap))
     && button(state.discard,IDNO,cancelX-(buttonWidth+buttonGap))
     && button(state.cancel,IDCANCEL,cancelX);
}

void drawButton(const DRAWITEMSTRUCT& item,const State& state){
 FillRect(item.hDC,&item.rcItem,state.brush);
 const bool primary=item.CtlID==IDYES;
 const bool destructive=item.CtlID==IDNO;
 const bool hot=GetPropW(item.hwndItem,hoverProperty)!=nullptr;
 const bool pressed=(item.itemState&ODS_SELECTED)!=0;
 COLORREF fill=pressed?RGB(60,66,75):RGB(39,44,52);
 COLORREF edge=hot?accent:RGB(65,72,82);
 COLORREF color=textColor;
 if(primary){
  fill=pressed?RGB(220,125,40):hot?RGB(255,184,100):accent;
  edge=hot?RGB(255,225,180):fill;
  color=RGB(18,20,24);
 }
 if(destructive){
  fill=pressed?RGB(73,45,46):hot?RGB(52,36,39):RGB(35,32,38);
  edge=hot?RGB(240,100,100):RGB(125,69,76);
  color=RGB(255,155,155);
 }
 HBRUSH brush=CreateSolidBrush(fill);
 HPEN pen=CreatePen(PS_SOLID,1,edge);
 if(brush&&pen){
  const auto oldBrush=SelectObject(item.hDC,brush);
  const auto oldPen=SelectObject(item.hDC,pen);
  const int radius=MulDiv(8,state.dpi,96);
  RoundRect(item.hDC,item.rcItem.left,item.rcItem.top,item.rcItem.right,item.rcItem.bottom,radius,radius);
  SelectObject(item.hDC,oldBrush);
  SelectObject(item.hDC,oldPen);
 }
 if(brush)DeleteObject(brush);
 if(pen)DeleteObject(pen);
 SetBkMode(item.hDC,TRANSPARENT);
 SetTextColor(item.hDC,color);
 const wchar_t* label=primary?state.save:destructive?state.discard:state.cancel;
 RECT bounds=item.rcItem;
 const auto previousFont=state.normal?SelectObject(item.hDC,state.normal):nullptr;
 DrawTextW(item.hDC,label,-1,&bounds,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
 if(previousFont)SelectObject(item.hDC,previousFont);
 if(controlfocus::visible(item))controlfocus::draw(item.hDC,item.rcItem,state.dpi,color);
}

LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wp,LPARAM lp){
 if(message==WM_NCCREATE){
  const auto creation=reinterpret_cast<const CREATESTRUCTW*>(lp);
  SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
 }
 auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));
 if(!state)return DefWindowProcW(window,message,wp,lp);
 switch(message){
 case WM_CREATE:
  state->brush=CreateSolidBrush(background);
  if(!state->brush||!createControls(window,*state))return -1;
  setFonts(window,*state);
  state->layout.update(window,state->dpi);
  return 0;
 case WM_ACTIVATE:
  if(LOWORD(wp)!=WA_INACTIVE){
   if(!IsChild(window,GetFocus()))SetFocus(GetDlgItem(window,IDCANCEL));
   state->layout.revealFocus(window);
   return 0;
  }
  break;
 case DM_GETDEFID:
  return MAKELRESULT(IDCANCEL,DC_HASDEFID);
 case WM_DPICHANGED:{
  state->dpi=HIWORD(wp);
  const auto& suggested=*reinterpret_cast<const RECT*>(lp);
  MONITORINFO monitor{sizeof(monitor),{},{},0};
  if(GetMonitorInfoW(MonitorFromRect(&suggested,MONITOR_DEFAULTTONEAREST),&monitor))
   modal::resize(window,modal::place(suggested,monitor.rcWork,contentWidth,contentHeight,state->dpi));
  else
   modal::resize(window,modal::place(window,suggested,contentWidth,contentHeight,state->dpi));
  setFonts(window,*state);
  state->layout.update(window,state->dpi);
  state->layout.revealFocus(window);
  return 0;
 }
 case WM_HSCROLL:case WM_VSCROLL:
  if(!lp){
   state->layout.scroll(window,message==WM_HSCROLL?SB_HORZ:SB_VERT,wp);
   return 0;
  }
  break;
 case WM_MOUSEWHEEL:
  if(state->layout.wheel(window,wp))return 0;
  break;
 case WM_ERASEBKGND:
  return 1;
 case WM_PAINT:{
  PAINTSTRUCT paint{};
  const HDC dc=BeginPaint(window,&paint);
  FillRect(dc,&paint.rcPaint,state->brush);
  EndPaint(window,&paint);
  return 0;
 }
 case WM_CTLCOLORSTATIC:{
  const auto dc=reinterpret_cast<HDC>(wp);
  const int id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));
  SetTextColor(dc,id==headingId?accent:id==nameId?RGB(165,175,185):textColor);
  SetBkColor(dc,background);
  return reinterpret_cast<LRESULT>(state->brush);
 }
 case WM_DRAWITEM:
  if(auto* item=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);item&&item->CtlType==ODT_BUTTON){
   drawButton(*item,*state);
   return TRUE;
  }
  break;
 case WM_COMMAND:
  if(LOWORD(wp)==IDYES||LOWORD(wp)==IDNO||LOWORD(wp)==IDCANCEL){
   state->result=LOWORD(wp);
   DestroyWindow(window);
   return 0;
  }
  break;
 case WM_CLOSE:
  state->result=IDCANCEL;
  DestroyWindow(window);
  return 0;
 case WM_NCDESTROY:
  if(state->normal)DeleteObject(state->normal);
  if(state->heading)DeleteObject(state->heading);
  if(state->brush)DeleteObject(state->brush);
  SetWindowLongPtrW(window,GWLP_USERDATA,0);
  break;
 }
 return DefWindowProcW(window,message,wp,lp);
}
}

int show(HWND owner,bool english,const std::wstring& profileName){
 RECT anchor{};
 if(!GetWindowRect(owner,&anchor))return IDCANCEL;
 const UINT dpi=GetDpiForWindow(owner);
 State state{
  english?L"Unsaved Profile Changes":L"Ungespeicherte Profiländerungen",
  english?L"Save your profile changes before continuing?":L"Möchtest du die Profiländerungen speichern?",
  english?L"Save":L"Speichern",english?L"Discard":L"Verwerfen",english?L"Cancel":L"Abbrechen",
  displayName(profileName),dpi?dpi:96
 };
 const auto instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner,GWLP_HINSTANCE));
 WNDCLASSW cls{};
 cls.lpfnWndProc=windowProc;
 cls.hInstance=instance;
 cls.lpszClassName=windowClass;
 cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
 if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return IDCANCEL;
 const auto placement=modal::place(owner,anchor,contentWidth,contentHeight,state.dpi);
 const auto& bounds=placement.bounds;
 const auto window=CreateWindowExW(modal::extendedStyle,windowClass,L"GameCompReady",placement.style,
    bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,owner,nullptr,instance,&state);
 if(!window)return IDCANCEL;
 auto icon=SendMessageW(owner,WM_GETICON,ICON_SMALL,0);
 if(!icon)icon=GetClassLongPtrW(owner,GCLP_HICONSM);
 if(!icon)icon=GetClassLongPtrW(owner,GCLP_HICON);
 if(icon){
  SendMessageW(window,WM_SETICON,ICON_SMALL,icon);
  SendMessageW(window,WM_SETICON,ICON_BIG,icon);
 }
 const BOOL dark=TRUE;
 if(FAILED(DwmSetWindowAttribute(window,20,&dark,sizeof(dark))))
  DwmSetWindowAttribute(window,19,&dark,sizeof(dark));
 modal::run(owner,window,state.layout);
 return state.result;
}
}
