#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "CheckboxStyle.h"
#include "ControlFocus.h"
#include "UiIcons.h"
#include <algorithm>
#include <new>
#include <string>

namespace checkboxstyle { namespace {
constexpr wchar_t propertyName[] = L"MiniScripts.CS2Launcher.CheckboxStyle.OriginalProc";
struct State { WNDPROC original; COLORREF background; bool hovered=false; };
LRESULT CALLBACK checkboxProc(HWND button, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* state = static_cast<State*>(GetPropW(button, propertyName));
    if (!state) return DefWindowProcW(button, message, wParam, lParam);
    WNDPROC original = state->original;
    if(message==WM_MOUSEMOVE && IsWindowEnabled(button) && !state->hovered){state->hovered=true;TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,button,0};TrackMouseEvent(&track);InvalidateRect(button,nullptr,FALSE);}
    if((message==WM_MOUSELEAVE || (message==WM_ENABLE && !wParam)) && state->hovered){state->hovered=false;InvalidateRect(button,nullptr,FALSE);}
    if (message == WM_NCDESTROY) {
        RemovePropW(button, propertyName);
        LRESULT result = CallWindowProcW(original, button, message, wParam, lParam);
        delete state;
        return result;
    }
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_PAINT) {
        PAINTSTRUCT paint{}; HDC dc = BeginPaint(button, &paint);
        RECT area{}; GetClientRect(button, &area);
        HBRUSH background = CreateSolidBrush(state->background); FillRect(dc, &area, background); DeleteObject(background);
        UINT dpi = GetDpiForWindow(button); if (!dpi) dpi = 96;
        int side = std::min({MulDiv(16, static_cast<int>(dpi), 96), static_cast<int>(area.right), static_cast<int>(area.bottom)});
        int length = std::min(4096, GetWindowTextLengthW(button));
        std::wstring label(static_cast<size_t>(length) + 1, L'\0');
        if (length) { int copied = GetWindowTextW(button, label.data(), length + 1); label.resize(static_cast<size_t>(std::max(0, copied))); }
        else label.clear();
        int x = label.empty() ? (area.right - side) / 2 : MulDiv(2, static_cast<int>(dpi), 96);
        int y = (area.bottom - side) / 2;
        bool checked = SendMessageW(button, BM_GETCHECK, 0, 0) == BST_CHECKED;
        bool enabled = IsWindowEnabled(button) != FALSE;
        bool hot=enabled && state->hovered;
        COLORREF fill = checked ? (enabled ? (hot ? RGB(255, 190, 110) : RGB(255, 159, 69)) : RGB(118, 79, 45)) : RGB(30, 33, 38);
        COLORREF border = hot ? RGB(255, 159, 69) : checked ? fill : (enabled ? RGB(118, 128, 141) : RGB(72, 79, 88));
        const LONG_PTR type=GetWindowLongPtrW(button,GWL_STYLE)&BS_TYPEMASK;
        const bool radio=type==BS_RADIOBUTTON||type==BS_AUTORADIOBUTTON;
        HBRUSH brush = CreateSolidBrush(radio?RGB(30,33,38):fill); HPEN pen = CreatePen(PS_SOLID, std::max(1, MulDiv(1, static_cast<int>(dpi), 96)), border);
        HGDIOBJ oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
        if(radio)Ellipse(dc,x,y,x+side,y+side);
        else RoundRect(dc,x,y,x+side,y+side,MulDiv(4,static_cast<int>(dpi),96),MulDiv(4,static_cast<int>(dpi),96));
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(brush); DeleteObject(pen);
        if(radio&&checked&&side>4){
            const int inset=side/4;
            brush=CreateSolidBrush(fill);
            oldBrush=SelectObject(dc,brush);
            oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
            Ellipse(dc,x+inset,y+inset,x+side-inset,y+side-inset);
            SelectObject(dc,oldBrush); SelectObject(dc,oldPen); DeleteObject(brush);
        }else if(checked&&side>4){
            const RECT mark{x,y,x+side,y+side};
            uiicons::draw(dc,mark,dpi,uiicons::Icon::Check,enabled?RGB(29,30,32):RGB(62,53,46),14);
        }
        if (!label.empty()) {
            HFONT font = reinterpret_cast<HFONT>(SendMessageW(button, WM_GETFONT, 0, 0));
            HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, !enabled ? RGB(130, 136, 144) : hot ? RGB(255, 159, 69) : RGB(243, 244, 246));
            RECT textArea{x + side + MulDiv(9, static_cast<int>(dpi), 96), area.top, area.right, area.bottom};
            DrawTextW(dc, label.c_str(), static_cast<int>(label.size()), &textArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            if (oldFont) SelectObject(dc, oldFont);
        }
        if (controlfocus::visible(button)) controlfocus::draw(dc, area, dpi);
        EndPaint(button, &paint); return 0;
    }
    LRESULT result = CallWindowProcW(original, button, message, wParam, lParam);
    if (message == BM_SETCHECK || message == BM_CLICK || message == WM_LBUTTONUP || message == WM_KEYUP || message == WM_SETTEXT || message == WM_ENABLE || message == WM_SETFOCUS || message == WM_KILLFOCUS || message == WM_UPDATEUISTATE || message == WM_DPICHANGED)
        InvalidateRect(button, nullptr, FALSE);
    return result;
}
}
bool attach(HWND button,COLORREF background) {
    if (!button || GetPropW(button, propertyName)) return false;
    auto* state = new (std::nothrow) State{}; if (!state) return false;
    state->background=background;
    state->original = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(button, GWLP_WNDPROC));
    if (!state->original || !SetPropW(button, propertyName, state)) { delete state; return false; }
    SetLastError(0);
    if (!SetWindowLongPtrW(button, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(checkboxProc)) && GetLastError()) {
        RemovePropW(button, propertyName); delete state; return false;
    }
    InvalidateRect(button, nullptr, FALSE);
    return true;
}
}
