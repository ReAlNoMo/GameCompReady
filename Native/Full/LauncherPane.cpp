#include "LauncherPane.h"

namespace launcherpane {
namespace {
constexpr wchar_t windowClass[]=L"GameCompReady.LauncherPane";
constexpr int contextSlot=0, inputSlot=sizeof(LONG_PTR);

struct Creation {
 void* context;
 Input input;
};

LRESULT CALLBACK paneProc(HWND pane,UINT message,WPARAM wp,LPARAM lp){
 switch(message){
 case WM_NCCREATE:{
  const auto* params=reinterpret_cast<const CREATESTRUCTW*>(lp);
  const auto* creation=static_cast<const Creation*>(params->lpCreateParams);
  if(!creation||!creation->input)return FALSE;
  SetWindowLongPtrW(pane,contextSlot,reinterpret_cast<LONG_PTR>(creation->context));
  SetWindowLongPtrW(pane,inputSlot,reinterpret_cast<LONG_PTR>(creation->input));
  break;
 }
 case WM_ERASEBKGND:
  return 1;
 case WM_COMMAND:
 case WM_NOTIFY:
 case WM_CTLCOLORSTATIC:
 case WM_CTLCOLORBTN:
 case WM_CTLCOLOREDIT:
 case WM_CTLCOLORLISTBOX:
 case WM_DRAWITEM:
  return SendMessageW(GetParent(pane),message,wp,lp);
 case WM_HSCROLL:
  if(lp)return SendMessageW(GetParent(pane),message,wp,lp);
  break;
 case WM_PAINT:{
  const auto input=reinterpret_cast<Input>(GetWindowLongPtrW(pane,inputSlot));
  if(!input)break;
  PAINTSTRUCT paint{};
  const auto dc=BeginPaint(pane,&paint);
  const auto result=input(reinterpret_cast<void*>(GetWindowLongPtrW(pane,contextSlot)),pane,message,
   reinterpret_cast<WPARAM>(dc),lp);
  EndPaint(pane,&paint);
  return result;
 }
 case WM_PRINTCLIENT:
 case WM_VSCROLL:
 case WM_MOUSEWHEEL:
 case WM_MOUSEMOVE:
 case WM_MOUSELEAVE:
 case WM_LBUTTONDOWN:
 case WM_LBUTTONUP:
 case WM_CAPTURECHANGED:{
  const auto input=reinterpret_cast<Input>(GetWindowLongPtrW(pane,inputSlot));
  if(input)return input(reinterpret_cast<void*>(GetWindowLongPtrW(pane,contextSlot)),pane,message,wp,lp);
  break;
 }
 }
 return DefWindowProcW(pane,message,wp,lp);
}
}

HWND create(HWND owner,HINSTANCE instance,int id,void* context,Input input){
 WNDCLASSW cls{};
 cls.lpfnWndProc=paneProc;
 cls.cbWndExtra=2*sizeof(LONG_PTR);
 cls.hInstance=instance;
 cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
 cls.lpszClassName=windowClass;
 if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return nullptr;
 Creation creation{context,input};
 return CreateWindowExW(WS_EX_CONTROLPARENT,windowClass,L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,
  0,0,0,0,owner,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance,&creation);
}
}
