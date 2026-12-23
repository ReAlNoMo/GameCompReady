#include "GameResolution.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <locale>
#include <regex>
#include <sstream>

namespace fs=std::filesystem;
namespace gameresolution {
namespace {
constexpr size_t maxConfigSize=1024*1024;

std::string value(const std::string& content,const std::string& key,bool fractional=false){
 std::regex setting("(?:^|[\r\n])[ \t]*(?:\""+key+"\"|"+key+")(?:[ \t]*=[ \t]*|[ \t]+)([^\r\n]*)",std::regex_constants::icase);
 const std::string number=fractional?"[0-9]+(?:\\.[0-9]+)?":"[0-9]+";
 const std::regex valid("[ \t]*(?:\"("+number+")\"|("+number+"))[ \t]*");
 std::smatch match;
 std::string result;
 for(auto begin=content.cbegin();std::regex_search(begin,content.cend(),match,setting);begin=match.suffix().first){
  auto raw=match[1].str();
  std::smatch parsed;
  if(!std::regex_match(raw,parsed,valid))return {};
  auto found=parsed[1].matched?parsed[1].str():parsed[2].str();
  if(!result.empty()&&result!=found)return {};
  result=found;
 }
 return result;
}

double refreshRate(const std::string& raw){
 if(raw.empty() || raw.size()>16)return 0;
 std::istringstream input(raw);
 input.imbue(std::locale::classic());
 double rate=0;
 return input>>rate && rate>1 && rate<=10000?rate:0;
}

unsigned num(const std::string& value){
 if(value.empty()||value.size()>5)return 0;
 return static_cast<unsigned>(std::stoul(value));
}

fs::path known(REFKNOWNFOLDERID id){
 PWSTR out=nullptr;
 fs::path path;
 if(SUCCEEDED(SHGetKnownFolderPath(id,0,nullptr,&out))&&out)path=out;
 CoTaskMemFree(out);
 return path;
}

Result read(const std::wstring& game,const fs::path& path){
 std::error_code error;
 auto size=fs::file_size(path,error);
 if(error)return {};
 if(size>maxConfigSize)return {Status::Invalid};
 std::ifstream input(path,std::ios::binary);
 if(!input)return {};
 std::string data(static_cast<size_t>(size)+1,'\0');
 input.read(data.data(),static_cast<std::streamsize>(data.size()));
 if(input.bad() || static_cast<size_t>(input.gcount())!=size)return {Status::Invalid};
 data.resize(static_cast<size_t>(size));
 return parse(game,data);
}

Result readUnique(const std::wstring& game,const fs::path& root,std::initializer_list<fs::path> names){
 if(root.empty())return {};
 fs::path found;
 std::error_code scanError;
 for(fs::directory_iterator it(root,scanError),end;!scanError&&it!=end;it.increment(scanError)){
  std::error_code entryError;
  if(!it->is_directory(entryError)){
   if(entryError)return {Status::Invalid};
   continue;
  }
  for(const auto& name:names){
   const auto path=it->path()/name;
   if(!fs::is_regular_file(path,entryError)){
    if(entryError && entryError!=std::errc::no_such_file_or_directory &&
       entryError!=std::errc::not_a_directory)return {Status::Invalid};
    continue;
   }
   if(!found.empty())return {Status::Ambiguous};
   found=path;
  }
 }
 if(scanError && scanError!=std::errc::no_such_file_or_directory)return {Status::Invalid};
 return found.empty()?Result{}:read(game,found);
}
}

Result parse(const std::wstring& game,const std::string& content){
 if(content.size()>maxConfigSize)return {Status::Invalid};
 const auto data=content.compare(0,3,"\xEF\xBB\xBF")==0?content.substr(3):content;
 std::string x,y;
 double hz=0;
 bool safe=false;
 if(game==L"PUBG"||game==L"Valorant"){
  x=value(data,"ResolutionSizeX");
  y=value(data,"ResolutionSizeY");
  safe=value(data,"FullscreenMode")=="0";
 }else if(game==L"Apex"){
  x=value(data,"setting\\.defaultres");
  y=value(data,"setting\\.defaultresheight");
  safe=value(data,"setting\\.fullscreen")=="1" && value(data,"setting\\.nowindowborder")=="0";
 }else if(game==L"Overwatch"){
  x=value(data,"FullScreenWidth");
  y=value(data,"FullScreenHeight");
  hz=refreshRate(value(data,"FullScreenRefresh",true));
 }else if(game==L"Siege"){
  x=value(data,"ResolutionWidth");
  y=value(data,"ResolutionHeight");
  hz=refreshRate(value(data,"RefreshRate",true));
 }else{
  return {Status::Unsupported};
 }
 unsigned w=num(x),h=num(y);
 if(w<320||h<200||w>16384||h>16384)return {Status::Invalid};
 return {Status::Found,w,h,hz,safe};
}

Result detect(const std::wstring& game){
 if(game==L"PUBG"||game==L"Valorant"){
  auto local=known(FOLDERID_LocalAppData);
  if(local.empty())return {};
  if(game==L"PUBG")return read(game,local/L"TslGame/Saved/Config/WindowsNoEditor/GameUserSettings.ini");
  return readUnique(game,local/L"VALORANT/Saved/Config",
    {L"Windows/GameUserSettings.ini",L"WindowsClient/GameUserSettings.ini"});
 }
 if(game==L"Apex"){
  auto root=known(FOLDERID_SavedGames);
  return root.empty()?Result{}:read(game,root/L"Respawn/Apex/local/videoconfig.txt");
 }
 if(game==L"Overwatch"||game==L"Siege"){
  auto root=known(FOLDERID_Documents);
  if(root.empty())return {};
  if(game==L"Overwatch")return read(game,root/L"Overwatch/Settings/Settings_v0.ini");
  return readUnique(game,root/L"My Games/Rainbow Six - Siege",{L"GameSettings.ini"});
 }
 return {Status::Unsupported};
}
}
