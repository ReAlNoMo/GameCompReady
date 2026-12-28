#pragma once
#include <windows.h>
#include <algorithm>
#include <vector>

namespace modal {
constexpr DWORD frameStyle=WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN;
constexpr DWORD extendedStyle=WS_EX_DLGMODALFRAME|WS_EX_CONTROLPARENT;
constexpr COLORREF windowBackground=RGB(23,26,30),cardBackground=RGB(30,33,38);
constexpr COLORREF cardBorder=RGB(65,72,82),sectionAccent=RGB(255,159,69);

struct Placement { RECT bounds; DWORD style; };

inline Placement place(const RECT& anchor,const RECT& work,int width,int height,UINT dpi){
 RECT size{0,0,MulDiv(width,dpi,96),MulDiv(height,dpi,96)};
 DWORD style=frameStyle;
 for(;;){
  RECT outer=size;
  AdjustWindowRectExForDpi(&outer,frameStyle,FALSE,extendedStyle,dpi);
  const LONG w=outer.right-outer.left+((style&WS_VSCROLL)?GetSystemMetricsForDpi(SM_CXVSCROLL,dpi):0);
  const LONG h=outer.bottom-outer.top+((style&WS_HSCROLL)?GetSystemMetricsForDpi(SM_CYHSCROLL,dpi):0);
  const LONG maxW=work.right-work.left,maxH=work.bottom-work.top;
  DWORD next=style|(w>maxW?WS_HSCROLL:0)|(h>maxH?WS_VSCROLL:0);
  if(next!=style){style=next;continue;}
  const LONG fitW=std::min(w,maxW),fitH=std::min(h,maxH);
  const LONG x=std::clamp((anchor.left+anchor.right-fitW)/2,work.left,work.right-fitW);
  const LONG y=std::clamp((anchor.top+anchor.bottom-fitH)/2,work.top,work.bottom-fitH);
  return {{x,y,x+fitW,y+fitH},style};
 }
}

inline Placement place(HWND owner,const RECT& anchor,int width,int height,UINT dpi){
 MONITORINFO monitor{sizeof(monitor),{},{},0};
 if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTOPRIMARY),&monitor))
  SystemParametersInfoW(SPI_GETWORKAREA,0,&monitor.rcWork,0);
 return place(anchor,monitor.rcWork,width,height,dpi);
}

class Layout {
public:
 Layout(int width,int height):width_(width),height_(height){}
 void add(HWND child,int x,int y,int width,int height){
  controls_.push_back({child,x,y,width,height});
  laidOut_=false;
 }

 RECT viewportRect(RECT rect) const {
  return {pixels(rect.left)-x_,pixels(rect.top)-y_,pixels(rect.right)-x_,pixels(rect.bottom)-y_};
 }

 void update(HWND window,UINT dpi){
  RECT client{};
  GetClientRect(window,&client);
  if(laidOut_&&dpi==dpi_&&client.right==pageX_&&client.bottom==pageY_)return;
  dpi_=dpi;
  pageX_=client.right;
  pageY_=client.bottom;
  move(window,x_,y_,true);
  laidOut_=true;
 }

 void scroll(HWND window,int bar,WPARAM command){
  int position=bar==SB_HORZ?x_:y_;
  const int page=bar==SB_HORZ?pageX_:pageY_;
  switch(LOWORD(command)){
   case SB_LINEUP:position-=pixels(30);break;
   case SB_LINEDOWN:position+=pixels(30);break;
   case SB_PAGEUP:position-=page;break;
   case SB_PAGEDOWN:position+=page;break;
   case SB_TOP:position=0;break;
   case SB_BOTTOM:position=pixels(bar==SB_HORZ?width_:height_);break;
   case SB_THUMBTRACK:case SB_THUMBPOSITION:{
    SCROLLINFO info{sizeof(info),SIF_TRACKPOS,0,0,0,0,0};
    GetScrollInfo(window,bar,&info);
    position=info.nTrackPos;
    break;
   }
   default:return;
  }
  if(bar==SB_HORZ)move(window,position,y_);
  else move(window,x_,position);
 }

 bool wheel(HWND window,WPARAM input){
  if(!(GetWindowLongPtrW(window,GWL_STYLE)&WS_VSCROLL))return false;
  wheelDelta_+=static_cast<short>(HIWORD(input));
  const int lines=wheelDelta_/WHEEL_DELTA;
  wheelDelta_%=WHEEL_DELTA;
  move(window,x_,y_-lines*pixels(90));
  return true;
 }

