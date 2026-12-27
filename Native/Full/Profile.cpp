#include "Profile.h"
#include "Json.h"
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <cwctype>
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

void decodeGameColors(const J& object,std::map<std::wstring,GameColor>& colors){
 for(const auto& [id,entry]:object.o){
  const auto& enabled=get(entry,L"Enabled");
  const auto& values=get(entry,L"Values");
  if(id.empty()||enabled.type!=L'b'||values.type!=L'a'||values.a.size()!=5)continue;
  GameColor color; color.enabled=enabled.b;
  bool valid=true;
  for(size_t i=0;i<color.values.size();++i){
   const auto& number=values.a[i];
   size_t end=0;
   if(number.type!=L'd'){valid=false;break;}
   try{color.values[i]=std::stoi(number.s,&end);}catch(const std::exception&){valid=false;break;}
   if(end!=number.s.size()){valid=false;break;}
  }
  if(valid)colors.emplace(id,color);
 }
}
std::wstring encodeGameColors(const std::map<std::wstring,GameColor>& colors){
 std::wstring result=L"{";
 for(const auto& [id,color]:colors){
  if(result.size()>1)result+=L",";
  result+=quote(id)+L":{\"Enabled\":"+(color.enabled?L"true":L"false")+L",\"Values\":[";
  for(size_t i=0;i<color.values.size();++i){
   if(i)result+=L",";
   result+=std::to_wstring(color.values[i]);
  }
  result+=L"]}";
 }
 return result+L"}";
}

Profile decodeProfile(const J& item){
 Profile profile;
 profile.name=text(item,L"Name");
 profile.apps.clear();
 for(const auto& app:get(item,L"Apps").a)if(app.type==L's')profile.apps.push_back(app.s);
 const auto& resolution=get(item,L"ApplyGameResolution");
 profile.applyResolution=resolution.type==L'b'?resolution.b:true;
 for(const auto& [id,mode]:get(item,L"ApplyGameResolutions").o)
  if(mode.type==L'b')profile.applyResolutions[id]=mode.b;
 const auto cs2=profile.applyResolutions.find(L"CS2");
 if(cs2!=profile.applyResolutions.end())profile.applyResolution=cs2->second;
 else profile.applyResolutions[L"CS2"]=profile.applyResolution;
 decodeGameColors(get(item,L"GameColors"),profile.gameColors);
 decodeGameColors(get(item,L"NvidiaGameColors"),profile.nvidiaGameColors);
 const auto audio=text(item,L"AudioOutput");
 if(audio.size()<=1024&&std::none_of(audio.begin(),audio.end(),[](wchar_t ch){return ch<L' ';}))
  profile.audioOutput=audio;
 return profile;
}

void decode(const J& j,Settings& s){
 if(j.type!=L'o')throw std::runtime_error("object expected");
 s.active=text(j,L"Active",L"Standard");
 s.language=text(j,L"Language",L"de");
 s.minimize=text(j,L"MinimizeTo",L"Taskbar");
 const auto& exitValue=get(j,L"ExitAfterLaunch");
 s.exitAfterLaunch=exitValue.type==L'b'&&exitValue.b;
 const auto& updates=get(j,L"AutomaticUpdates");
 s.automaticUpdates=updates.type==L'b'&&updates.b;
 s.monitor=text(j,L"LauncherMonitorId");
 s.corner=text(j,L"LauncherCorner",L"TopLeft");
 s.detectedAt=text(j,L"DetectedAt");
 s.programs.clear();
 for(const auto& [id,entry]:get(j,L"Programs").o)
  if(entry.type==L's')s.programs[id]=entry.s;
 s.profiles.clear();
 for(const auto& item:get(j,L"Profiles").a){
  if(item.type!=L'o')continue;
  auto profile=decodeProfile(item);
  if(!profile.name.empty())s.profiles.push_back(std::move(profile));
 }
 if(s.profiles.empty())throw std::runtime_error("no profiles");
 const auto active=std::find_if(s.profiles.begin(),s.profiles.end(),[&](const Profile& profile){return profile.name==s.active;});
 if(active==s.profiles.end())s.active=s.profiles.front().name;
}

std::wstring encodeProfiles(const std::vector<Profile>& profiles,bool includeLocalAudio=false){
 std::wstring out=L"[";
 for(const auto& profile:profiles){
  if(out.size()>1)out+=L",";
  const auto cs2=profile.applyResolution?L"true":L"false";
  out+=L"{\"Name\":"+quote(profile.name)+L",\"ApplyGameResolution\":"+cs2
     +L",\"ApplyGameResolutions\":{\"CS2\":"+cs2;
  for(const auto& [id,enabled]:profile.applyResolutions)
   if(id!=L"CS2")out+=L","+quote(id)+L":"+(enabled?L"true":L"false");
  out+=L"},\"GameColors\":"+encodeGameColors(profile.gameColors);
  if(!profile.nvidiaGameColors.empty())out+=L",\"NvidiaGameColors\":"+encodeGameColors(profile.nvidiaGameColors);
  if(includeLocalAudio&&!profile.audioOutput.empty())out+=L",\"AudioOutput\":"+quote(profile.audioOutput);
  out+=L",\"Apps\":[";
  bool first=true;
  for(const auto& id:profile.apps){
   if(!first)out+=L",";
   first=false;
   out+=quote(id);
  }
  out+=L"]}";
 }
 return out+L"]";
}

