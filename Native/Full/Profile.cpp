#include "Profile.h"
#include "Json.h"
#include <windows.h>
#include <shlobj.h>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cwctype>
#ifdef CS2_NATIVE_TESTING
#include <filesystem>
#endif
namespace profiles { namespace {
using json::J; using json::Parser; using json::get; using json::text; using json::convert;
std::wstring quote(const std::wstring& s){std::wstring r=L"\""; wchar_t b[7];for(wchar_t c:s){if(c==L'"'||c==L'\\'){r+=L'\\';r+=c;}else if(c<32){swprintf(b,7,L"\\u%04x",c);r+=b;}else r+=c;}return r+L"\"";}
std::string convert(const std::wstring& s){int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),(int)s.size(),nullptr,0,nullptr,nullptr);if(!n&&!s.empty())throw std::runtime_error("unicode");std::string r(n,0);if(n)WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),(int)s.size(),&r[0],n,nullptr,nullptr);return r;}
std::wstring root(){
#ifdef CS2_NATIVE_TESTING
 DWORD count=GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PROFILE_DIR",nullptr,0);
 if(count){std::wstring value(count,L'\0');DWORD read=GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PROFILE_DIR",value.data(),count);if(!read||read>=count)throw std::runtime_error("invalid test directory");value.resize(read);std::filesystem::path candidate(value);std::error_code ec;if(!candidate.is_absolute()||!std::filesystem::is_directory(candidate,ec)||ec)throw std::runtime_error("invalid test directory");return value;}
#endif
 wchar_t p[MAX_PATH];if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,p)))throw std::runtime_error("localappdata");return std::wstring(p)+L"\\CS2-Initializer";}
bool exists(const std::wstring& path){
 DWORD attributes=GetFileAttributesW(path.c_str());
 if(attributes!=INVALID_FILE_ATTRIBUTES)return true;
 DWORD error=GetLastError();
 if(error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND)return false;
 throw std::runtime_error("profile attributes");
}

void decode(const J& j,Settings& s){if(j.type!=L'o')throw std::runtime_error("object expected");s.active=text(j,L"Active",L"Standard");s.language=text(j,L"Language",L"de");s.minimize=text(j,L"MinimizeTo",L"Taskbar");const auto& exitValue=get(j,L"ExitAfterLaunch");s.exitAfterLaunch=exitValue.type==L'b'&&exitValue.b;const auto& updates=get(j,L"AutomaticUpdates");s.automaticUpdates=updates.type==L'b'&&updates.b;s.monitor=text(j,L"LauncherMonitorId");s.corner=text(j,L"LauncherCorner",L"TopLeft");s.detectedAt=text(j,L"DetectedAt");s.programs.clear();for(const auto& x:get(j,L"Programs").o)if(x.second.type==L's')s.programs[x.first]=x.second.s;s.profiles.clear();const auto& list=get(j,L"Profiles");for(const auto& item:list.a){if(item.type!=L'o')continue;Profile p;p.name=text(item,L"Name");p.apps.clear();for(const auto& a:get(item,L"Apps").a)if(a.type==L's')p.apps.push_back(a.s);const auto& ar=get(item,L"ApplyGameResolution");p.applyResolution=ar.type==L'b'?ar.b:true;for(const auto& entry:get(item,L"ApplyGameResolutions").o)if(entry.second.type==L'b')p.applyResolutions[entry.first]=entry.second.b;auto cs2=p.applyResolutions.find(L"CS2");if(cs2!=p.applyResolutions.end())p.applyResolution=cs2->second;else p.applyResolutions[L"CS2"]=p.applyResolution;if(!p.name.empty())s.profiles.push_back(p);}if(s.profiles.empty())throw std::runtime_error("no profiles");bool active=false;for(const auto& p:s.profiles)if(p.name==s.active)active=true;if(!active)s.active=s.profiles.front().name;}
}
std::wstring path(){return root()+L"\\NativeGuiSettings.json";}
bool load(Settings& settings,std::wstring& error){try{auto native=path();auto legacy=root()+L"\\GuiSettings.json";auto source=exists(native)?native:legacy;if(!exists(source))return true;std::ifstream f(source.c_str(),std::ios::binary);if(!f)throw std::runtime_error("open");std::ostringstream o;o<<f.rdbuf();auto data=convert(o.str());Parser p{data};auto j=p.value();p.ws();if(p.p!=data.size())throw std::runtime_error("trailing data");Settings temp;decode(j,temp);settings=temp;return true;}catch(...){error=L"Profileinstellungen konnten nicht gelesen werden; vorhandene Datei bleibt erhalten.";return false;}}
bool save(const Settings& s,std::wstring& error){try{CreateDirectoryW(root().c_str(),nullptr);std::wstring out=L"{\"Version\":1,\"Active\":"+quote(s.active)+L",\"DetectedAt\":"+quote(s.detectedAt)+L",\"Language\":"+quote(s.language)+L",\"ExitAfterLaunch\":"+(s.exitAfterLaunch?L"true":L"false")+L",\"AutomaticUpdates\":"+(s.automaticUpdates?L"true":L"false")+L",\"MinimizeTo\":"+quote(s.minimize)+L",\"LauncherMonitorId\":"+quote(s.monitor)+L",\"LauncherCorner\":"+quote(s.corner)+L",\"Programs\":{";bool first=true;for(const auto& p:s.programs){if(!first)out+=L",";first=false;out+=quote(p.first)+L":"+quote(p.second);}out+=L"},\"Profiles\":[";first=true;for(const auto& p:s.profiles){if(!first)out+=L",";first=false;out+=L"{\"Name\":"+quote(p.name)+L",\"ApplyGameResolution\":"+(p.applyResolution?L"true":L"false")+L",\"ApplyGameResolutions\":{\"CS2\":"+(p.applyResolution?L"true":L"false");for(const auto& mode:p.applyResolutions)if(mode.first!=L"CS2")out+=L","+quote(mode.first)+L":"+(mode.second?L"true":L"false");out+=L"},\"Apps\":[";bool f=true;for(const auto& a:p.apps){if(!f)out+=L",";f=false;out+=quote(a);}out+=L"]}";}out+=L"]}";auto bytes=convert(out);auto target=path(), tmp=target+L".tmp";HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)throw std::runtime_error("create");DWORD written=0;bool ok=WriteFile(h,bytes.data(),(DWORD)bytes.size(),&written,nullptr)&&written==bytes.size()&&FlushFileBuffers(h);CloseHandle(h);if(!ok||!MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(tmp.c_str());throw std::runtime_error("save");}return true;}catch(...){error=L"Profileinstellungen konnten nicht gespeichert werden.";return false;}}
}
