#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "CheckboxStyle.h"
#include <algorithm>
#include <new>
#include <string>
#include <string>

namespace checkboxstyle { namespace {
constexpr wchar_t propertyName[] = L"MiniScripts.CS2Launcher.CheckboxStyle.OriginalProc";
struct State { WNDPROC original; bool hovered=false; };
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
        HBRUSH background = CreateSolidBrush(RGB(30, 33, 38)); FillRect(dc, &area, background); DeleteObject(background);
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
        HBRUSH brush = CreateSolidBrush(fill); HPEN pen = CreatePen(PS_SOLID, std::max(1, MulDiv(1, static_cast<int>(dpi), 96)), border);
        HGDIOBJ oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
        RoundRect(dc, x, y, x + side, y + side, MulDiv(4, static_cast<int>(dpi), 96), MulDiv(4, static_cast<int>(dpi), 96));
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(brush); DeleteObject(pen);
        if (checked && side > 4) {
            HPEN tick = CreatePen(PS_SOLID, std::max(1, MulDiv(2, static_cast<int>(dpi), 96)), enabled ? RGB(29, 30, 32) : RGB(62, 53, 46));
            oldPen = SelectObject(dc, tick);
            MoveToEx(dc, x + side * 2 / 10, y + side * 5 / 10, nullptr);
            LineTo(dc, x + side * 4 / 10, y + side * 7 / 10);
            LineTo(dc, x + side * 8 / 10, y + side * 3 / 10);
            SelectObject(dc, oldPen); DeleteObject(tick);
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
        if (GetFocus() == button && enabled) { RECT focus = area; InflateRect(&focus, -1, -1); DrawFocusRect(dc, &focus); }
        EndPaint(button, &paint); return 0;
    }
    LRESULT result = CallWindowProcW(original, button, message, wParam, lParam);
    if (message == BM_SETCHECK || message == BM_CLICK || message == WM_LBUTTONUP || message == WM_KEYUP || message == WM_SETTEXT || message == WM_ENABLE || message == WM_SETFOCUS || message == WM_KILLFOCUS || message == WM_DPICHANGED)
        InvalidateRect(button, nullptr, TRUE);
    return result;
}
}
bool attach(HWND button) {
    if (!button || GetPropW(button, propertyName)) return false;
    auto* state = new (std::nothrow) State{}; if (!state) return false;
    state->original = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(button, GWLP_WNDPROC));
    if (!state->original || !SetPropW(button, propertyName, state)) { delete state; return false; }
    SetLastError(0);
    if (!SetWindowLongPtrW(button, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(checkboxProc)) && GetLastError()) {
        RemovePropW(button, propertyName); delete state; return false;
    }
    InvalidateRect(button, nullptr, TRUE);
    return true;
}
}
