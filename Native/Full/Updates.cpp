#include "Updates.h"
#include "Json.h"
#include "VersionInfo.h"
#include <bcrypt.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <wintrust.h>
#include <softpub.h>
#include <array>
#include <cwctype>
#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <string_view>
#include <vector>

#ifndef GCR_UPDATE_PUBLISHER_SHA256
#define GCR_UPDATE_PUBLISHER_SHA256 L""
#endif

namespace updates {
namespace {
constexpr wchar_t assetName[]=L"GameCompReady.exe";
constexpr wchar_t installerName[]=L"GameCompReady-Updater.exe";
constexpr wchar_t apiUrl[]=L"https://api.github.com/repos/ReAlNoMo/GameCompReady/releases/latest";
constexpr uint64_t maxPayload=128ull*1024*1024;
constexpr std::wstring_view stagePrefix=L"GameCompReady.update-";
constexpr std::wstring_view endExe=L".exe";
constexpr std::wstring_view readyPrefix=L"Local\\GameCompReady.Update.";
constexpr std::wstring_view handoffPrefix=L"Local\\GameCompReady.UpdateHandoff.";
constexpr std::wstring_view publisherPin=GCR_UPDATE_PUBLISHER_SHA256;
constexpr std::wstring_view launcherOnlyLabel=L"GameCompReady launcher-only v1";
struct Handle {
 HANDLE value=nullptr;
 explicit Handle(HANDLE h=nullptr):value(h){}
 ~Handle(){close();}
 Handle(const Handle&)=delete;
 Handle& operator=(const Handle&)=delete;
 explicit operator bool()const{return value&&value!=INVALID_HANDLE_VALUE;}
 void close(){if(*this)CloseHandle(value);value=nullptr;}
};
struct HttpClose { void operator()(void* h)const{WinHttpCloseHandle(h);} };
using HttpHandle=std::unique_ptr<void,HttpClose>;
bool hex(wchar_t c){return (c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')||(c>=L'A'&&c<=L'F');}
bool digestText(std::wstring_view value){
 if(value.size()!=64)return false;
 for(wchar_t c:value)if(!hex(c))return false;
 return true;
}
std::wstring asHex(const BYTE* bytes,size_t length){
 constexpr wchar_t digits[]=L"0123456789abcdef";
 std::wstring out(length*2,L'0');
 for(size_t i=0;i<length;++i){out[i*2]=digits[bytes[i]>>4];out[i*2+1]=digits[bytes[i]&15];}
 return out;
}
bool decimal(std::wstring_view text,uint64_t max,uint64_t& number){
 if(text.empty()||(text.size()>1&&text.front()==L'0'))return false;
 number=0;
 for(wchar_t c:text){
  if(c<L'0'||c>L'9')return false;
  unsigned digit=static_cast<unsigned>(c-L'0');
  if(number>max/10||(number==max/10&&digit>max%10))return false;
  number=number*10+digit;
 }
 return true;
}
std::wstring directory(std::wstring_view path){
 const auto slash=path.find_last_of(L"\\/");
 return slash==path.npos?L"":std::wstring(path.substr(0,slash+1));
}
std::wstring imagePath(HANDLE process){
 std::wstring path(32768,L'\0');
 DWORD size=static_cast<DWORD>(path.size());
 if(!QueryFullProcessImageNameW(process,0,path.data(),&size))return L"";
 path.resize(size);
 return path;
}
std::wstring token(){
 GUID id{};
 wchar_t text[40]{};
 if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,text,40))return L"";
 return std::wstring(text+1,36);
}
struct Url { std::wstring host,path; };
std::optional<Url> parseUrl(const std::wstring& url){
 URL_COMPONENTS parts{};
 parts.dwStructSize=sizeof(parts);
 parts.dwHostNameLength=parts.dwUrlPathLength=parts.dwExtraInfoLength=parts.dwUserNameLength=parts.dwPasswordLength=DWORD(-1);
 if(!WinHttpCrackUrl(url.c_str(),static_cast<DWORD>(url.size()),0,&parts)||
    parts.nScheme!=INTERNET_SCHEME_HTTPS||parts.nPort!=443||parts.dwUserNameLength||parts.dwPasswordLength)return {};
 Url parsed{std::wstring(parts.lpszHostName,parts.dwHostNameLength),std::wstring(parts.lpszUrlPath,parts.dwUrlPathLength)};
 if(parts.dwExtraInfoLength)parsed.path.append(parts.lpszExtraInfo,parts.dwExtraInfoLength);
 return parsed;
}
template<class Sink>
bool download(std::wstring url,bool asset,uint64_t cap,Sink&& sink){
 HttpHandle session(WinHttpOpen(L"GameCompReady Updater/1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
  WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
 if(!session||!WinHttpSetTimeouts(session.get(),5000,5000,8000,8000))return false;
 const ULONGLONG deadline=GetTickCount64()+60000;
 for(int hop=0;hop<4;++hop){
  auto target=parseUrl(url);
  if(!target)return false;
  const auto& host=target->host;
  const bool allowed=asset?(host==L"github.com"||host==L"release-assets.githubusercontent.com"||host==L"objects.githubusercontent.com"):host==L"api.github.com";
  if(!allowed)return false;
  HttpHandle connection(WinHttpConnect(session.get(),host.c_str(),443,0));
  if(!connection)return false;
  HttpHandle request(WinHttpOpenRequest(connection.get(),L"GET",target->path.c_str(),nullptr,
   WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
  if(!request)return false;
  DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  const wchar_t* headers=asset?L"Accept: application/octet-stream\r\n":L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28\r\n";
  if(!WinHttpSetOption(request.get(),WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy))||
     !WinHttpSendRequest(request.get(),headers,DWORD(-1),nullptr,0,0,0)||!WinHttpReceiveResponse(request.get(),nullptr))return false;
  DWORD code=0,count=sizeof(code);
  if(!WinHttpQueryHeaders(request.get(),WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
    WINHTTP_HEADER_NAME_BY_INDEX,&code,&count,WINHTTP_NO_HEADER_INDEX))return false;
  if(asset&&(code==301||code==302||code==303||code==307||code==308)){
   wchar_t location[8192]{};
   DWORD bytes=sizeof(location);
   if(!WinHttpQueryHeaders(request.get(),WINHTTP_QUERY_LOCATION,WINHTTP_HEADER_NAME_BY_INDEX,location,&bytes,WINHTTP_NO_HEADER_INDEX))return false;
   url=location;
   continue;
  }
  if(code!=200)return false;
  std::array<char,32768> buffer{};
  uint64_t total=0;
  while(GetTickCount64()<deadline){
   DWORD got=0;
   if(!WinHttpReadData(request.get(),buffer.data(),static_cast<DWORD>(buffer.size()),&got))return false;
   if(!got)return asset?total==cap:total>0;
   if(got>cap-total||!sink(buffer.data(),got))return false;
   total+=got;
  }
  return false;
 }
 return false;
}
std::optional<Version> fileVersion(const std::wstring& path,const wchar_t* originalName){
 DWORD ignore=0;
 DWORD size=GetFileVersionInfoSizeW(path.c_str(),&ignore);
 if(!size||size>1024*1024)return {};
 std::vector<BYTE> bytes(size);
 if(!GetFileVersionInfoW(path.c_str(),0,size,bytes.data()))return {};
 void* raw=nullptr;
 UINT count=0;
 if(!VerQueryValueW(bytes.data(),L"\\StringFileInfo\\040904B0\\OriginalFilename",&raw,&count)||!raw||
    _wcsicmp(static_cast<const wchar_t*>(raw),originalName)!=0)return {};
 if(!VerQueryValueW(bytes.data(),L"\\",&raw,&count)||count<sizeof(VS_FIXEDFILEINFO))return {};
 const auto& v=*static_cast<VS_FIXEDFILEINFO*>(raw);
 if(v.dwSignature!=0xfeef04bd||LOWORD(v.dwFileVersionLS)!=0)return {};
 return Version{HIWORD(v.dwFileVersionMS),LOWORD(v.dwFileVersionMS),HIWORD(v.dwFileVersionLS)};
}
std::wstring hashFile(HANDLE file,uint64_t expected){
 LARGE_INTEGER size{};
 if(!GetFileSizeEx(file,&size)||size.QuadPart<0||static_cast<uint64_t>(size.QuadPart)!=expected)return L"";
 BCRYPT_ALG_HANDLE algorithm=nullptr;
 BCRYPT_HASH_HANDLE hash=nullptr;
 std::array<BYTE,32> bytes{};
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return L"";
 bool ok=BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0)>=0;
 std::array<BYTE,32768> buffer{};
 uint64_t read=0;
 while(ok&&read<expected){
  DWORD count=0;
  ok=ReadFile(file,buffer.data(),static_cast<DWORD>(buffer.size()),&count,nullptr)&&count>0&&
   count<=expected-read&&BCryptHashData(hash,buffer.data(),count,0)>=0;
  read+=count;
 }
 ok=ok&&BCryptFinishHash(hash,bytes.data(),static_cast<ULONG>(bytes.size()),0)>=0;
 if(hash)BCryptDestroyHash(hash);
 BCryptCloseAlgorithmProvider(algorithm,0);
 return ok?asHex(bytes.data(),bytes.size()):L"";
}
bool signedByPublisher(const std::wstring& path,HANDLE file){
 if(!publisherConfigured())return false;
 WINTRUST_FILE_INFO info{};
 info.cbStruct=sizeof(info);
 info.pcwszFilePath=path.c_str();
 info.hFile=file;
 WINTRUST_DATA data{};
 data.cbStruct=sizeof(data);
 data.dwUIChoice=WTD_UI_NONE;
 data.fdwRevocationChecks=WTD_REVOKE_WHOLECHAIN;
 data.dwUnionChoice=WTD_CHOICE_FILE;
 data.pFile=&info;
 data.dwStateAction=WTD_STATEACTION_VERIFY;
 // WTD_DISABLE_MD2_MD4 is absent from some MinGW headers.
 constexpr DWORD disableLegacyHashes=0x2000;
 data.dwProvFlags=WTD_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT|disableLegacyHashes;
 GUID action=WINTRUST_ACTION_GENERIC_VERIFY_V2;
 const auto noWindow=reinterpret_cast<HWND>(INVALID_HANDLE_VALUE);
 LONG verified=WinVerifyTrust(noWindow,&action,&data);
 bool pinned=false;
 if(verified==ERROR_SUCCESS){
  HMODULE trust=GetModuleHandleW(L"wintrust.dll");
  if(trust){
   const auto stateAddress=GetProcAddress(trust,"WTHelperProvDataFromStateData");
   const auto signerAddress=GetProcAddress(trust,"WTHelperGetProvSignerFromChain");
   decltype(&WTHelperProvDataFromStateData) state=nullptr;
   decltype(&WTHelperGetProvSignerFromChain) signer=nullptr;
   static_assert(sizeof(state)==sizeof(stateAddress)&&sizeof(signer)==sizeof(signerAddress));
   std::memcpy(&state,&stateAddress,sizeof(state));
   std::memcpy(&signer,&signerAddress,sizeof(signer));
   auto* provider=state?state(data.hWVTStateData):nullptr;
   auto* chain=provider&&signer?signer(provider,0,FALSE,0):nullptr;
   if(chain&&chain->csCertChain&&chain->pasCertChain[0].pCert){
    std::array<BYTE,32> hash{};
    DWORD count=static_cast<DWORD>(hash.size());
    pinned=CertGetCertificateContextProperty(chain->pasCertChain[0].pCert,CERT_SHA256_HASH_PROP_ID,hash.data(),&count)&&
     count==hash.size()&&_wcsicmp(asHex(hash.data(),hash.size()).c_str(),publisherPin.data())==0;
   }
  }
 }
 data.dwStateAction=WTD_STATEACTION_CLOSE;
 WinVerifyTrust(noWindow,&action,&data);
 return pinned;
}
bool regularFile(HANDLE handle){
 BY_HANDLE_FILE_INFORMATION info{};
 return GetFileInformationByHandle(handle,&info)&&
  !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY));
}
bool verifyLocked(const std::wstring& path,HANDLE file,const Release& release){
 if(!release.size||release.size>maxPayload||!digestText(release.digest)||!publisherConfigured()||!regularFile(file))return false;
 auto digest=hashFile(file,release.size);
 LARGE_INTEGER start{};
 return _wcsicmp(digest.c_str(),release.digest.c_str())==0&&SetFilePointerEx(file,start,nullptr,FILE_BEGIN)&&
  fileVersion(path,assetName)==release.version&&signedByPublisher(path,file);
}
bool renameVerifiedFile(HANDLE file,const std::wstring& target){
 const DWORD nameBytes=static_cast<DWORD>(target.size()*sizeof(wchar_t));
 const DWORD size=static_cast<DWORD>(offsetof(FILE_RENAME_INFO,FileName))+nameBytes+sizeof(wchar_t);
 std::vector<std::max_align_t> buffer((size+sizeof(std::max_align_t)-1)/sizeof(std::max_align_t));
 auto* rename=reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
 rename->ReplaceIfExists=TRUE;
 rename->RootDirectory=nullptr;
 rename->FileNameLength=nameBytes;
 std::memcpy(rename->FileName,target.c_str(),nameBytes+sizeof(wchar_t));
 return SetFileInformationByHandle(file,FileRenameInfo,rename,size)!=FALSE;
}
bool startProcess(const std::wstring& path,std::wstring args,PROCESS_INFORMATION& process,DWORD flags=0){
 std::wstring command=L"\""+path+L"\""+(args.empty()?L"":L" "+args);
 STARTUPINFOW startup{};
 startup.cb=sizeof(startup);
 return CreateProcessW(path.c_str(),command.data(),nullptr,nullptr,FALSE,flags,nullptr,directory(path).c_str(),&startup,&process)!=FALSE;
}
void restart(const std::wstring& target){
 PROCESS_INFORMATION proc{};
 if(startProcess(target,L"",proc)){CloseHandle(proc.hThread);CloseHandle(proc.hProcess);}
}
}
std::optional<Version> parseVersion(const std::wstring& text){
 const std::wstring_view view(text);
 size_t start=!text.empty()&&text.front()==L'v'?1:0;
 Version result{};
 for(size_t i=0;i<result.size();++i){
  auto end=view.find(L'.',start);
  if((i==2)!=(end==view.npos))return {};
  uint64_t value=0;
  if(!decimal(view.substr(start,end==view.npos?view.size()-start:end-start),65535,value))return {};
  result[i]=static_cast<unsigned>(value);
  if(end!=view.npos)start=end+1;
 }
 return result;
}
std::wstring versionText(const Version& v){
 return std::to_wstring(v[0])+L"."+std::to_wstring(v[1])+L"."+std::to_wstring(v[2]);
}
Check parseRelease(const std::string& data,const Version& installed){
 try{
  auto content=json::convert(data);
  json::Parser parser{content};
  auto root=parser.value();
  parser.ws();
  if(root.type!=L'o'||parser.p!=content.size())return {};
  auto tag=json::text(root,L"tag_name");
  auto version=parseVersion(tag);
  const auto& draft=json::get(root,L"draft");
  const auto& prerelease=json::get(root,L"prerelease");
  const auto& assets=json::get(root,L"assets");
  if(!version||tag!=L"v"+versionText(*version)||draft.type!=L'b'||draft.b||prerelease.type!=L'b'||prerelease.b||assets.type!=L'a')return {};
  if(*version<=installed)return {Status::Current,{}};
  Release release{*version,L"",0};
  bool found=false;
  for(const auto& asset:assets.a){
   if(json::text(asset,L"name")!=assetName)continue;
   if(found)return {};
   found=true;
   auto digest=json::text(asset,L"digest");
   const auto& size=json::get(asset,L"size");
   if(json::text(asset,L"label")!=launcherOnlyLabel)return {Status::Manual,release};
   if(json::text(asset,L"state")!=L"uploaded"||digest.rfind(L"sha256:",0)!=0||
      !digestText(std::wstring_view(digest).substr(7))||size.type!=L'd'||
      !decimal(size.s,maxPayload,release.size)||!release.size)return {};
   release.digest=digest.substr(7);
  }
  return {found?Status::Available:Status::Manual,release};
 }catch(...){return {};}
}
Check check(){
 std::string body;
 if(!download(apiUrl,false,1024*1024,[&](const char* chunk,DWORD length){body.append(chunk,length);return true;}))return {};
 auto installed=parseVersion(json::convert(CS2_PRODUCT_VERSION_TEXT));
 if(!installed)return {};
 Check result=parseRelease(body,*installed);
 if(result.status==Status::Available&&!publisherConfigured())result.status=Status::Manual;
 return result;
}
bool publisherConfigured(){return digestText(publisherPin);}
bool validStageName(const std::wstring& name){
 if(name.size()!=stagePrefix.size()+36+endExe.size()||name.rfind(stagePrefix,0)!=0||
    std::wstring_view(name).substr(name.size()-endExe.size())!=endExe)return false;
 auto id=std::wstring_view(name).substr(stagePrefix.size(),36);
 for(size_t i=0;i<id.size();++i){
  if(i==8||i==13||i==18||i==23){if(id[i]!=L'-')return false;}
  else if(!hex(id[i]))return false;
 }
 return true;
}
bool verifyPayload(const std::wstring& path,const Release& release){
 Handle file(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
  FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
 return file&&verifyLocked(path,file.value,release);
}
std::optional<std::wstring> stage(const Release& release){
 if(!publisherConfigured()||!digestText(release.digest)||!release.size||release.size>maxPayload)return {};
 auto folder=directory(imagePath(GetCurrentProcess()));
 auto id=token();
 if(folder.empty()||id.empty())return {};
 std::wstring name=std::wstring(stagePrefix)+id+std::wstring(endExe);
 auto path=folder+name;
 bool complete=false;
 {
  Handle file(CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
  if(!file)return {};
  std::wstring url=L"https://github.com/ReAlNoMo/GameCompReady/releases/download/v"+versionText(release.version)+L"/"+assetName;
  complete=download(url,true,release.size,[&](const char* chunk,DWORD length){
   DWORD written=0;
   return WriteFile(file.value,chunk,length,&written,nullptr)&&written==length;
  })&&FlushFileBuffers(file.value);
 }
 if(complete&&verifyPayload(path,release))return name;
 DeleteFileW(path.c_str());
 return {};
}
bool launchInstaller(const std::wstring& name,const Release& release,bool english){
 if(!validStageName(name))return false;
 auto folder=directory(imagePath(GetCurrentProcess()));
 if(folder.empty())return false;
 const auto id=token();
 if(id.empty())return false;
 const auto handoff=std::wstring(handoffPrefix)+id;
 Handle event(CreateEventW(nullptr,TRUE,FALSE,handoff.c_str()));
 Handle commit(CreateEventW(nullptr,TRUE,FALSE,(handoff+L".commit").c_str()));
 if(!event||!commit)return false;
 const auto args=std::to_wstring(GetCurrentProcessId())+L" "+name+L" "+versionText(release.version)+L" "+
  release.digest+L" "+std::to_wstring(release.size)+(english?L" en ":L" de ")+handoff;
 const auto helperPath=folder+installerName;
 Handle helper(CreateFileW(helperPath.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
  FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
 if(!helper||!regularFile(helper.value)||!fileVersion(helperPath,installerName)||!signedByPublisher(helperPath,helper.value))return false;
 PROCESS_INFORMATION process{};
 if(!startProcess(helperPath,args,process))return false;
 Handle child(process.hProcess),thread(process.hThread);
 HANDLE handles[]={event.value,child.value};
 return WaitForMultipleObjects(2,handles,FALSE,3000)==WAIT_OBJECT_0&&SetEvent(commit.value);
}
void signalReady(const std::wstring& name){
 if(name.rfind(readyPrefix,0)!=0||name.size()!=readyPrefix.size()+36)return;
 Handle event(OpenEventW(EVENT_MODIFY_STATE,FALSE,name.c_str()));
 if(event)SetEvent(event.value);
}
void discard(const std::wstring& staged){
 const auto folder=directory(imagePath(GetCurrentProcess()));
 if(!folder.empty()&&validStageName(staged))DeleteFileW((folder+staged).c_str());
}
namespace {
bool installVerified(const std::wstring& target,const std::wstring& candidate,Handle& file,const std::wstring& id,bool english,bool restartOld){
 const auto backup=target+L".rollback-"+id+L".exe";
 bool backedUp=CopyFileW(target.c_str(),backup.c_str(),TRUE)!=FALSE;
 if(backedUp){
  Handle saved(CreateFileW(backup.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
   FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
  backedUp=saved&&regularFile(saved.value)&&FlushFileBuffers(saved.value);
  if(!backedUp){saved.close();DeleteFileW(backup.c_str());}
 }
 if(!backedUp){
  file.close();
  DeleteFileW(candidate.c_str());
  if(restartOld)restart(target);
  return false;
 }
 if(!renameVerifiedFile(file.value,target)){
  file.close();
  DeleteFileW(candidate.c_str());
  DeleteFileW(backup.c_str());
  if(restartOld)restart(target);
  return false;
 }
 file.close();
 auto eventName=std::wstring(readyPrefix)+id;
 Handle event(CreateEventW(nullptr,TRUE,FALSE,eventName.c_str()));
 PROCESS_INFORMATION proc{};
 if(event&&startProcess(target,L"--update-ready "+eventName,proc)){
  Handle child(proc.hProcess),thread(proc.hThread);
  HANDLE handles[]={event.value,child.value};
  if(WaitForMultipleObjects(2,handles,FALSE,15000)==WAIT_OBJECT_0&&WaitForSingleObject(child.value,0)==WAIT_TIMEOUT){
   DeleteFileW(backup.c_str());
   return true;
  }
  if(WaitForSingleObject(child.value,0)==WAIT_TIMEOUT){
   if(!TerminateProcess(child.value,1)||WaitForSingleObject(child.value,5000)!=WAIT_OBJECT_0){
    const auto message=(english?L"The new process could not be stopped. Previous executable:\n":
     L"Der neue Prozess konnte nicht beendet werden. Vorherige EXE:\n")+backup;
    MessageBoxW(nullptr,message.c_str(),L"GameCompReady",MB_OK|MB_ICONERROR);
    return false;
   }
  }
 }
 if(!MoveFileExW(backup.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
  const auto message=(english?L"Automatic rollback failed. Previous executable:\n":L"Automatische Wiederherstellung fehlgeschlagen. Vorherige EXE:\n")+backup;
  MessageBoxW(nullptr,message.c_str(),L"GameCompReady",MB_OK|MB_ICONERROR);
  return false;
 }
 if(restartOld)restart(target);
 return false;
}
}
bool runInstaller(DWORD parentId,const std::wstring& staged,const Release& release,bool english,const std::wstring& handoff){
 if(!validStageName(staged)||handoff.rfind(handoffPrefix,0)!=0||handoff.size()!=handoffPrefix.size()+36)return false;
 Handle accepted(OpenEventW(EVENT_MODIFY_STATE,FALSE,handoff.c_str()));
 Handle commit(OpenEventW(SYNCHRONIZE,FALSE,(handoff+L".commit").c_str()));
 if(!accepted||!commit)return false;
 Handle parent(OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,parentId));
 if(!parent)return false;
 auto target=imagePath(parent.value);
 auto folder=directory(imagePath(GetCurrentProcess()));
 auto installed=fileVersion(target,assetName);
 if(target.empty()||folder.empty()||_wcsicmp(directory(target).c_str(),folder.c_str())!=0||!installed||*installed>=release.version)return false;
 auto candidate=folder+staged;
 auto id=token();
 if(id.empty()||!SetEvent(accepted.value)||WaitForSingleObject(commit.value,4000)!=WAIT_OBJECT_0||
    WaitForSingleObject(parent.value,30000)!=WAIT_OBJECT_0)return false;
 {
  Handle old(CreateFileW(target.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
   FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
  if(!old||!regularFile(old.value)||fileVersion(target,assetName)!=installed||!signedByPublisher(target,old.value)){
   DeleteFileW(candidate.c_str());
   return false;
  }
 }
 Handle file(CreateFileW(candidate.c_str(),GENERIC_READ|DELETE,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
  OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
 if(!file||!verifyLocked(candidate,file.value,release)){
  file.close();
  DeleteFileW(candidate.c_str());
  restart(target);
  return false;
 }
 return installVerified(target,candidate,file,id,english,true);
}
#ifdef GCR_UPDATE_TESTING
bool testInstall(const std::wstring& target,const std::wstring& candidate){
 Handle file(CreateFileW(candidate.c_str(),GENERIC_READ|DELETE,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
  OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
 return file&&installVerified(target,candidate,file,token(),true,false);
}
#endif
}
