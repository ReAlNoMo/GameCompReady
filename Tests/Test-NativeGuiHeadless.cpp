#include "Gui.h"
#include <commctrl.h>
#include <cassert>
#include <string>
#include <vector>
int main() {
 HINSTANCE instance=GetModuleHandleW(nullptr);
 WNDCLASSW cls{}; cls.hInstance=instance;cls.lpfnWndProc=DefWindowProcW;cls.lpszClassName=L"CS2NativeGuiTestWindow";assert(RegisterClassW(&cls));
 HWND window=CreateWindowExW(0,cls.lpszClassName,L"test",WS_OVERLAPPEDWINDOW,0,0,856,1000,nullptr,nullptr,instance,nullptr);assert(window);
 {
  gui::View view;view.create(window,instance);view.layout(856,1000);
  // Profile label is translated and highlighted; combo matches the profile name field height.
  for(bool en:{false,true}){view.setLanguage(en);HWND label=FindWindowExW(window,nullptr,L"STATIC",en?L"Profile:":L"Profil:");assert(label);HDC dc=GetDC(label);view.controlColor(dc,label);assert(GetTextColor(dc)==RGB(255,159,69));ReleaseDC(label,dc);}
  {RECT combo{},edit{};assert(GetWindowRect(GetDlgItem(window,gui::Profile),&combo));assert(GetWindowRect(GetDlgItem(window,gui::ProfileName),&edit));assert(combo.bottom-combo.top==edit.bottom-edit.top);}
  // The profile controls track hover and clear it on leave and disable.
  for(int id:{gui::Profile,gui::ProfileName}){HWND control=GetDlgItem(window,id);SendMessageW(control,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(hover::actionHot(control));SendMessageW(control,WM_MOUSELEAVE,0,0);assert(!hover::actionHot(control));EnableWindow(control,FALSE);SendMessageW(control,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(!hover::actionHot(control));EnableWindow(control,TRUE);}
  // Verify the resolution card's actual parent rendering changes and resets on hover.
  {HDC dc=CreateCompatibleDC(nullptr);assert(dc);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=856;info.bmiHeader.biHeight=-1000;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);assert(image&&bits);HGDIOBJ old=SelectObject(dc,image);
   auto render=[&](){RECT area{0,0,856,1000};FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));view.paint(dc);GdiFlush();auto* pixels=static_cast<unsigned char*>(bits);return std::vector<unsigned char>(pixels,pixels+856*1000*4);};
   HWND apply=GetDlgItem(window,gui::ApplyResolution);for(bool checked:{false,true}){view.setApplyResolution(checked);auto normal=render();SendMessageW(apply,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(render()!=normal);SendMessageW(apply,WM_MOUSELEAVE,0,0);assert(render()==normal);EnableWindow(apply,FALSE);auto disabled=render();SendMessageW(apply,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(render()==disabled);EnableWindow(apply,TRUE);}SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);}
  // Verify actual owner-drawn pixels change on hover and return on leave; disabled stays unchanged.
  { HDC dc=CreateCompatibleDC(nullptr);assert(dc);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=64;info.bmiHeader.biHeight=-64;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);assert(image&&bits);HGDIOBJ old=SelectObject(dc,image);
    auto render=[&](int id){DRAWITEMSTRUCT item{};item.CtlType=ODT_BUTTON;item.CtlID=static_cast<UINT>(id);item.hwndItem=GetDlgItem(window,id);item.hDC=dc;item.rcItem={0,0,64,64};RECT area{0,0,64,64};FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));assert(view.drawButton(item));GdiFlush();auto* pixels=static_cast<unsigned char*>(bits);return std::vector<unsigned char>(pixels,pixels+64*64*4);};
    for(int id:{gui::Settings,gui::ProfileDelete,gui::Run}){HWND button=GetDlgItem(window,id);auto normal=render(id);SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));auto hot=render(id);assert(hot!=normal);SendMessageW(button,WM_MOUSELEAVE,0,0);assert(render(id)==normal);EnableWindow(button,FALSE);auto disabled=render(id);SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(render(id)==disabled);EnableWindow(button,TRUE);}
    for(bool english:{false,true}){view.setLanguage(english);HWND button=GetDlgItem(window,gui::Scan);auto normal=render(gui::Scan);SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(render(gui::Scan)!=normal);SendMessageW(button,WM_MOUSELEAVE,0,0);assert(render(gui::Scan)==normal);EnableWindow(button,FALSE);auto disabled=render(gui::Scan);SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(render(gui::Scan)==disabled);EnableWindow(button,TRUE);}view.setLanguage(false);
    SelectObject(dc,old);DeleteObject(image);DeleteDC(dc); }
  wchar_t sys[MAX_PATH]{};assert(GetSystemDirectoryW(sys,MAX_PATH));std::wstring iconFile=std::wstring(sys)+L"\\shell32.dll";
  view.setApps({{L"One",true,true,iconFile},{L"Two",false,false,L""}});
  view.setResolution(L"1920 × 1440",L"2560 × 1440 · 200 Hz",false);
  {HWND original=FindWindowExW(window,nullptr,L"STATIC",L"Hauptmonitor · Ursprüngliche Auflösung");HWND game=FindWindowExW(window,nullptr,L"STATIC",L"Gespeicherte CS2-Auflösung");HWND log=FindWindowExW(window,nullptr,L"STATIC",L"Startprotokoll");assert(original&&game&&log);RECT a{},b{},c{};assert(GetWindowRect(original,&a)&&GetWindowRect(game,&b)&&GetWindowRect(log,&c));assert(a.bottom<b.top&&b.bottom<c.top);}
  {UINT dpi=GetDpiForWindow(window);if(!dpi)dpi=96;auto px=[&](int n){return MulDiv(n,dpi,96);};view.layout(px(856),px(1000));HDC dc=CreateCompatibleDC(nullptr);assert(dc);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=px(856);info.bmiHeader.biHeight=-px(1000);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);assert(image&&bits);HGDIOBJ old=SelectObject(dc,image);RECT area{0,0,px(856),px(1000)};HBRUSH bg=CreateSolidBrush(RGB(17,19,22));FillRect(dc,&area,bg);DeleteObject(bg);view.paint(dc);assert(GetPixel(dc,px(400),px(445))==RGB(30,33,38));assert(GetPixel(dc,px(400),px(456))==RGB(17,19,22));assert(GetPixel(dc,px(400),px(468))==RGB(30,33,38));SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);}
  auto selected=view.selectedApps();assert(selected.size()==1 && selected[0]==0);
  assert(!IsWindowEnabled(GetDlgItem(window,gui::AppFirst+1)));
  view.setAppState(0,false,true);assert(view.selectedApps().empty());
  view.setApplyResolution(true);assert(view.applyResolution());view.setApplyResolution(false);assert(!view.applyResolution());
  view.setProfiles({L"First",L"Second"},L"Second");assert(SendDlgItemMessageW(window,gui::Profile,CB_GETCURSEL,0,0)==1);
  view.setLanguage(true);wchar_t text[128]{};GetDlgItemTextW(window,gui::Scan,text,128);assert(std::wstring(text)==L"Detect installed apps");
  {HWND original=FindWindowExW(window,nullptr,L"STATIC",L"Main display · Original resolution");HWND game=FindWindowExW(window,nullptr,L"STATIC",L"Saved CS2 resolution");HWND log=FindWindowExW(window,nullptr,L"STATIC",L"Launch log");assert(original&&game&&log);RECT a{},b{},c{};assert(GetWindowRect(original,&a)&&GetWindowRect(game,&b)&&GetWindowRect(log,&c));assert(a.bottom<b.top&&b.bottom<c.top);}
  HWND tooltip=nullptr;for(HWND h=GetWindow(window,GW_HWNDFIRST);h;h=GetWindow(h,GW_HWNDNEXT)){wchar_t type[64]{};GetClassNameW(h,type,64);if(!wcscmp(type,TOOLTIPS_CLASSW)&&GetWindow(h,GW_OWNER)==window){tooltip=h;break;}}assert(tooltip);
  auto tipFor=[&](HWND control){wchar_t buffer[256]{};TOOLINFOW tool{};tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));tool.uFlags=TTF_IDISHWND;tool.hwnd=window;tool.uId=reinterpret_cast<UINT_PTR>(control);tool.lpszText=buffer;SendMessageW(tooltip,TTM_GETTEXTW,0,reinterpret_cast<LPARAM>(&tool));return std::wstring(buffer);};
  assert(tipFor(GetDlgItem(window,gui::ProfileSave))==L"Save profile");assert(tipFor(GetDlgItem(window,gui::Settings))==L"Settings");
  const int actions[]={gui::ProfileCreate,gui::ProfileDelete,gui::Shortcut,gui::Restore,gui::Run,gui::Diagnostics,gui::Language};const wchar_t* expected[]={L"Create profile",L"Delete profile",L"Create desktop shortcut",L"Restore display",L"Start selected apps",L"Export diagnostics",L"Change language"};for(int i=0;i<7;++i)assert(tipFor(GetDlgItem(window,actions[i]))==expected[i]);
  wchar_t logoText[256]{};TOOLINFOW logoTip{};logoTip.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));logoTip.hwnd=window;logoTip.uId=1;logoTip.lpszText=logoText;SendMessageW(tooltip,TTM_GETTEXTW,0,reinterpret_cast<LPARAM>(&logoTip));assert(std::wstring(logoText)==L"GameCompReady");
  HWND appIcon=nullptr;for(HWND h=GetWindow(window,GW_CHILD);h;h=GetWindow(h,GW_HWNDNEXT)){wchar_t type[64]{};GetClassNameW(h,type,64);if(!wcscmp(type,L"Static")&&(GetWindowLongPtrW(h,GWL_STYLE)&SS_TYPEMASK)==SS_ICON){appIcon=h;break;}}assert(appIcon);assert(tipFor(appIcon)==L"One");
  view.setAppState(0,true,true);view.setAppState(1,true,false);assert(!IsWindowEnabled(GetDlgItem(window,gui::AppFirst+1)));assert(FindWindowExW(window,nullptr,L"STATIC",L"Steam · required by CS2"));
  view.setLanguage(false);assert(tipFor(GetDlgItem(window,gui::ProfileSave))==L"Profil speichern");assert(tipFor(GetDlgItem(window,gui::Settings))==L"Einstellungen");assert(FindWindowExW(window,nullptr,L"STATIC",L"Steam · für CS2 erforderlich"));
  { HWND restore=GetDlgItem(window,gui::Restore); RECT bounds{};assert(GetClientRect(restore,&bounds));HDC dc=GetDC(restore);HFONT font=reinterpret_cast<HFONT>(SendMessageW(restore,WM_GETFONT,0,0));HGDIOBJ old=SelectObject(dc,font);SIZE textSize{};assert(GetTextExtentPoint32W(dc,L"Anzeige zurücksetzen",20,&textSize));SelectObject(dc,old);ReleaseDC(restore,dc);assert(bounds.right-bounds.left>=textSize.cx+MulDiv(38,GetDpiForWindow(window),96)); }
  view.setAppState(1,false,true);assert(FindWindowExW(window,nullptr,L"STATIC",L"Steam"));view.setAppState(0,false,true);view.setAppState(1,true,false);assert(FindWindowExW(window,nullptr,L"STATIC",L"Steam"));view.setLanguage(true);assert(FindWindowExW(window,nullptr,L"STATIC",L"Steam"));
  // Narrow logical viewport: header action wraps below language and above profile.
  const UINT dpi=GetDpiForWindow(window); view.layout(MulDiv(640,dpi,96),MulDiv(700,dpi,96));
  RECT scan{},language{},profile{}; assert(GetWindowRect(GetDlgItem(window,gui::Scan),&scan)); assert(GetWindowRect(GetDlgItem(window,gui::Language),&language)); assert(GetWindowRect(GetDlgItem(window,gui::Profile),&profile));
  assert(scan.top>=language.bottom && scan.bottom<=profile.top);
  for(int width:{400,640}) {
   view.layout(MulDiv(width,dpi,96),MulDiv(700,dpi,96));
   HWND title=FindWindowExW(window,nullptr,L"STATIC",L"GameCompReady");assert(title);
   RECT titleRect{},flagRect{},diagnostic{},restore{};
   assert(GetWindowRect(title,&titleRect)&&GetWindowRect(GetDlgItem(window,gui::Language),&flagRect));
   assert(GetWindowRect(GetDlgItem(window,gui::Diagnostics),&diagnostic)&&GetWindowRect(GetDlgItem(window,gui::Restore),&restore));
   RECT intersection{};assert(!IntersectRect(&intersection,&titleRect,&flagRect));assert(!IntersectRect(&intersection,&diagnostic,&restore));
   RECT name{},create{},save{},del{};assert(GetWindowRect(GetDlgItem(window,gui::ProfileName),&name)&&GetWindowRect(GetDlgItem(window,gui::ProfileCreate),&create)&&GetWindowRect(GetDlgItem(window,gui::ProfileSave),&save)&&GetWindowRect(GetDlgItem(window,gui::ProfileDelete),&del));
   assert(!IntersectRect(&intersection,&name,&create));assert(!IntersectRect(&intersection,&name,&save));assert(!IntersectRect(&intersection,&name,&del));
  }
  view.layout(MulDiv(856,dpi,96),MulDiv(1000,dpi,96));
  view.status(L"Ready");view.setSummary(1,2,3);view.logHeading(L"Preparation");view.log(L"Success",logview::Kind::Success);view.clearLog();
  DestroyWindow(window);
 }
 UnregisterClassW(cls.lpszClassName,instance);return 0;
}
