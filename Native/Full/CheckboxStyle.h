#pragma once
#include <windows.h>
namespace checkboxstyle {
// Subclasses an existing native checkbox or radio button, including controls with a label.
// Input, check state and accessibility remain owned by the native button.
// Returns false if subclassing fails.
bool attach(HWND button,COLORREF background=RGB(30,33,38));
}
