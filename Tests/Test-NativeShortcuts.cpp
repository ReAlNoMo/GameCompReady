#include "Shortcuts.h"
#include <windows.h>
#include <shobjidl.h>
#include <cassert>
#include <string>
int main(){
 assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
 wchar_t root[MAX_PATH]{}, unique[MAX_PATH]{}, exe[MAX_PATH]{};
 assert(GetTempPathW(MAX_PATH,root));assert(GetTempFileNameW(root,L"cs2",0,unique));assert(DeleteFileW(unique));assert(CreateDirectoryW(unique,nullptr));assert(GetModuleFileNameW(nullptr,exe,MAX_PATH));
 std::wstring link=std::wstring(unique)+L"\\reset.lnk";long error=0;
 assert(launcher::createDisplayResetShortcut(link,exe,unique,error));
 IShellLinkW* shell=nullptr;IPersistFile* persist=nullptr;assert(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell))));assert(SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&persist))));assert(SUCCEEDED(persist->Load(link.c_str(),STGM_READ)));
 wchar_t args[128]{},icon[MAX_PATH]{};int iconIndex=-1;assert(SUCCEEDED(shell->GetArguments(args,128)));assert(std::wstring(args)==L"--restore-display");assert(SUCCEEDED(shell->GetIconLocation(icon,MAX_PATH,&iconIndex)));assert(!_wcsicmp(icon,exe)&&iconIndex==0);persist->Release();shell->Release();
 assert(!launcher::createDisplayResetShortcut(link,exe,unique,error));
 assert(launcher::shortcutTargets(link,exe,error));
 assert(launcher::shortcutMatches(link,exe,L"--restore-display",unique,error));
 assert(!launcher::shortcutMatches(link,exe,L"",unique,error));
 assert(!launcher::shortcutMatches(link,exe,L"--restore-display",L"C:\\",error));
 assert(!launcher::shortcutMatches(link,L"C:\\unrelated.exe",L"--restore-display",unique,error));
 shell=nullptr;persist=nullptr;assert(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell))));assert(SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&persist))));assert(SUCCEEDED(persist->Load(link.c_str(),STGM_READWRITE)));assert(SUCCEEDED(shell->SetIconLocation(L"C:\\missing.ico",0)));assert(SUCCEEDED(persist->Save(link.c_str(),TRUE)));persist->Release();shell->Release();
 assert(!launcher::updateShortcutIcon(link,exe,L"",unique,error));
 assert(!launcher::updateShortcutIcon(link,L"C:\\unrelated.exe",L"--restore-display",unique,error));
 assert(!launcher::updateShortcutIcon(link,exe,L"--restore-display",L"C:\\",error));
 assert(launcher::updateShortcutIcon(link,exe,L"--restore-display",unique,error));
 shell=nullptr;persist=nullptr;assert(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell))));assert(SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&persist))));assert(SUCCEEDED(persist->Load(link.c_str(),STGM_READ)));icon[0]=0;iconIndex=-1;assert(SUCCEEDED(shell->GetIconLocation(icon,MAX_PATH,&iconIndex)));assert(!_wcsicmp(icon,exe)&&iconIndex==0);persist->Release();shell->Release();
 assert(DeleteFileW(link.c_str()));assert(RemoveDirectoryW(unique));CoUninitialize();return 0;
}
