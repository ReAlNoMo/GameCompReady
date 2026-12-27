#pragma once
#include <windows.h>

namespace launcherpane {
using Input=LRESULT (*)(void* context,HWND pane,UINT message,WPARAM,LPARAM);

// The callback handles pane painting and pointer/scroll input on the UI thread.
// WM_PAINT and WM_PRINTCLIENT both supply an HDC in WPARAM.
// It must remain valid together with its context until the child is destroyed.
HWND create(HWND owner,HINSTANCE instance,int id,void* context,Input input);
}
