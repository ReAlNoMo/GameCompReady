#include "AsyncUiRequest.h"
#include "DesktopIcons.h"
#include <atomic>
#include <cassert>
#include <thread>
#include <vector>

namespace {
constexpr UINT testMessage=WM_APP+101;
DWORD sendState=~DWORD(0);
long comError=0;
bool readOk=false;
LRESULT CALLBACK procedure(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
 if(message==testMessage) {
  asyncui::complete(lparam,[](bool requested) {
   sendState=InSendMessageEx(nullptr);
   std::vector<launcher::DesktopIconPosition> icons;
   readOk=launcher::readDesktopIcons(icons,comError);
   return requested && readOk;
  });
  return 0;
 }
 return DefWindowProcW(window,message,wparam,lparam);
}
}
int main() {
 HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED); assert(SUCCEEDED(init));
 HINSTANCE instance=GetModuleHandleW(nullptr); WNDCLASSW cls{}; cls.hInstance=instance;cls.lpfnWndProc=procedure;cls.lpszClassName=L"CS2AsyncUiComTest";assert(RegisterClassW(&cls));
 HWND window=CreateWindowExW(0,cls.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,instance,nullptr);assert(window);
 std::atomic<bool> done{false};bool result=false;
 std::thread worker([&](){HRESULT workerCom=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);result=asyncui::request(window,testMessage,true);if(SUCCEEDED(workerCom))CoUninitialize();done=true;});
 const ULONGLONG deadline=GetTickCount64()+10000;
 while(!done && GetTickCount64()<deadline){MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}Sleep(5);}
 assert(done);worker.join();
 assert(sendState==ISMEX_NOSEND);
 assert(static_cast<unsigned long>(comError)!=0x8001010DUL);
 assert(readOk && result);
 DestroyWindow(window);UnregisterClassW(cls.lpszClassName,instance);CoUninitialize();
}
