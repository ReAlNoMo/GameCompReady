#pragma once
#include <windows.h>
#include <algorithm>

namespace controlfocus {
inline bool visible(HWND control) {
 return IsWindowEnabled(control) && GetFocus()==control
  && !(SendMessageW(control,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS);
}

inline bool visible(const DRAWITEMSTRUCT& item) {
 return (item.itemState&ODS_FOCUS) && !(item.itemState&(ODS_DISABLED|ODS_NOFOCUSRECT))
  && !(SendMessageW(item.hwndItem,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS);
}

inline void draw(HDC dc,const RECT& bounds,UINT dpi,COLORREF color=RGB(235,237,240)) {
 const int inset=MulDiv(3,dpi,96);
 const int thickness=std::max(1,MulDiv(2,dpi,96));
 const int width=std::min<int>(MulDiv(22,dpi,96),bounds.right-bounds.left-2*inset);
 if(width<=0 || bounds.bottom-bounds.top<2*inset+thickness)return;
 const int left=bounds.left+(bounds.right-bounds.left-width)/2;
 const RECT line{left,bounds.bottom-inset-thickness,left+width,bounds.bottom-inset};
 HBRUSH brush=CreateSolidBrush(color);
 if(brush){
  FillRect(dc,&line,brush);
  DeleteObject(brush);
 }
}
}
