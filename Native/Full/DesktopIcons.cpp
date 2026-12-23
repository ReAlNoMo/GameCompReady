#include "DesktopIcons.h"
#include <shlobj.h>
#include <shobjidl.h>
#include <exdisp.h>
#include <servprov.h>
#include <algorithm>
#include <cwctype>
#include <set>
namespace launcher {
namespace {
struct Resources {
 IShellWindows* windows=nullptr; IDispatch* desktop=nullptr; IServiceProvider* service=nullptr; IShellBrowser* browser=nullptr; IShellView* view=nullptr; IFolderView* folder=nullptr;
 ~Resources(){if(folder)folder->Release();if(view)view->Release();if(browser)browser->Release();if(service)service->Release();if(desktop)desktop->Release();if(windows)windows->Release();}
 HRESULT open(){
  HRESULT hr=CoCreateInstance(CLSID_ShellWindows,nullptr,CLSCTX_ALL,IID_PPV_ARGS(&windows)); VARIANT location{},root{}; VariantInit(&location); VariantInit(&root); long hwnd=0;
  if(SUCCEEDED(hr))hr=windows->FindWindowSW(&location,&root,SWC_DESKTOP,&hwnd,SWFO_NEEDDISPATCH,&desktop);
  if(SUCCEEDED(hr)&&!desktop)hr=E_FAIL;
  if(SUCCEEDED(hr))hr=desktop->QueryInterface(IID_PPV_ARGS(&service));
  if(SUCCEEDED(hr))hr=service->QueryService(SID_STopLevelBrowser,IID_PPV_ARGS(&browser));
  if(SUCCEEDED(hr))hr=browser->QueryActiveShellView(&view);
  if(SUCCEEDED(hr))hr=view->QueryInterface(IID_PPV_ARGS(&folder));
  return hr;
 }
};
std::wstring fold(std::wstring text){std::transform(text.begin(),text.end(),text.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});return text;}
struct Pidls {
 std::vector<PITEMID_CHILD> items;
 void clear(){for(auto p:items)CoTaskMemFree(p);items.clear();}
 ~Pidls(){clear();}
};
HRESULT capture(IFolderView* folder,std::vector<DesktopIconPosition>& output,Pidls& pidls){
 int count=0; HRESULT hr=folder->ItemCount(SVGIO_ALLVIEW,&count); std::set<std::wstring> seen;
 for(int i=0;SUCCEEDED(hr)&&i<count;++i){PITEMID_CHILD pidl=nullptr; hr=folder->Item(i,&pidl); if(FAILED(hr))break; pidls.items.push_back(pidl); PWSTR name=nullptr; POINT point{};
  hr=SHGetNameFromIDList(pidl,SIGDN_NORMALDISPLAY,&name); if(SUCCEEDED(hr))hr=folder->GetItemPosition(pidl,&point);
  if(SUCCEEDED(hr)){std::wstring text=name?name:L"";if(text.empty()||!seen.insert(fold(text)).second)hr=HRESULT_FROM_WIN32(ERROR_DUP_NAME);else output.push_back({text,point});} CoTaskMemFree(name);
 } return hr;
}
}
bool iconArrangementAllowed(DWORD flags){return (flags & FWF_AUTOARRANGE)==0;}
bool findFreeIconSlot(const RECT& work,POINT origin,POINT spacing,const std::vector<DesktopIconPosition>& icons,size_t exclude,POINT& target){int sx=std::max(32L,spacing.x),sy=std::max(32L,spacing.y);for(int x=work.left-origin.x+sx/2;x<work.right-origin.x-sx;x+=sx)for(int y=work.top-origin.y+sy/2;y<work.bottom-origin.y-sy;y+=sy){bool occupied=false;for(size_t i=0;i<icons.size();++i)if(i!=exclude&&std::abs(icons[i].point.x-x)<sx&&std::abs(icons[i].point.y-y)<sy){occupied=true;break;}if(!occupied){target={x,y};return true;}}return false;}
bool desktopIconPositionsMatch(const std::vector<DesktopIconPosition>& expected,const std::vector<DesktopIconPosition>& actual){
 if(expected.size()!=actual.size())return false;
 std::set<std::wstring> seenExpected,seenActual;
 for(const auto& item:actual){auto name=fold(item.name);if(name.empty()||!seenActual.insert(name).second)return false;}
 for(const auto& item:expected){auto name=fold(item.name);if(name.empty()||!seenExpected.insert(name).second)return false;auto match=std::find_if(actual.begin(),actual.end(),[&](const DesktopIconPosition& candidate){return fold(candidate.name)==name;});if(match==actual.end()||match->point.x!=item.point.x||match->point.y!=item.point.y)return false;}
 return true;
}
static HRESULT checkArrangement(IFolderView* folder){
 IFolderView2* folder2=nullptr; HRESULT hr=folder->QueryInterface(IID_PPV_ARGS(&folder2)); DWORD flags=0;
 if(SUCCEEDED(hr))hr=folder2->GetCurrentFolderFlags(&flags);
 if(folder2)folder2->Release();
 if(SUCCEEDED(hr) && !iconArrangementAllowed(flags))hr=HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
 return hr;
}
bool readDesktopIcons(std::vector<DesktopIconPosition>& icons,long& error){Resources r; HRESULT hr=r.open(); std::vector<DesktopIconPosition> result; Pidls pidls;if(SUCCEEDED(hr))hr=checkArrangement(r.folder);if(SUCCEEDED(hr))hr=capture(r.folder,result,pidls);if(SUCCEEDED(hr))icons=std::move(result);error=hr;return SUCCEEDED(hr);}
bool placeShortcutOnPrimary(const std::wstring& name,const std::wstring& path,long& error){
 SHChangeNotify(SHCNE_CREATE,SHCNF_PATHW,path.c_str(),nullptr);Resources r;HRESULT hr=r.open();HWND hwnd=nullptr;POINT origin{},spacing{};MONITORINFO info{};info.cbSize=sizeof(info);POINT zero{};
 if(SUCCEEDED(hr))hr=r.browser->GetWindow(&hwnd);if(SUCCEEDED(hr)&&!ClientToScreen(hwnd,&origin))hr=HRESULT_FROM_WIN32(GetLastError());if(SUCCEEDED(hr))hr=r.folder->GetSpacing(&spacing);if(SUCCEEDED(hr)&&!GetMonitorInfoW(MonitorFromPoint(zero,MONITOR_DEFAULTTOPRIMARY),&info))hr=HRESULT_FROM_WIN32(GetLastError());
 for(int attempt=0;SUCCEEDED(hr)&&attempt<35;++attempt){std::vector<DesktopIconPosition> current;Pidls pidls;hr=capture(r.folder,current,pidls);if(FAILED(hr))break;size_t index=0;while(index<current.size()&&fold(current[index].name)!=fold(name))++index;if(index==current.size()){Sleep(150);continue;}auto inside=[&](POINT p){p.x+=origin.x;p.y+=origin.y;return PtInRect(&info.rcWork,p)!=FALSE;};if(inside(current[index].point)){error=S_OK;return true;}hr=checkArrangement(r.folder);if(FAILED(hr))break;POINT target{};bool found=findFreeIconSlot(info.rcWork,origin,spacing,current,index,target);if(!found){hr=HRESULT_FROM_WIN32(ERROR_DISK_FULL);break;}PCUITEMID_CHILD item=pidls.items[index];hr=r.folder->SelectAndPositionItems(1,&item,&target,SVSI_POSITIONITEM|SVSI_NOTAKEFOCUS);if(FAILED(hr))break;for(int verify=0;verify<8;++verify){Sleep(150);std::vector<DesktopIconPosition> observed;Pidls fresh;hr=capture(r.folder,observed,fresh);if(FAILED(hr))break;for(const auto& icon:observed)if(fold(icon.name)==fold(name)&&inside(icon.point)){error=S_OK;return true;}}if(SUCCEEDED(hr))hr=HRESULT_FROM_WIN32(ERROR_INVALID_DATA);break;}
 if(SUCCEEDED(hr))hr=HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);error=hr;return false;
}
HRESULT detail::prepareDesktopIconRestore(
    const std::vector<DesktopIconPosition>& expected,
    std::vector<DesktopIconPosition>& current,
    const std::function<HRESULT(std::vector<DesktopIconPosition>&)>& captureView,
    const std::function<HRESULT()>& refreshView) {
 std::set<std::wstring> names;
 for(const auto& icon:expected){
  if(icon.name.empty()||!names.insert(fold(icon.name)).second)return HRESULT_FROM_WIN32(ERROR_DUP_NAME);
 }
 auto matches=[&](){
  if(current.size()!=names.size())return false;
  std::set<std::wstring> liveNames;
  for(const auto& icon:current)liveNames.insert(fold(icon.name));
  return liveNames==names;
 };

 current.clear();
 HRESULT hr=captureView(current);
 if(FAILED(hr)||matches())return hr;
 hr=refreshView();
 if(FAILED(hr))return hr;

 // Explorer may publish the updated list shortly after Refresh returns.
 for(int attempt=0;attempt<5;++attempt){
  if(attempt)Sleep(100);
  current.clear();
  hr=captureView(current);
  if(FAILED(hr)||matches())return hr;
 }
 return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
}

