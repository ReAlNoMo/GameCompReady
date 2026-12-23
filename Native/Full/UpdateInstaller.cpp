#include "Updates.h"
#include <shellapi.h>
#include <cwchar>
#include <limits>

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
 int count=0;
 LPWSTR* args=CommandLineToArgvW(GetCommandLineW(),&count);
 if(!args||count!=8){if(args)LocalFree(args);return 1;}
 auto version=updates::parseVersion(args[3]);
 wchar_t* pidEnd=nullptr;
 wchar_t* sizeEnd=nullptr;
 const unsigned long long pid=wcstoull(args[1],&pidEnd,10);
 const unsigned long long size=wcstoull(args[5],&sizeEnd,10);
 const bool english=wcscmp(args[6],L"en")==0;
 bool ok=false;
 if(version&&pid&&pid<=std::numeric_limits<DWORD>::max()&&pidEnd&&!*pidEnd&&size&&sizeEnd&&!*sizeEnd)
  ok=updates::runInstaller(static_cast<DWORD>(pid),args[2],{*version,args[4],size},english,args[7]);
 LocalFree(args);
 if(!ok)MessageBoxW(nullptr,english?L"The update could not be completed. Check the launcher folder or download the ZIP manually.":
  L"Das Update konnte nicht abgeschlossen werden. Prüfe den Launcher-Ordner oder lade das ZIP manuell herunter.",L"GameCompReady",MB_OK|MB_ICONWARNING);
 return ok?0:1;
}