bool writeAndReplace(const std::wstring& target,const std::wstring& tmp,const std::string& bytes,DWORD disposition){
 HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,disposition,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)return false;
 DWORD written=0;
 const bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)
    && written==bytes.size() && FlushFileBuffers(file);
 CloseHandle(file);
 if(ok && MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
 DeleteFileW(tmp.c_str());
 return false;
}

J parse(const std::wstring& data){
 Parser parser{data};
 auto object=parser.value();
 parser.ws();
 if(parser.p!=data.size())throw std::runtime_error("trailing data");
 return object;
}

constexpr size_t transferSizeLimit=4*1024*1024;
constexpr size_t transferProfileLimit=4096;
constexpr wchar_t transferKind[]=L"GameCompReadyProfiles";

bool validAppId(const std::wstring& id){
 return !id.empty() && id.size()<=64 && std::all_of(id.begin(),id.end(),[](wchar_t c){
  return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'_'||c==L'-';
 });
}

bool validProfileName(const std::wstring& name){
 if(name.empty() || name.size()>32767)return false;
 if(std::all_of(name.begin(),name.end(),[](wchar_t c){return iswspace(c)!=0;}))return false;
 if(std::any_of(name.begin(),name.end(),[](wchar_t c){return c<32||c==127;}))return false;
 // The parser also accepts escaped UTF-16 units. Require a name that can be saved as UTF-8.
 return !convert(name).empty();
}

std::vector<Profile> decodeTransfer(const J& object){
 const auto& kind=get(object,L"Kind");
 const auto& version=get(object,L"Version");
 const auto& list=get(object,L"Profiles");
 if(object.type!=L'o'||object.o.size()!=3||kind.type!=L's'||kind.s!=transferKind||
    version.type!=L'd'||version.s!=L"1"||list.type!=L'a'||list.a.empty()||list.a.size()>transferProfileLimit)
  throw std::runtime_error("invalid profile archive");
 std::vector<Profile> profiles;
 std::set<std::wstring> names;
 profiles.reserve(list.a.size());
 for(const auto& item:list.a){
  const auto& name=get(item,L"Name");
  const auto& apps=get(item,L"Apps");
  const auto& resolution=get(item,L"ApplyGameResolution");
  const auto& resolutions=get(item,L"ApplyGameResolutions");
  const auto& colors=get(item,L"GameColors");
  const auto& nvidiaColors=get(item,L"NvidiaGameColors");
  const bool hasNvidia=item.o.find(L"NvidiaGameColors")!=item.o.end();
  if(item.type!=L'o'||item.o.size()!=(hasNvidia?6u:5u)||(hasNvidia&&nvidiaColors.type!=L'o')||name.type!=L's'||!validProfileName(name.s)||
     !names.insert(name.s).second||apps.type!=L'a'||resolution.type!=L'b'||resolutions.type!=L'o'||colors.type!=L'o')
   throw std::runtime_error("invalid profile");
  for(const auto& app:apps.a)
   if(app.type!=L's'||!validAppId(app.s))throw std::runtime_error("invalid app id");
  for(const auto& [id,mode]:resolutions.o)
   if(!validAppId(id)||mode.type!=L'b')throw std::runtime_error("invalid resolution setting");
  for(const auto* fields:{&colors,&nvidiaColors})for(const auto& [id,color]:fields->o)
   if(!validAppId(id)||color.type!=L'o'||color.o.size()!=2)throw std::runtime_error("invalid color setting");
  auto profile=decodeProfile(item);
  if(profile.applyResolution!=resolution.b||profile.gameColors.size()!=colors.o.size()||
     profile.nvidiaGameColors.size()!=nvidiaColors.o.size())
   throw std::runtime_error("invalid display setting");
  profiles.push_back(std::move(profile));
 }
 return profiles;
}

bool fileIdentity(const std::wstring& filename,BY_HANDLE_FILE_INFORMATION& identity){
 HANDLE file=CreateFileW(filename.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
    nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,nullptr);
 if(file==INVALID_HANDLE_VALUE)return false;
 const bool found=GetFileInformationByHandle(file,&identity);
 CloseHandle(file);
 return found;
}


bool sameExistingFile(const std::wstring& left,const std::wstring& right){
 BY_HANDLE_FILE_INFORMATION first{}, second{};
 return fileIdentity(left,first)&&fileIdentity(right,second)&&first.dwVolumeSerialNumber==second.dwVolumeSerialNumber
    && first.nFileIndexHigh==second.nFileIndexHigh&&first.nFileIndexLow==second.nFileIndexLow;
}

