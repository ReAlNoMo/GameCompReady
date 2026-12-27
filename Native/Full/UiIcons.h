#pragma once
#include <windows.h>

namespace uiicons {
enum class Icon { Save, Settings, Create, Delete, Shortcut, Restore, Info, ChevronDown, ChevronRight, Check, Scan, Stop };
enum class CategoryIcon { None, Platform, Game, DesktopTool, VoiceChat };
bool drawCategory(HDC dc,const RECT& bounds,UINT dpi,CategoryIcon icon,bool enabled=true);
bool draw(HDC dc,const RECT& bounds,UINT dpi,Icon icon,COLORREF color,int logicalSize=19,COLORREF accent=CLR_INVALID);
bool drawLaunch(HDC dc,const RECT& bounds,UINT dpi,bool header,bool hovered=false,bool enabled=true);
}
