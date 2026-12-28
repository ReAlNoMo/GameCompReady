#include "Gui.h"
#include <commctrl.h>
#include <cassert>
#include <string>
#include <vector>
static HWND findControl(HWND window,int id){
 if(HWND direct=GetDlgItem(window,id))return direct;
 for(int pane:{gui::AppsPane,gui::DisplayPane,gui::LogPane})
  if(HWND child=GetDlgItem(GetDlgItem(window,pane),id))return child;
 return nullptr;
}
static HWND findLabel(HWND window,const wchar_t* type,const wchar_t* text){
 if(HWND label=FindWindowExW(window,nullptr,type,text))return label;
 for(int pane:{gui::AppsPane,gui::DisplayPane,gui::LogPane})
  if(HWND label=FindWindowExW(GetDlgItem(window,pane),nullptr,type,text))return label;
 return nullptr;
}
static LRESULT sendControl(HWND window,int id,UINT msg,WPARAM wp,LPARAM lp){
 return SendMessageW(findControl(window,id),msg,wp,lp);
}
static void paintView(gui::View& view,HWND window,HDC dc){
 view.paint(dc);
 for(int id:{gui::AppsPane,gui::DisplayPane,gui::LogPane}){
  HWND pane=GetDlgItem(window,id);
  if(!(GetWindowLongPtrW(pane,GWL_STYLE)&WS_VISIBLE))continue;
  RECT bounds{};
  GetWindowRect(pane,&bounds);
  MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&bounds),2);
  const int saved=SaveDC(dc);
  IntersectClipRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom);
  SetViewportOrgEx(dc,bounds.left,bounds.top,nullptr);
  SendMessageW(pane,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);
  RestoreDC(dc,saved);
 }
}
static int resolutionMoves=0;
static LRESULT CALLBACK countResolutionMoves(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){if(m==WM_WINDOWPOSCHANGING)++resolutionMoves;return DefSubclassProc(h,m,w,l);}
struct ControlChanges { int moves=0,texts=0,enableChanges=0,itemHeights=0; };
static LRESULT CALLBACK countControlChanges(HWND h,UINT message,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR ref) {
 auto& changes=*reinterpret_cast<ControlChanges*>(ref);
 if(message==WM_WINDOWPOSCHANGING)++changes.moves;
 if(message==WM_SETTEXT)++changes.texts;
 if(message==WM_ENABLE)++changes.enableChanges;
 if(message==CB_SETITEMHEIGHT)++changes.itemHeights;
 return DefSubclassProc(h,message,w,l);
}
int main() {
 HINSTANCE instance=GetModuleHandleW(nullptr);
 WNDCLASSW cls{}; cls.hInstance=instance;cls.lpfnWndProc=DefWindowProcW;cls.lpszClassName=L"CS2NativeGuiTestWindow";assert(RegisterClassW(&cls));
 HWND window=CreateWindowExW(0,cls.lpszClassName,L"test",WS_OVERLAPPEDWINDOW,0,0,856,1000,nullptr,nullptr,instance,nullptr);assert(window);
 {
  using uiicons::CategoryIcon;
  gui::View view;assert(view.create(window,instance));view.layout(856,1000);
  auto localBounds=[&](HWND child){
   RECT bounds{};
   assert(child&&GetWindowRect(child,&bounds));
   MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&bounds),2);
   return bounds;
  };
  // The game card ends immediately after its final row, with an inset before the outer edge.
  {view.setGameResolutions({{L"CS2",L"Counter-Strike 2",L"1920 × 1440",false,true}});UINT dpi=GetDpiForWindow(window);if(!dpi)dpi=96;auto px=[&](int n){return MulDiv(n,dpi,96);};view.layout(px(856),px(1000));HDC dc=CreateCompatibleDC(nullptr);assert(dc);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=px(856);info.bmiHeader.biHeight=-px(1000);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);assert(image&&bits);HGDIOBJ old=SelectObject(dc,image);paintView(view,window,dc);const auto row=localBounds(findControl(window,gui::ResolutionFirst));const int logTop=localBounds(findControl(window,gui::LogPane)).top;assert(logTop-row.bottom<px(48));assert(GetPixel(dc,localBounds(findControl(window,gui::DisplayPane)).left+px(18),logTop-px(16))==RGB(30,33,38));const int outerEdge=px(856-24)-1;assert(GetPixel(dc,outerEdge,px(145))==RGB(53,58,66));assert(GetPixel(dc,outerEdge,px(340))==RGB(53,58,66));assert(GetPixel(dc,outerEdge,logTop+px(40))==RGB(53,58,66));assert(GetPixel(dc,outerEdge-px(7),logTop+px(40))==RGB(30,33,38));SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);view.setGameResolutions({});}
  view.setDisplayAdapter(L"Test GPU");
  for(bool en:{false,true}){
   view.setLanguage(en);
   HWND heading=findLabel(window,L"STATIC",en?L"Original Settings":L"Originaleinstellungen");
   HWND adapter=findLabel(window,L"STATIC",L"Test GPU");
   assert(heading&&adapter);
   const HWND appsTitle=findLabel(window,L"STATIC",en?L"Apps":L"Programme");
   assert(appsTitle&&SendMessageW(appsTitle,WM_GETFONT,0,0)==SendMessageW(heading,WM_GETFONT,0,0));
   LOGFONTW adapterFont{};
   assert(GetObjectW(reinterpret_cast<HFONT>(SendMessageW(adapter,WM_GETFONT,0,0)),
                     sizeof(adapterFont),&adapterFont)==sizeof(adapterFont));
   assert(adapterFont.lfWeight==FW_BOLD);

   RECT section{},gpu{};
   assert(GetWindowRect(heading,&section)&&GetWindowRect(adapter,&gpu));
   assert(section.bottom<=gpu.top);
  }
  // Profile label is translated and highlighted; combo matches the profile name field height.
  for(bool en:{false,true}){view.setLanguage(en);HWND label=findLabel(window,L"STATIC",en?L"Profile:":L"Profil:");assert(label);HDC dc=GetDC(label);view.controlColor(dc,label);assert(GetTextColor(dc)==RGB(255,159,69));ReleaseDC(label,dc);}
  {RECT combo{},edit{};assert(GetWindowRect(findControl(window,gui::Profile),&combo));assert(GetWindowRect(findControl(window,gui::ProfileName),&edit));assert(combo.bottom-combo.top==edit.bottom-edit.top);}
  // The profile controls track hover and clear it on leave and disable.
  for(int id:{gui::Profile,gui::ProfileName}){HWND control=findControl(window,id);SendMessageW(control,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(hover::actionHot(control));SendMessageW(control,WM_MOUSELEAVE,0,0);assert(!hover::actionHot(control));EnableWindow(control,FALSE);SendMessageW(control,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(!hover::actionHot(control));EnableWindow(control,TRUE);}
  // No installed games: no obsolete CS2 checkbox is shown.
  assert(!(GetWindowLongPtrW(findControl(window,gui::ApplyResolution),GWL_STYLE)&WS_VISIBLE));
  // Verify actual owner-drawn pixels change on hover and return on leave; disabled stays unchanged.
  { HDC dc=CreateCompatibleDC(nullptr);assert(dc);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=64;info.bmiHeader.biHeight=-64;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);assert(image&&bits);HGDIOBJ old=SelectObject(dc,image);
    auto render=[&](int id,UINT state=0){DRAWITEMSTRUCT item{};item.itemState=state;item.CtlType=ODT_BUTTON;item.CtlID=static_cast<UINT>(id);item.hwndItem=findControl(window,id);item.hDC=dc;item.rcItem={0,0,64,64};RECT area{0,0,64,64};FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));assert(view.drawButton(item));GdiFlush();auto* pixels=static_cast<unsigned char*>(bits);return std::vector<unsigned char>(pixels,pixels+64*64*4);};
    for(int id:{gui::Settings,gui::ProfileCreate,gui::ProfileSave,gui::ProfileDelete,gui::Shortcut,gui::Restore,gui::Diagnostics,gui::Run}){HWND button=findControl(window,id);auto normal=render(id);SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));auto hot=render(id);assert(hot!=normal);SendMessageW(button,WM_MOUSELEAVE,0,0);assert(render(id)==normal);EnableWindow(button,FALSE);auto disabled=render(id);SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));assert(render(id)==disabled);EnableWindow(button,TRUE);}
    view.setLaunchInProgress(true);
    HWND cancel=findControl(window,gui::CancelLaunch);
    render(gui::CancelLaunch);
    assert(GetPixel(dc,54,51)==RGB(153,67,76));
    SendMessageW(cancel,WM_MOUSEMOVE,0,MAKELPARAM(4,4));
    render(gui::CancelLaunch);
    assert(GetPixel(dc,54,51)==RGB(176,82,91));
    SendMessageW(cancel,WM_MOUSELEAVE,0,0);
    render(gui::CancelLaunch);
    assert(GetPixel(dc,54,51)==RGB(153,67,76));
    view.setLaunchInProgress(false);
    SendMessageW(window,WM_CHANGEUISTATE,MAKEWPARAM(UIS_CLEAR,UISF_HIDEFOCUS),0);
    for(int id:{gui::Scan,gui::Language,gui::MissingToggle,gui::Restore,gui::Run,gui::Settings}){
     const auto plain=render(id);
     assert(render(id,ODS_FOCUS|ODS_NOFOCUSRECT)==plain);
     assert(render(id,ODS_FOCUS)!=plain);
     const int bottom=64-MulDiv(3,GetDpiForWindow(window),96)-1;
     for(int x=29;x<=35;++x)assert(GetPixel(dc,x,bottom)==RGB(235,237,240));
    }
    const auto collapsed=render(gui::MissingToggle);
    view.toggleMissing();
    assert(render(gui::MissingToggle)!=collapsed);
    view.toggleMissing();
    assert(render(gui::MissingToggle)==collapsed);
    auto hasOrangeScanArrow=[](const std::vector<unsigned char>& pixels){
     for(size_t y=12;y<52;++y)for(size_t x=3;x<34;++x){
      const size_t pixel=(y*64+x)*4;
      if(pixels[pixel+2]>195 && pixels[pixel+1]>100 && pixels[pixel+1]<185 && pixels[pixel]<100)return true;
     }
     return false;
    };
    for(bool english:{false,true}){
     view.setLanguage(english);
     HWND button=findControl(window,gui::Scan);
     const auto normal=render(gui::Scan);
     assert(hasOrangeScanArrow(normal));
     SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));
     assert(render(gui::Scan)!=normal);
     SendMessageW(button,WM_MOUSELEAVE,0,0);
     assert(render(gui::Scan)==normal);
     EnableWindow(button,FALSE);
     const auto disabled=render(gui::Scan);
     assert(!hasOrangeScanArrow(disabled));
     SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(4,4));
     assert(render(gui::Scan)==disabled);
     EnableWindow(button,TRUE);
    }
    view.setLanguage(false);
    const int flagTop=(64-MulDiv(15,GetDpiForWindow(window),96))/2;
    const auto flags=render(gui::Language);
    assert(GetPixel(dc,15,flagTop)==RGB(156,163,173));
    assert(GetPixel(dc,49,flagTop)==RGB(156,163,173));
    HWND language=findControl(window,gui::Language);
    EnableWindow(language,FALSE);
    assert(render(gui::Language)!=flags);
    assert(GetPixel(dc,15,flagTop)==RGB(92,99,108));
    assert(GetPixel(dc,49,flagTop)==RGB(92,99,108));
    EnableWindow(language,TRUE);
    SelectObject(dc,old);DeleteObject(image);DeleteDC(dc); }
  view.setApps({{L"One",true,true,CategoryIcon::Game},{L"Two",false,false,CategoryIcon::Platform}});
  // Switching selections with the same installed apps retains controls and updates selections.
  {HWND first=findControl(window,gui::AppFirst),second=findControl(window,gui::AppFirst+1);assert(first&&second);
   view.setApps({{L"One",true,false,CategoryIcon::Game},{L"Two",true,true,CategoryIcon::Platform}});
   assert(findControl(window,gui::AppFirst)==first && findControl(window,gui::AppFirst+1)==second);
   assert(SendMessageW(first,BM_GETCHECK,0,0)==BST_UNCHECKED && SendMessageW(second,BM_GETCHECK,0,0)==BST_CHECKED && IsWindowEnabled(second));
   view.setApps({{L"One",true,true,CategoryIcon::Game},{L"Two",false,false,CategoryIcon::Platform}});assert(findControl(window,gui::AppFirst)==first&&!IsWindowEnabled(second));}
  view.setResolution(L"1920 × 1440",L"2560 × 1440 · 200 Hz",false);
  {HWND original=findLabel(window,L"STATIC",L"Hauptmonitor · Ursprüngliche Auflösung");HWND game=findLabel(window,L"STATIC",L"Benutzerdefinierte Spielauflösung");HWND log=findLabel(window,L"STATIC",L"Startprotokoll");assert(original&&game&&log);RECT a{},b{},c{};assert(GetWindowRect(original,&a)&&GetWindowRect(game,&b)&&GetWindowRect(log,&c));assert(a.bottom<b.top&&b.bottom<c.top);}
  {UINT dpi=GetDpiForWindow(window);if(!dpi)dpi=96;auto px=[&](int n){return MulDiv(n,dpi,96);};view.layout(px(856),px(1000));HDC dc=CreateCompatibleDC(nullptr);assert(dc);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=px(856);info.bmiHeader.biHeight=-px(1000);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);assert(image&&bits);HGDIOBJ old=SelectObject(dc,image);RECT area{0,0,px(856),px(1000)};HBRUSH bg=CreateSolidBrush(RGB(17,19,22));FillRect(dc,&area,bg);DeleteObject(bg);paintView(view,window,dc);const int logTop=localBounds(findControl(window,gui::LogPane)).top;assert(GetPixel(dc,localBounds(findControl(window,gui::DisplayPane)).left+px(18),logTop-px(18))==RGB(30,33,38));assert(GetPixel(dc,localBounds(findControl(window,gui::DisplayPane)).left+px(18),logTop-px(6))==RGB(17,19,22));assert(GetPixel(dc,localBounds(findControl(window,gui::DisplayPane)).left+px(18),logTop+px(7))==RGB(30,33,38));SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);}
  auto selected=view.selectedApps();assert(selected.size()==1 && selected[0]==0);
  assert(!IsWindowEnabled(findControl(window,gui::AppFirst+1)));
  view.setAppState(0,false,true);assert(view.selectedApps().empty());
  view.setApplyResolution(true);assert(view.applyResolution());view.setApplyResolution(false);assert(!view.applyResolution());
  view.setProfiles({L"First",L"Second"},L"Second");assert(sendControl(window,gui::Profile,CB_GETCURSEL,0,0)==1);
  HWND picker=findControl(window,gui::Profile);
  assert(SendMessageW(picker,CB_SETITEMDATA,0,42)!=CB_ERR);
  view.setProfiles({L"First",L"Second"},L"First");
  assert(SendMessageW(picker,CB_GETCURSEL,0,0)==0&&SendMessageW(picker,CB_GETITEMDATA,0,0)==42);
  {
   HWND unchanged=findLabel(window,L"STATIC",L"One");
   HWND scan=findControl(window,gui::Scan);
   assert(unchanged&&scan);
   ControlChanges unchangedChanges{},profileChanges{},scanChanges{};
   assert(SetWindowSubclass(unchanged,countControlChanges,773,reinterpret_cast<DWORD_PTR>(&unchangedChanges)));
   assert(SetWindowSubclass(picker,countControlChanges,773,reinterpret_cast<DWORD_PTR>(&profileChanges)));
   assert(SetWindowSubclass(scan,countControlChanges,773,reinterpret_cast<DWORD_PTR>(&scanChanges)));
   for(bool english:{false,true,false,true}){
    view.setLanguage(english);
    view.setLanguage(english);
   }
   assert(unchangedChanges.texts==0&&unchangedChanges.moves==0);
   assert(profileChanges.moves==0&&profileChanges.itemHeights==0);
   assert(scanChanges.texts==3&&scanChanges.moves==0);
   RemoveWindowSubclass(unchanged,countControlChanges,773);
   RemoveWindowSubclass(picker,countControlChanges,773);
   RemoveWindowSubclass(scan,countControlChanges,773);
  }
  wchar_t text[128]{};GetDlgItemTextW(window,gui::Scan,text,128);assert(std::wstring(text)==L"Detect installed apps");
  {HWND original=findLabel(window,L"STATIC",L"Main Display · Original Resolution");HWND game=findLabel(window,L"STATIC",L"Game Custom Resolution");HWND log=findLabel(window,L"STATIC",L"Launch Log");assert(original&&game&&log);RECT a{},b{},c{};assert(GetWindowRect(original,&a)&&GetWindowRect(game,&b)&&GetWindowRect(log,&c));assert(a.bottom<b.top&&b.bottom<c.top);}
  HWND tooltip=nullptr;for(HWND h=GetWindow(window,GW_HWNDFIRST);h;h=GetWindow(h,GW_HWNDNEXT)){wchar_t type[64]{};GetClassNameW(h,type,64);if(!wcscmp(type,TOOLTIPS_CLASSW)&&GetWindow(h,GW_OWNER)==window){tooltip=h;break;}}assert(tooltip);
  auto tipFor=[&](HWND control){wchar_t buffer[256]{};TOOLINFOW tool{};tool.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));tool.uFlags=TTF_IDISHWND;tool.hwnd=GetParent(control);tool.uId=reinterpret_cast<UINT_PTR>(control);tool.lpszText=buffer;SendMessageW(tooltip,TTM_GETTEXTW,0,reinterpret_cast<LPARAM>(&tool));return std::wstring(buffer);};
  assert(tipFor(findControl(window,gui::MissingToggle))==L"Not found; it may still be installed");
  assert(tipFor(findControl(window,gui::ProfileSave))==L"Save profile");assert(tipFor(findControl(window,gui::Settings))==L"Settings");
  const int actions[]={gui::ProfileCreate,gui::ProfileDelete,gui::Shortcut,gui::Restore,gui::Run,gui::Diagnostics,gui::Language};const wchar_t* expected[]={L"Create profile",L"Delete profile",L"Create desktop shortcut",L"Restore display, colors and audio",L"Start selected apps",L"Info / Supported apps",L"Change language"};for(int i=0;i<7;++i)assert(tipFor(findControl(window,actions[i]))==expected[i]);
  wchar_t logoText[256]{};TOOLINFOW logoTip{};logoTip.cbSize=static_cast<UINT>(sizeof(TOOLINFOW)-sizeof(void*));logoTip.hwnd=window;logoTip.uId=1;logoTip.lpszText=logoText;SendMessageW(tooltip,TTM_GETTEXTW,0,reinterpret_cast<LPARAM>(&logoTip));assert(std::wstring(logoText)==L"GameCompReady");
  HWND appIcon=findControl(window,gui::AppIconFirst);assert(appIcon);assert((GetWindowLongPtrW(appIcon,GWL_STYLE)&SS_TYPEMASK)==SS_OWNERDRAW);assert(tipFor(appIcon)==L"One");
  view.setAppState(0,true,true);view.setAppState(1,true,false);assert(!IsWindowEnabled(findControl(window,gui::AppFirst+1)));assert(findLabel(window,L"STATIC",L"Two"));
  view.setLanguage(false);assert(tipFor(findControl(window,gui::MissingToggle))==L"Nicht gefunden; kann installiert sein");assert(tipFor(findControl(window,gui::ProfileSave))==L"Profil speichern");assert(tipFor(findControl(window,gui::Settings))==L"Einstellungen");assert(findLabel(window,L"STATIC",L"Two"));
  { HWND restore=findControl(window,gui::Restore); RECT bounds{};assert(GetClientRect(restore,&bounds));HDC dc=GetDC(restore);HFONT font=reinterpret_cast<HFONT>(SendMessageW(restore,WM_GETFONT,0,0));HGDIOBJ old=SelectObject(dc,font);SIZE textSize{};const std::wstring caption=L"Originaleinstellungen wiederherstellen";assert(GetTextExtentPoint32W(dc,caption.c_str(),static_cast<int>(caption.size()),&textSize));SelectObject(dc,old);ReleaseDC(restore,dc);assert(bounds.right-bounds.left>=textSize.cx+MulDiv(38,GetDpiForWindow(window),96)); }
  {
   HWND cancel=findControl(window,gui::CancelLaunch);
   HWND restore=findControl(window,gui::Restore);
   HWND run=findControl(window,gui::Run);
   assert(cancel&&!(GetWindowLongPtrW(cancel,GWL_STYLE)&WS_VISIBLE));
   view.setLaunchInProgress(true);
   assert(GetWindowLongPtrW(cancel,GWL_STYLE)&WS_VISIBLE);
   assert(!(GetWindowLongPtrW(run,GWL_STYLE)&WS_VISIBLE));
   assert(!(GetWindowLongPtrW(restore,GWL_STYLE)&WS_VISIBLE));
   view.setLaunchInProgress(false);
   assert(!(GetWindowLongPtrW(cancel,GWL_STYLE)&WS_VISIBLE));
   assert(GetWindowLongPtrW(restore,GWL_STYLE)&WS_VISIBLE);
  }
  view.setAppState(1,false,true);assert(findLabel(window,L"STATIC",L"Two"));view.setAppState(0,false,true);view.setAppState(1,true,false);assert(findLabel(window,L"STATIC",L"Two"));view.setLanguage(true);assert(findLabel(window,L"STATIC",L"Two"));
  // Narrow logical viewport: header action wraps below language and above profile.
  const UINT dpi=GetDpiForWindow(window); view.layout(MulDiv(640,dpi,96),MulDiv(700,dpi,96));
  RECT scan{},language{},profile{}; assert(GetWindowRect(findControl(window,gui::Scan),&scan)); assert(GetWindowRect(findControl(window,gui::Language),&language)); assert(GetWindowRect(findControl(window,gui::Profile),&profile));
  assert(scan.top>=language.bottom && scan.bottom<=profile.top);
  for(int width:{400,640}) {
   view.layout(MulDiv(width,dpi,96),MulDiv(700,dpi,96));
   HWND title=findLabel(window,L"STATIC",L"GameCompReady");assert(title);
   RECT titleRect{},flagRect{},diagnostic{},restore{};
   assert(GetWindowRect(title,&titleRect)&&GetWindowRect(findControl(window,gui::Language),&flagRect));
   assert(GetWindowRect(findControl(window,gui::Diagnostics),&diagnostic)&&GetWindowRect(findControl(window,gui::Restore),&restore));
   RECT intersection{};assert(!IntersectRect(&intersection,&titleRect,&flagRect));assert(!IntersectRect(&intersection,&diagnostic,&restore));
   RECT name{},create{},save{},del{};assert(GetWindowRect(findControl(window,gui::ProfileName),&name)&&GetWindowRect(findControl(window,gui::ProfileCreate),&create)&&GetWindowRect(findControl(window,gui::ProfileSave),&save)&&GetWindowRect(findControl(window,gui::ProfileDelete),&del));
   assert(!IntersectRect(&intersection,&name,&create));assert(!IntersectRect(&intersection,&name,&save));assert(!IntersectRect(&intersection,&name,&del));
   HWND original=findLabel(window,L"STATIC",L"Main Display · Original Resolution");
   HWND toggle=findControl(window,gui::MissingToggle);
   RECT originalRect{},toggleRect{};
   assert(GetWindowRect(original,&originalRect)&&GetWindowRect(toggle,&toggleRect));
   RECT appsBounds{},displayBounds{};
   assert(GetWindowRect(findControl(window,gui::AppsPane),&appsBounds));
   assert(GetWindowRect(findControl(window,gui::DisplayPane),&displayBounds));
   assert(appsBounds.bottom<displayBounds.top&&originalRect.right<=displayBounds.right);
  }
  view.layout(MulDiv(856,dpi,96),MulDiv(1000,dpi,96));
  view.setApps({{L"Counter-Strike 2",true,true,CategoryIcon::Game,L"Steam",true,true,gui::AppGroup::Games},
                {L"Steam",true,true,CategoryIcon::Platform}});view.setLanguage(true);
  {const HWND games=findLabel(window,L"STATIC",L"Games"),platforms=findLabel(window,L"STATIC",L"Platforms");
   assert(games&&platforms);
   const auto gameRow=localBounds(findControl(window,gui::AppFirst));
   const auto platformRow=localBounds(findControl(window,gui::AppFirst+1));
   const UINT dpi=GetDpiForWindow(window);
   const auto px=[&](int size){return MulDiv(size,dpi?dpi:96,96);};
   assert(gameRow.top-localBounds(games).bottom>=px(8));
   assert(localBounds(platforms).top-gameRow.bottom>=px(14));
   assert(platformRow.top-localBounds(platforms).bottom>=px(8));
  }
  assert(findLabel(window,L"STATIC",L"Counter-Strike 2 - Steam required"));assert(findLabel(window,L"STATIC",L"Steam"));
  view.setAppState(1,true,false);assert(findLabel(window,L"STATIC",L"Steam"));view.setLanguage(false);
  assert(findLabel(window,L"STATIC",L"Counter-Strike 2 - Steam erforderlich"));assert(findLabel(window,L"STATIC",L"Steam"));
  {std::vector<gui::App> many;for(int i=0;i<20;++i)many.push_back({L"App "+std::to_wstring(i),i!=12,i==0,CategoryIcon::DesktopTool});view.setApps(many);assert(findControl(window,gui::AppIconFirst+12));HWND first=findControl(window,gui::AppFirst),missing=findControl(window,gui::AppFirst+12);assert(first&&missing);assert(!(GetWindowLongPtrW(missing,GWL_STYLE)&WS_VISIBLE));HWND stable=findControl(window,gui::Scan);assert(SetWindowSubclass(stable,countResolutionMoves,772,0));resolutionMoves=0;view.toggleMissing();assert(resolutionMoves==0);RemoveWindowSubclass(stable,countResolutionMoves,772);assert(GetWindowLongPtrW(missing,GWL_STYLE)&WS_VISIBLE);assert(findControl(window,gui::AppFirst)==first);assert(SendMessageW(first,BM_GETCHECK,0,0)==BST_CHECKED);assert(!(GetWindowLongPtrW(window,GWL_STYLE)&WS_VSCROLL));
  auto appsPane=findControl(window,gui::AppsPane);
  auto displayPane=findControl(window,gui::DisplayPane);
  RECT before{},after{},rightBefore{},rightAfter{},footerBefore{},footerAfter{},appsBounds{},missingBounds{};
  assert(GetWindowRect(first,&before)&&GetWindowRect(displayPane,&rightBefore));
  assert(GetWindowRect(findControl(window,gui::Run),&footerBefore));
  SendMessageW(appsPane,WM_VSCROLL,SB_BOTTOM,0);
  assert(GetWindowRect(first,&after)&&after.top<before.top);
  assert(GetWindowRect(displayPane,&rightAfter)&&EqualRect(&rightBefore,&rightAfter));
  assert(GetWindowRect(findControl(window,gui::Run),&footerAfter)&&EqualRect(&footerBefore,&footerAfter));
  assert(GetWindowRect(appsPane,&appsBounds)&&GetWindowRect(missing,&missingBounds)&&missingBounds.bottom<=appsBounds.bottom);
  SendMessageW(appsPane,WM_VSCROLL,SB_TOP,0);view.toggleMissing();assert(!(GetWindowLongPtrW(missing,GWL_STYLE)&WS_VISIBLE));}
  {view.setApps({{L"Missing game",false,false,CategoryIcon::Game,L"",true}});
   HWND icon=findControl(window,gui::AppIconFirst);
   assert(icon && !(GetWindowLongPtrW(icon,GWL_STYLE)&WS_VISIBLE));
   view.toggleMissing();
   assert(GetWindowLongPtrW(icon,GWL_STYLE)&WS_VISIBLE);
   view.toggleMissing();
  }
  {std::vector<gui::App> entries={{L"Game",true,true,CategoryIcon::Platform,L"Ubisoft Connect",false},{L"Steam",true,false,CategoryIcon::Platform}};view.setApps(entries);view.setLanguage(true);HWND game=findControl(window,gui::AppFirst);assert(!IsWindowEnabled(game));assert(SendMessageW(game,BM_GETCHECK,0,0)==BST_UNCHECKED);assert(findLabel(window,L"STATIC",L"Game - Launch not supported"));assert(GetWindowLongPtrW(game,GWL_STYLE)&WS_VISIBLE);view.setLanguage(false);assert(findLabel(window,L"STATIC",L"Game - Start nicht unterstützt"));entries[0].startable=true;view.setApps(entries);assert(findControl(window,gui::AppFirst)==game);assert(IsWindowEnabled(game));assert(SendMessageW(game,BM_GETCHECK,0,0)==BST_CHECKED);assert(findLabel(window,L"STATIC",L"Game - Ubisoft Connect erforderlich"));entries[0].startable=false;view.setApps(entries);assert(!IsWindowEnabled(game));assert(SendMessageW(game,BM_GETCHECK,0,0)==BST_UNCHECKED);}
  {view.setApps({{L"Rainbow Six Siege X",true,false,CategoryIcon::Platform,L"Ubisoft Connect"},{L"Steam",true,false,CategoryIcon::Platform}});for(bool en:{false,true}){view.setLanguage(en);const wchar_t* text=en?L"Rainbow Six Siege X - Ubisoft Connect required":L"Rainbow Six Siege X - Ubisoft Connect erforderlich";HWND label=findLabel(window,L"STATIC",text);assert(label);RECT bounds{},button{};assert(GetClientRect(label,&bounds));assert(GetWindowRect(label,&bounds));assert(GetWindowRect(findControl(window,gui::AppFirst+1),&button));assert(bounds.bottom<=button.top);assert(GetClientRect(label,&bounds));HDC dc=GetDC(label);HFONT f=reinterpret_cast<HFONT>(SendMessageW(label,WM_GETFONT,0,0));HGDIOBJ old=SelectObject(dc,f);RECT measure=bounds;DrawTextW(dc,text,-1,&measure,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);SelectObject(dc,old);ReleaseDC(label,dc);assert(measure.bottom-measure.top<=bounds.bottom-bounds.top);for(int target:{96,120,144,192}){UINT actual=GetDpiForWindow(window);if(!actual)actual=96;HDC probe=GetDC(label);HFONT scaled=CreateFontW(-MulDiv(14,target,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");HGDIOBJ prev=SelectObject(probe,scaled);RECT scaledRect{0,0,MulDiv(bounds.right,target,static_cast<int>(actual)),MulDiv(bounds.bottom,target,static_cast<int>(actual))};RECT scaledMeasure=scaledRect;DrawTextW(probe,text,-1,&scaledMeasure,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);SelectObject(probe,prev);DeleteObject(scaled);ReleaseDC(label,probe);assert(scaledMeasure.bottom<=scaledRect.bottom);}wchar_t info[64]{};GetDlgItemTextW(window,gui::Diagnostics,info,64);assert(std::wstring(info)==(en?L"Information":L"Informationen"));}}
  {view.setApps({{L"Rainbow Six Siege X",true,false,CategoryIcon::Platform,L"Ubisoft Connect"},{L"Another Long Game Title",true,false,CategoryIcon::Platform,L"Very Long Launcher Name"},{L"Steam",true,false,CategoryIcon::Platform}});for(bool en:{false,true}){view.setLanguage(en);const wchar_t* a=en?L"Rainbow Six Siege X - Ubisoft Connect required":L"Rainbow Six Siege X - Ubisoft Connect erforderlich";const wchar_t* b=en?L"Another Long Game Title - Very Long Launcher Name required":L"Another Long Game Title - Very Long Launcher Name erforderlich";HWND l1=findLabel(window,L"STATIC",a),l2=findLabel(window,L"STATIC",b);assert(l1&&l2);RECT r1{},r2{};assert(GetWindowRect(l1,&r1)&&GetWindowRect(l2,&r2));assert(r2.bottom<=r1.top);for(HWND label:{l1,l2}){RECT bounds{};GetClientRect(label,&bounds);wchar_t text[512]{};GetWindowTextW(label,text,512);HDC dc=GetDC(label);HFONT f=reinterpret_cast<HFONT>(SendMessageW(label,WM_GETFONT,0,0));HGDIOBJ prev=SelectObject(dc,f);RECT m=bounds;DrawTextW(dc,text,-1,&m,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);SelectObject(dc,prev);ReleaseDC(label,dc);assert(m.bottom<=bounds.bottom);}}}
  view.setGameResolutions({
   {L"supported",L"Supported game",L"1920 × 1440",true,true},
   {L"unsupported",L"Unsupported game (not supported)",L"12345 × 6789",true,false}
  });
  assert(findLabel(window,L"STATIC",L"Unsupported game (not supported) | 12345 × 6789"));
  assert(IsWindowEnabled(findControl(window,gui::ResolutionFirst)));
  assert(!IsWindowEnabled(findControl(window,gui::ResolutionFirst+1)));
  assert(sendControl(window,gui::ResolutionFirst+1,BM_GETCHECK,0,0)==BST_UNCHECKED);
  assert(view.selectedGameResolutions()==std::vector<std::wstring>{L"supported"});
  {std::vector<gui::ResolutionRow> modes;for(int i=0;i<8;++i)modes.push_back({L"id"+std::to_wstring(i),L"Game "+std::to_wstring(i),i==0?L"1920 x 1440":L"Not detected",i<2,i==0});view.setGameResolutions(modes);assert(IsWindowEnabled(findControl(window,gui::ResolutionFirst)));assert(!IsWindowEnabled(findControl(window,gui::ResolutionFirst+1)));assert(sendControl(window,gui::ResolutionFirst+1,BM_GETCHECK,0,0)==BST_UNCHECKED);auto chosen=view.selectedGameResolutions();assert(chosen.size()==1&&chosen[0]==L"id0");HWND first=findControl(window,gui::ResolutionFirst);assert(SetWindowSubclass(first,countResolutionMoves,771,0));resolutionMoves=0;modes[0].checked=false;view.setGameResolutions(modes);assert(resolutionMoves==0);assert(findControl(window,gui::ResolutionFirst)==first&&view.selectedGameResolutions().empty());RemoveWindowSubclass(first,countResolutionMoves,771);HWND last=findLabel(window,L"STATIC",L"Game 7 | Not detected");HWND log=findLabel(window,L"STATIC",L"Launch Log");if(!log)log=findLabel(window,L"STATIC",L"Startprotokoll");assert(last&&log);HWND pane=findControl(window,gui::DisplayPane);SendMessageW(pane,WM_VSCROLL,SB_BOTTOM,0);RECT a{},b{},panel{};assert(GetWindowRect(last,&a)&&GetWindowRect(log,&b)&&GetWindowRect(pane,&panel)&&a.bottom<=panel.bottom&&panel.bottom<b.top);SendMessageW(pane,WM_VSCROLL,SB_TOP,0);assert(!(GetWindowLongPtrW(window,GWL_STYLE)&WS_VSCROLL));}
  {
   const std::vector<gameaudio::Endpoint> endpoints{{L"speakers",L"Speakers"},{L"headphones",L"Headphones"}};
   view.setAudioOutputs(endpoints,L"speakers",{L"Headphones",gameaudio::OutputSource::Current});
   assert(findLabel(window,L"STATIC",L"Game Custom Audio"));
   const HWND originalAudio=findLabel(window,L"STATIC",L"Headphones");
   const HWND originalSettings=findLabel(window,L"STATIC",L"Original Settings");
   assert(originalAudio&&GetParent(originalAudio)==findControl(window,gui::DisplayPane));
   assert(originalSettings&&SendMessageW(originalSettings,WM_GETFONT,0,0)==SendMessageW(originalAudio,WM_GETFONT,0,0));
   HWND speakers=findControl(window,gui::AudioFirst+1);
   HWND headphones=findControl(window,gui::AudioFirst+2);
   HWND toggle=findLabel(window,L"BUTTON",L"Choose audio output for gaming:");
   assert(toggle&&toggle==findControl(window,gui::AudioExpand));
   assert(view.selectedAudioOutput()==L"speakers"&&view.isAudioControl(headphones));
   assert(!(GetWindowLongPtrW(headphones,GWL_STYLE)&WS_VISIBLE));
   assert(view.toggleAudioOutputs(toggle));
   assert(GetWindowLongPtrW(headphones,GWL_STYLE)&WS_VISIBLE);
   SendMessageW(headphones,BM_CLICK,0,0);
   assert(view.selectAudioControl(headphones));
   assert(view.toggleAudioOutputs(toggle));
   assert(!(GetWindowLongPtrW(headphones,GWL_STYLE)&WS_VISIBLE));
   assert(findLabel(window,L"BUTTON",L"Choose audio output for gaming:")==toggle);
   assert(view.toggleAudioOutputs(toggle));
   assert(SendMessageW(speakers,BM_GETCHECK,0,0)==BST_UNCHECKED);
   assert(view.selectedAudioOutput()==L"headphones");
   view.setLanguage(false);
   assert(findLabel(window,L"BUTTON",L"Audioausgang fürs Spielen wählen:")==toggle);
   view.setLanguage(true);
   assert(findLabel(window,L"STATIC",L"Headphones")==originalAudio);
   view.setAudioOutputs(endpoints,L"disconnected",{L"Original desktop speakers",gameaudio::OutputSource::Saved});
   assert(findLabel(window,L"STATIC",L"Original desktop speakers")==originalAudio);
   HWND disconnected=findControl(window,gui::AudioFirst+3);
   assert(disconnected&&!IsWindowEnabled(disconnected)&&view.selectedAudioOutput()==L"disconnected");
   view.setAudioOutputs(endpoints,L"disconnected",{L"Original desktop speakers",gameaudio::OutputSource::Saved});
   assert(findControl(window,gui::AudioFirst+3)==disconnected);
   HWND keepDefault=findControl(window,gui::AudioFirst);
   assert(GetWindowLongPtrW(keepDefault,GWL_STYLE)&WS_TABSTOP);
   SendMessageW(keepDefault,BM_CLICK,0,0);
   assert(view.selectAudioControl(keepDefault));
   assert(view.selectedAudioOutput().empty());
   assert(view.toggleAudioOutputs(toggle));
  }
  {
   HWND display=findControl(window,gui::DisplayPane);
   HWND log=findControl(window,gui::LaunchLog);
   HWND scrollbar=reinterpret_cast<HWND>(GetPropW(log,L"CS2DarkLogScroll"));
   assert(display&&log&&scrollbar);
   std::vector<gui::ResolutionRow> rows;
   std::vector<gameaudio::Endpoint> endpoints;
   for(int i=0;i<16;++i){
    const auto id=std::to_wstring(i);
    rows.push_back({id,L"Game "+id,L"1920 x 1440",false,true});
    endpoints.push_back({id,L"Output "+id});
   }
   view.setGameResolutions(rows);
   view.setAudioOutputs(endpoints,L"",{L"A long original desktop output name that must wrap above the audio choices",gameaudio::OutputSource::Current});
   assert(view.toggleAudioOutputs(findControl(window,gui::AudioExpand)));
   const HWND resolution=findControl(window,gui::ResolutionFirst),output=findControl(window,gui::AudioFirst);
   const HWND lastOutput=findControl(window,gui::AudioFirst+16);
   const RECT initialLog=localBounds(log);
   assert(GetParent(output)==display&&GetParent(lastOutput)==display);
   const RECT resolutionTop=localBounds(resolution),outputTop=localBounds(output);
   assert(resolutionTop.bottom<outputTop.top);
   SendMessageW(display,WM_VSCROLL,SB_BOTTOM,0);
   assert(localBounds(resolution).top<resolutionTop.top&&localBounds(output).top<outputTop.top);
   assert(localBounds(lastOutput).bottom<=localBounds(display).bottom);
   const auto finalLog=localBounds(log);
   assert(EqualRect(&initialLog,&finalLog));
   assert(!(GetWindowLongPtrW(scrollbar,GWL_STYLE)&WS_VISIBLE));
   for(int i=0;i<80;++i)view.log(L"Independent log text");
   assert(GetWindowLongPtrW(scrollbar,GWL_STYLE)&WS_VISIBLE);
   view.clearLog();
   assert(!(GetWindowLongPtrW(scrollbar,GWL_STYLE)&WS_VISIBLE));
   assert(view.toggleAudioOutputs(findControl(window,gui::AudioExpand)));
   view.setAudioOutputs({},L"",{});
   view.setGameResolutions({});
  }
  {std::vector<gui::App> sortApps(13);for(size_t i=0;i<sortApps.size();++i)sortApps[i]={L"item "+std::to_wstring(i),true,false,CategoryIcon::Platform};sortApps[0].name=L"zulu";sortApps[0].selected=true;sortApps[1].name=L"Alpha";sortApps[11]={L"Zebra missing",false,false,CategoryIcon::Platform};sortApps[12]={L"apple missing",false,false,CategoryIcon::Platform};view.setApps(sortApps);HWND z=findControl(window,gui::AppFirst),a=findControl(window,gui::AppFirst+1);RECT zr{},ar{};assert(GetWindowRect(z,&zr)&&GetWindowRect(a,&ar));assert(ar.top<zr.top);assert(SendMessageW(z,BM_GETCHECK,0,0)==BST_CHECKED);assert(SendMessageW(a,BM_GETCHECK,0,0)==BST_UNCHECKED);view.toggleMissing();HWND zm=findControl(window,gui::AppFirst+11),am=findControl(window,gui::AppFirst+12);assert(GetWindowRect(zm,&zr)&&GetWindowRect(am,&ar));assert(ar.top<zr.top);view.toggleMissing();assert(findControl(window,gui::AppFirst)==z&&SendMessageW(z,BM_GETCHECK,0,0)==BST_CHECKED);}
  {
   amdgamecolors::Limits limits{{{4000,10000,100},{-100,100,1},{-30,30,1},{0,200,1},{0,200,1}}};
   const amdgamecolors::Values values{{6500,0,0,100,100}};
   view.setLanguage(true);
   view.setGameColors({{L"CS2",L"Counter-Strike 2",true,true,values},
                       {L"Apex",L"Apex Legends",true,false,values}},limits);
   HWND check=findControl(window,gui::ColorCheckFirst);
   HWND unavailable=findControl(window,gui::ColorCheckFirst+1);
   HWND expand=findControl(window,gui::ColorExpandFirst);
   HWND edit=findControl(window,gui::ColorEditFirst+4);
   HWND slider=findControl(window,gui::ColorSliderFirst+4);
   assert(check&&unavailable&&expand&&edit&&slider);
   const auto beforeDirty=localBounds(findControl(window,gui::DisplayPane));
   view.setProfileUnsaved(true);
   assert(!findLabel(window,L"STATIC",L"Unsaved changes. Save this profile."));
   const auto afterDirty=localBounds(findControl(window,gui::DisplayPane));
   assert(EqualRect(&beforeDirty,&afterDirty));
   view.setProfileUnsaved(false);
   view.setLanguage(true);
   HWND requirement=findLabel(window,L"STATIC",L"Requires AMD Adrenalin Edition or an NVIDIA graphics driver.");
   RECT hintRect{},rowRect{};
   assert(requirement&&GetWindowRect(requirement,&hintRect)&&GetWindowRect(expand,&rowRect));
   assert(hintRect.bottom<rowRect.top);
   view.setLanguage(false);
   assert(findLabel(window,L"STATIC",L"Erfordert AMD Adrenalin Edition oder einen NVIDIA-Grafiktreiber.")==requirement);
   view.setLanguage(true);
   assert(IsWindowEnabled(check)&&!IsWindowEnabled(unavailable));
   assert(view.handleColorCommand(MAKEWPARAM(gui::ColorExpandFirst,BN_CLICKED),reinterpret_cast<LPARAM>(expand)));
   assert(GetWindowLongPtrW(edit,GWL_STYLE)&WS_VISIBLE);
   SetWindowTextW(edit,L"145");
   assert(view.handleColorCommand(MAKEWPARAM(gui::ColorEditFirst+4,EN_CHANGE),reinterpret_cast<LPARAM>(edit)));
   assert(SendMessageW(slider,TBM_GETPOS,0,0)==145);
   SendMessageW(slider,TBM_SETPOS,TRUE,175);
   assert(view.handleColorScroll(slider));
   assert(view.gameColors()[0].values[4]==175);
   view.setColorEditingEnabled(false);assert(!IsWindowEnabled(check)&&!IsWindowEnabled(edit));
   assert(view.gameColors()[0].checked);
   view.setColorEditingEnabled(true);assert(IsWindowEnabled(check)&&IsWindowEnabled(edit));

   const amdgamecolors::Limits nvidiaLimits{{{0,0,1},{0,0,1},{0,359,1},{0,0,1},{0,100,1}}};
   view.setGameColors({{L"CS2",L"Counter-Strike 2",true,true,{0,0,0,0,50}}},nvidiaLimits,true);
   assert(IsWindowEnabled(findControl(window,gui::ColorCheckFirst)));
   assert(GetWindowLongPtrW(findControl(window,gui::ColorEditFirst+2),GWL_STYLE)&WS_VISIBLE);
   assert(GetWindowLongPtrW(findControl(window,gui::ColorEditFirst+4),GWL_STYLE)&WS_VISIBLE);
   assert(!(GetWindowLongPtrW(findControl(window,gui::ColorEditFirst),GWL_STYLE)&WS_VISIBLE));
   assert(findLabel(window,L"STATIC",L"Digital Vibrance"));
  }
  view.status(L"Ready");view.setSummary(1,2,3);view.logHeading(L"Preparation");view.log(L"Success",logview::Kind::Success);view.clearLog();
  DestroyWindow(window);
 }
 UnregisterClassW(cls.lpszClassName,instance);return 0;
}