bool equalPath(const std::wstring& left,const std::wstring& right){
 return CompareStringOrdinal(left.c_str(),-1,right.c_str(),-1,TRUE)==CSTR_EQUAL;
}

bool isSettingsFile(const std::wstring& filename){
 const auto requested=std::filesystem::absolute(filename).lexically_normal();
 const std::wstring settingsFiles[]={path(),root()+L"\\GuiSettings.json"};
 for(const auto& settingsFile:settingsFiles){
  const auto current=std::filesystem::absolute(settingsFile).lexically_normal();
  if(equalPath(requested.native(),current.native())||sameExistingFile(requested.native(),current.native()))
   return true;
  if(equalPath(requested.filename().native(),current.filename().native())
     && sameExistingFile(requested.parent_path().native(),current.parent_path().native()))
   return true;
 }
 return false;
}


}
std::wstring path(){return root()+L"\\NativeGuiSettings.json";}
bool load(Settings& settings,std::wstring& error){
 try{
  const auto native=path(), legacy=root()+L"\\GuiSettings.json";
  const auto source=exists(native)?native:legacy;
  if(!exists(source))return true;
  std::ifstream file(source.c_str(),std::ios::binary);
  if(!file)throw std::runtime_error("open");
  std::ostringstream bytes;
  bytes<<file.rdbuf();
  Settings temp;
  decode(parse(convert(bytes.str())),temp);
  settings=std::move(temp);
  return true;
 }catch(...){
  error=L"Profileinstellungen konnten nicht gelesen werden; vorhandene Datei bleibt erhalten.";
  return false;
 }
}

bool save(const Settings& s,std::wstring& error){
 try{
  CreateDirectoryW(root().c_str(),nullptr);
  std::wstring out=L"{\"Version\":1,\"Active\":"+quote(s.active)+L",\"DetectedAt\":"+quote(s.detectedAt)+L",\"Language\":"+quote(s.language)
    +L",\"ExitAfterLaunch\":"+(s.exitAfterLaunch?L"true":L"false")+L",\"AutomaticUpdates\":"+(s.automaticUpdates?L"true":L"false")
    +L",\"MinimizeTo\":"+quote(s.minimize)+L",\"LauncherMonitorId\":"+quote(s.monitor)+L",\"LauncherCorner\":"+quote(s.corner)+L",\"Programs\":{";
  bool first=true;
  for(const auto& [id,program]:s.programs){
   if(!first)out+=L",";
   first=false;
   out+=quote(id)+L":"+quote(program);
  }
  out+=L"},\"Profiles\":"+encodeProfiles(s.profiles,true)+L"}";
  const auto target=path();
  if(!writeAndReplace(target,target+L".tmp",convert(out),CREATE_ALWAYS))throw std::runtime_error("save");
  return true;
 }catch(...){
  error=L"Profileinstellungen konnten nicht gespeichert werden.";
  return false;
 }
}

bool exportAll(const std::wstring& filename,const Settings& settings,std::wstring& error){
 try{
  if(settings.profiles.empty()||settings.profiles.size()>transferProfileLimit||isSettingsFile(filename))
   throw std::runtime_error("invalid export");
  const auto data=std::wstring(L"{\"Kind\":\"")+transferKind+L"\",\"Version\":1,\"Profiles\":"+encodeProfiles(settings.profiles)+L"}";
  const auto bytes=convert(data);
  if(bytes.size()>transferSizeLimit)throw std::runtime_error("transfer size");
  decodeTransfer(parse(data));
  const auto tmp=filename+L".gcr-"+std::to_wstring(GetCurrentProcessId())+L"-"
    +std::to_wstring(GetCurrentThreadId())+L"-"+std::to_wstring(GetTickCount64())+L".tmp";
  if(!writeAndReplace(filename,tmp,bytes,CREATE_NEW))throw std::runtime_error("export");
  error.clear();
  return true;
 }catch(...){
  error=L"Die Profile konnten nicht exportiert werden.";
  return false;
 }
}

bool importAll(const std::wstring& filename,std::vector<Profile>& imported,std::wstring& error){
 try{
  std::ifstream file(filename.c_str(),std::ios::binary|std::ios::ate);
  const auto size=file.tellg();
  if(size<=0||size>static_cast<std::streamoff>(transferSizeLimit))throw std::runtime_error("transfer size");
  std::string bytes(static_cast<size_t>(size),'\0');
  if(!file.seekg(0)||!file.read(bytes.data(),static_cast<std::streamsize>(size))||file.peek()!=std::char_traits<char>::eof())
   throw std::runtime_error("read transfer");
  auto profiles=decodeTransfer(parse(convert(bytes)));
  imported=std::move(profiles);
  error.clear();
  return true;
 }catch(...){
  error=L"Die Datei konnte nicht gelesen werden oder ist kein gültiger GameCompReady-Profil-Export.";
  return false;
 }
}
}