bool restoreDesktopIcons(const std::vector<DesktopIconPosition>& icons,long& error){
 Resources r;
 HRESULT hr=r.open();
 if(FAILED(hr)){error=hr;return false;}
 std::vector<DesktopIconPosition> current;
 Pidls pidls;
 hr=detail::prepareDesktopIconRestore(icons,current,[&](auto& captured){
  pidls.clear();
  const HRESULT ready=checkArrangement(r.folder);
  return SUCCEEDED(ready)?capture(r.folder,captured,pidls):ready;
 },[&](){return r.view->Refresh();});
 if(FAILED(hr)){error=hr;return false;}
 if(desktopIconPositionsMatch(icons,current)){error=S_OK;return true;}

 // Only move the complete saved set, using IDs from the latest capture.
 std::vector<PCUITEMID_CHILD> targets;
 std::vector<POINT> points;
 for(const auto& item:icons){
  const auto key=fold(item.name);
  auto found=std::find_if(current.begin(),current.end(),[&](const auto& icon){return fold(icon.name)==key;});
  targets.push_back(pidls.items[static_cast<size_t>(found-current.begin())]);
  points.push_back(item.point);
 }
 if(SUCCEEDED(hr)&&!targets.empty())hr=r.folder->SelectAndPositionItems(static_cast<UINT>(targets.size()),targets.data(),points.data(),SVSI_POSITIONITEM|SVSI_NOTAKEFOCUS);
 if(SUCCEEDED(hr)){std::vector<DesktopIconPosition> observed;Pidls verifyPidls;hr=checkArrangement(r.folder);if(SUCCEEDED(hr))hr=capture(r.folder,observed,verifyPidls);if(SUCCEEDED(hr)&&!desktopIconPositionsMatch(icons,observed))hr=HRESULT_FROM_WIN32(ERROR_INVALID_DATA);}
 error=hr; return SUCCEEDED(hr);
}
}

