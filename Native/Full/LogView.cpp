#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "LogView.h"
#include <richedit.h>
namespace logview {
HWND create(HWND parent,HINSTANCE instance,int id,HFONT font) {
 static HMODULE library=LoadLibraryExW(L"msftedit.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!library)return nullptr;
 HWND edit=CreateWindowExW(0,MSFTEDIT_CLASS,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL,0,0,10,10,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance,nullptr);
 if(!edit)return nullptr;
 SendMessageW(edit,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
 SendMessageW(edit,EM_EXLIMITTEXT,0,262144);
 SendMessageW(edit,EM_SETBKGNDCOLOR,0,RGB(30,33,38));
 return edit;
}
void append(HWND edit,const std::wstring& text,Kind kind) {
 if(!edit)return;
 COLORREF color=RGB(204,222,239);
 switch(kind){case Kind::Heading:color=RGB(255,157,60);break;case Kind::Success:color=RGB(145,224,166);break;case Kind::Warning:color=RGB(255,191,105);break;case Kind::Error:color=RGB(255,112,108);break;case Kind::Info:break;}
 SendMessageW(edit,EM_SETSEL,static_cast<WPARAM>(-1),static_cast<LPARAM>(-1));
 CHARFORMAT2W format{};format.cbSize=sizeof(format);format.dwMask=CFM_COLOR|CFM_BOLD;format.crTextColor=color;format.dwEffects=kind==Kind::Heading?CFE_BOLD:0;
 SendMessageW(edit,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&format));
 std::wstring line=text+L"\r\n";
 SendMessageW(edit,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(line.c_str()));
 SendMessageW(edit,EM_SCROLLCARET,0,0);
 HWND scrollbar=reinterpret_cast<HWND>(GetPropW(edit,L"CS2DarkLogScroll"));
 if(scrollbar)InvalidateRect(scrollbar,nullptr,FALSE);
}
}
