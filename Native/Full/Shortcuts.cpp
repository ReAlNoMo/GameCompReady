#include "Shortcuts.h"
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <algorithm>
#include <cwctype>
namespace launcher {
std::wstring foldShortcutName(std::wstring name){std::transform(name.begin(),name.end(),name.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});return name;}
bool listShortcutNames(const std::wstring& directory,std::set<std::wstring>& names,unsigned long& error){
 if(directory.empty()){error=ERROR_INVALID_NAME;return false;}DWORD attr=GetFileAttributesW(directory.c_str());if(attr==INVALID_FILE_ATTRIBUTES){error=GetLastError();return false;}if(!(attr&FILE_ATTRIBUTE_DIRECTORY)){error=ERROR_DIRECTORY;return false;}
 WIN32_FIND_DATAW data{};HANDLE search=FindFirstFileW((directory+L"\\*").c_str(),&data);if(search==INVALID_HANDLE_VALUE){error=GetLastError();if(error==ERROR_FILE_NOT_FOUND){names.clear();error=ERROR_SUCCESS;return true;}return false;}std::set<std::wstring> found;
 do{found.insert(foldShortcutName(data.cFileName));}while(FindNextFileW(search,&data));DWORD last=GetLastError();FindClose(search);if(last!=ERROR_NO_MORE_FILES){error=last;return false;}names=std::move(found);error=ERROR_SUCCESS;return true;
}
bool chooseShortcutName(const std::wstring& base,const std::function<ShortcutSlot(const std::wstring&)>& probe,ShortcutChoice& choice) {
 if(base.empty()||!probe)return false;
 std::wstring firstFree;
 for(unsigned i=1;i<=10000;++i){auto name=base+(i==1?L"":L" ("+std::to_wstring(i)+L")");auto state=probe(name);if(state==ShortcutSlot::Error)return false;if(state==ShortcutSlot::Matching){choice={name,true};return true;}if(state==ShortcutSlot::Free&&firstFree.empty())firstFree=std::move(name);}
 if(firstFree.empty())return false;choice={firstFree,false};return true;
}
static std::wstring folder(REFKNOWNFOLDERID id) { PWSTR value = nullptr; std::wstring result; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &value))) { result = value; CoTaskMemFree(value); } return result; }
std::wstring userDesktop() { return folder(FOLDERID_Desktop); }
std::wstring publicDesktop() { return folder(FOLDERID_PublicDesktop); }
std::wstring userStartup() { return folder(FOLDERID_Startup); }
bool createShortcut(const std::wstring& link, const std::wstring& target, const std::wstring& arguments, const std::wstring& workingDirectory, long& error) {
 if (GetFileAttributesW(link.c_str()) != INVALID_FILE_ATTRIBUTES) { error = HRESULT_FROM_WIN32(ERROR_FILE_EXISTS); return false; }
 auto separator=link.find_last_of(L"\\/");
 if(separator==std::wstring::npos){error=E_INVALIDARG;return false;}
 std::wstring directory=link.substr(0,separator); wchar_t temporary[MAX_PATH]{};
 if(!GetTempFileNameW(directory.c_str(),L"cs2",0,temporary)){error=HRESULT_FROM_WIN32(GetLastError());return false;}
 IShellLinkW* shell = nullptr; IPersistFile* persist = nullptr;
 HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&shell));
 if (SUCCEEDED(hr)) hr = shell->SetPath(target.c_str());
 if (SUCCEEDED(hr)) hr = shell->SetArguments(arguments.c_str());
 if (SUCCEEDED(hr)) hr = shell->SetWorkingDirectory(workingDirectory.c_str());
 if (SUCCEEDED(hr)) hr = shell->SetIconLocation(target.c_str(),0);
 if (SUCCEEDED(hr)) hr = shell->QueryInterface(IID_PPV_ARGS(&persist));
 if (SUCCEEDED(hr)) hr = persist->Save(temporary, TRUE);
 if (persist) persist->Release(); if (shell) shell->Release();
 if(SUCCEEDED(hr) && !MoveFileW(temporary,link.c_str()))hr=HRESULT_FROM_WIN32(GetLastError());
 DeleteFileW(temporary);
 if(SUCCEEDED(hr))SHChangeNotify(SHCNE_UPDATEITEM,SHCNF_PATHW,link.c_str(),nullptr);
 error = hr; return SUCCEEDED(hr);
}
bool createDisplayResetShortcut(const std::wstring& link,const std::wstring& target,const std::wstring& workingDirectory,long& error) {
 return createShortcut(link,target,L"--restore-display",workingDirectory,error);
}
bool shortcutTargets(const std::wstring& link, const std::wstring& expectedTarget, long& error) {
 IShellLinkW* shell = nullptr; IPersistFile* persist = nullptr; wchar_t path[32768]{};
 HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&shell));
 if (SUCCEEDED(hr)) hr = shell->QueryInterface(IID_PPV_ARGS(&persist));
 if (SUCCEEDED(hr)) hr = persist->Load(link.c_str(), STGM_READ);
 if (SUCCEEDED(hr)) hr = shell->GetPath(path, static_cast<int>(sizeof(path)/sizeof(*path)), nullptr, SLGP_RAWPATH);
 if (SUCCEEDED(hr) && _wcsicmp(path, expectedTarget.c_str()) != 0) hr = E_ACCESSDENIED;
 if (persist) persist->Release(); if (shell) shell->Release();
 error = hr; return SUCCEEDED(hr);
}
bool shortcutMatches(const std::wstring& link,const std::wstring& target,const std::wstring& arguments,const std::wstring& workingDirectory,long& error){
 IShellLinkW* shell=nullptr;IPersistFile* persist=nullptr;wchar_t path[32768]{},args[32768]{},working[32768]{};HRESULT hr=CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell));if(SUCCEEDED(hr))hr=shell->QueryInterface(IID_PPV_ARGS(&persist));if(SUCCEEDED(hr))hr=persist->Load(link.c_str(),STGM_READ);if(SUCCEEDED(hr))hr=shell->GetPath(path,32768,nullptr,SLGP_RAWPATH);if(SUCCEEDED(hr))hr=shell->GetArguments(args,32768);if(SUCCEEDED(hr))hr=shell->GetWorkingDirectory(working,32768);if(SUCCEEDED(hr)&&(_wcsicmp(path,target.c_str())||wcscmp(args,arguments.c_str())||_wcsicmp(working,workingDirectory.c_str())))hr=E_ACCESSDENIED;if(persist)persist->Release();if(shell)shell->Release();error=hr;return SUCCEEDED(hr);
}
bool updateShortcutIcon(const std::wstring& link,const std::wstring& target,const std::wstring& arguments,const std::wstring& workingDirectory,long& error){
 IShellLinkW* shell=nullptr;IPersistFile* persist=nullptr;wchar_t path[32768]{},args[32768]{},working[32768]{};
 HRESULT hr=CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell));
 if(SUCCEEDED(hr))hr=shell->QueryInterface(IID_PPV_ARGS(&persist));
 if(SUCCEEDED(hr))hr=persist->Load(link.c_str(),STGM_READWRITE);
 if(SUCCEEDED(hr))hr=shell->GetPath(path,32768,nullptr,SLGP_RAWPATH);
 if(SUCCEEDED(hr))hr=shell->GetArguments(args,32768);
 if(SUCCEEDED(hr))hr=shell->GetWorkingDirectory(working,32768);
 if(SUCCEEDED(hr)&&(_wcsicmp(path,target.c_str())||wcscmp(args,arguments.c_str())||_wcsicmp(working,workingDirectory.c_str())))hr=E_ACCESSDENIED;
 if(SUCCEEDED(hr))hr=shell->SetIconLocation(target.c_str(),0);
 if(SUCCEEDED(hr))hr=persist->Save(link.c_str(),TRUE);
 if(persist)persist->Release();if(shell)shell->Release();
 if(SUCCEEDED(hr))SHChangeNotify(SHCNE_UPDATEITEM,SHCNF_PATHW,link.c_str(),nullptr);
 error=hr;return SUCCEEDED(hr);
}
bool removeOwnedShortcut(const std::wstring& link, const std::wstring& expectedTarget, long& error) {
 if (!shortcutTargets(link, expectedTarget, error)) return false;
 if (!DeleteFileW(link.c_str())) { error = HRESULT_FROM_WIN32(GetLastError()); return false; }
 error = S_OK; return true;
}
}