#include <cstdint>
#include <cstring>
namespace launcher {
namespace {
struct IconHeader { char magic[8]; uint32_t version; uint32_t count; };
bool writeAll(HANDLE file,const void* bytes,DWORD count) { DWORD written=0; return WriteFile(file,bytes,count,&written,nullptr)&&written==count; }
bool readAll(HANDLE file,void* bytes,DWORD count) { DWORD read=0; return ReadFile(file,bytes,count,&read,nullptr)&&read==count; }
}
bool saveDesktopIcons(const std::wstring& path,const std::vector<DesktopIconPosition>& icons,unsigned long& error) {
 if(icons.size()>10000){error=ERROR_INVALID_DATA;return false;} std::set<std::wstring> seen;
 for(const auto& icon:icons) if(icon.name.empty()||icon.name.size()>1024||icon.name.find(L'\0')!=std::wstring::npos||!seen.insert(fold(icon.name)).second){error=ERROR_INVALID_DATA;return false;}
 HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr); if(file==INVALID_HANDLE_VALUE){error=GetLastError();return false;}
 IconHeader h{};std::memcpy(h.magic,"CS2ICON",8);h.version=1;h.count=static_cast<uint32_t>(icons.size());bool ok=writeAll(file,&h,sizeof(h));
 for(const auto& icon:icons){uint32_t length=static_cast<uint32_t>(icon.name.size());if(ok)ok=writeAll(file,&length,sizeof(length))&&writeAll(file,&icon.point,sizeof(icon.point))&&writeAll(file,icon.name.data(),length*sizeof(wchar_t));}
 if(ok)ok=FlushFileBuffers(file)!=0;error=ok?ERROR_SUCCESS:GetLastError();if(!ok){FILE_DISPOSITION_INFO disposition{};disposition.DeleteFile=TRUE;SetFileInformationByHandle(file,FileDispositionInfo,&disposition,sizeof(disposition));}CloseHandle(file);return ok;
}
bool loadDesktopIconsHandle(HANDLE file,std::vector<DesktopIconPosition>& icons,unsigned long& error) {
 if(!file||file==INVALID_HANDLE_VALUE){error=ERROR_INVALID_HANDLE;return false;} LARGE_INTEGER beginning{};if(!SetFilePointerEx(file,beginning,nullptr,FILE_BEGIN)){error=GetLastError();return false;}
 LARGE_INTEGER size{};IconHeader h{};bool ok=GetFileSizeEx(file,&size)&&size.QuadPart<=22000000&&readAll(file,&h,sizeof(h))&&!std::memcmp(h.magic,"CS2ICON",8)&&h.version==1&&h.count<=10000;
 std::vector<DesktopIconPosition> result;std::set<std::wstring> seen;
 for(uint32_t i=0;ok&&i<h.count;++i){uint32_t length=0;POINT pt{};ok=readAll(file,&length,sizeof(length))&&length>0&&length<=1024&&readAll(file,&pt,sizeof(pt));if(!ok)break;std::wstring name(length,L'\0');ok=readAll(file,&name[0],length*sizeof(wchar_t))&&name.find(L'\0')==std::wstring::npos&&seen.insert(fold(name)).second;if(ok)result.push_back({name,pt});}
 LARGE_INTEGER zero{},pos{};if(ok)ok=SetFilePointerEx(file,zero,&pos,FILE_CURRENT)&&pos.QuadPart==size.QuadPart;if(!ok){error=ERROR_INVALID_DATA;return false;}icons=std::move(result);error=ERROR_SUCCESS;return true;
}
bool loadDesktopIcons(const std::wstring& path,std::vector<DesktopIconPosition>& icons,unsigned long& error){HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(file==INVALID_HANDLE_VALUE){error=GetLastError();return false;}bool ok=loadDesktopIconsHandle(file,icons,error);CloseHandle(file);return ok;}

}