 void revealFocus(HWND window){
  HWND focus=GetFocus();
  for(const auto& item:controls_)if(item.child==focus){
   auto reveal=[](int start,int size,int offset,int page){
    if(start<offset||size>page)return start;
    return std::max(offset,start+size-page);
   };
   RECT bounds{};
   GetWindowRect(focus,&bounds);
   move(window,reveal(pixels(item.x),bounds.right-bounds.left,x_,pageX_),
        reveal(pixels(item.y),bounds.bottom-bounds.top,y_,pageY_));
   break;
  }
 }

private:
 struct Control { HWND child; int x,y,width,height; };
 int pixels(int value)const{return MulDiv(value,dpi_,96);}
 void move(HWND window,int x,int y,bool layout=false){
  const int width=pixels(width_),height=pixels(height_);
  x=std::clamp(x,0,std::max(0,width-pageX_));
  y=std::clamp(y,0,std::max(0,height-pageY_));
  if(!layout&&x==x_&&y==y_)return;
  x_=x;y_=y;
  const SCROLLINFO horizontal{sizeof(horizontal),SIF_RANGE|SIF_PAGE|SIF_POS,0,width-1,static_cast<UINT>(pageX_),x_,0};
  const SCROLLINFO vertical{sizeof(vertical),SIF_RANGE|SIF_PAGE|SIF_POS,0,height-1,static_cast<UINT>(pageY_),y_,0};
  if(GetWindowLongPtrW(window,GWL_STYLE)&WS_HSCROLL)SetScrollInfo(window,SB_HORZ,&horizontal,TRUE);
  if(GetWindowLongPtrW(window,GWL_STYLE)&WS_VSCROLL)SetScrollInfo(window,SB_VERT,&vertical,TRUE);
  const UINT flags=SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW|(layout?0:SWP_NOSIZE);
  HDWP group=BeginDeferWindowPos(static_cast<int>(controls_.size()));
  for(const auto& item:controls_){
   if(!group)break;
   group=DeferWindowPos(group,item.child,nullptr,pixels(item.x)-x_,pixels(item.y)-y_,
                       pixels(item.width),pixels(item.height),flags);
  }
  if(!group||!EndDeferWindowPos(group)){
   for(const auto& item:controls_)
    SetWindowPos(item.child,nullptr,pixels(item.x)-x_,pixels(item.y)-y_,
                 pixels(item.width),pixels(item.height),flags);
  }
  // The dialog paints the finished background and cards in WM_PAINT.
  RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
 }
 int width_,height_,x_=0,y_=0,pageX_=0,pageY_=0,wheelDelta_=0;
 UINT dpi_=96;
 bool laidOut_=false;
 std::vector<Control> controls_;
};

inline void resize(HWND window,const Placement& placement){
 const auto style=GetWindowLongPtrW(window,GWL_STYLE);
 if((style&WS_HSCROLL)!=(placement.style&WS_HSCROLL))
  ShowScrollBar(window,SB_HORZ,(placement.style&WS_HSCROLL)!=0);
 if((style&WS_VSCROLL)!=(placement.style&WS_VSCROLL))
  ShowScrollBar(window,SB_VERT,(placement.style&WS_VSCROLL)!=0);
 const auto& r=placement.bounds;
 RECT current{};
 if(!GetWindowRect(window,&current)||!EqualRect(&r,&current))
  SetWindowPos(window,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
}

inline void run(HWND owner,HWND window,Layout& layout){
 EnableWindow(owner,FALSE);
 ShowWindow(window,SW_SHOW);
 MSG message{};
 BOOL result=1;
 while(IsWindow(window)&&(result=GetMessageW(&message,nullptr,0,0))>0){
  HWND focus=GetFocus();
  if(!IsDialogMessageW(window,&message)){
   TranslateMessage(&message);
   DispatchMessageW(&message);
  }
  if(IsWindow(window)&&focus!=GetFocus())layout.revealFocus(window);
 }
 EnableWindow(owner,TRUE);
 if(IsWindow(window))DestroyWindow(window);
 SetForegroundWindow(owner);
 if(result==0)PostQuitMessage(static_cast<int>(message.wParam));
}
}
