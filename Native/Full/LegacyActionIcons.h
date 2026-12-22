#pragma once
#include <windows.h>
namespace legacyicons { enum class Icon { Save, Settings, Create, Delete, Shortcut, Restore }; bool draw(HDC dc, const RECT& rect, UINT dpi, Icon icon, COLORREF color); bool drawLaunch(HDC dc, const RECT& rect, UINT dpi, bool header, bool hovered=false, bool enabled=true); }
