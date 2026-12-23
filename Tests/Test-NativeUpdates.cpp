#include "Updates.h"
#include <shellapi.h>
#include <cassert>
#include <fstream>
#include <filesystem>

namespace fs=std::filesystem;
int main(){
 int argc=0;
 wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 assert(argv);
 if(argc==3&&wcscmp(argv[1],L"--update-ready")==0){
  updates::signalReady(argv[2]);
  LocalFree(argv);
  Sleep(500);
  return 0;
 }
 LocalFree(argv);
 using updates::Status;
 const updates::Version installed{1,15,0};
 const auto digest=std::string(64,'a');
 const auto asset=R"({"name":"GameCompReady.exe","label":"GameCompReady launcher-only v1","state":"uploaded","size":827,"digest":"sha256:)"+digest+"\"}";
 auto release=[](const std::string& tag,const std::string& assets){
  return R"({"tag_name":")"+tag+R"(","draft":false,"prerelease":false,"assets":[)"+assets+"]}";
 };
 assert(updates::parseRelease(release("v1.15.0",asset),installed).status==Status::Current);
 assert(updates::parseRelease(release("v1.14.9",asset),installed).status==Status::Current);
 assert(updates::parseRelease(release("v1.15.1",""),installed).status==Status::Manual);
 assert(updates::parseRelease(release("v1.15.1",asset+","+asset),installed).status==Status::Failed);
 assert(updates::parseRelease(release("v1.15.1-rc.1",asset),installed).status==Status::Failed);
 assert(updates::parseRelease(release("v01.15.1",asset),installed).status==Status::Failed);
 assert(updates::parseRelease(release("v1.15.1",asset)+" trailing",installed).status==Status::Failed);
 assert(updates::parseRelease(release("v1.15.1",asset).replace(1,0,"\"assets\":[],"),
  installed).status==Status::Failed);
 const auto available=updates::parseRelease(release("v1.15.1",asset),installed);
 assert(available.status==Status::Available&&available.release.size==827&&
  available.release.digest==std::wstring(64,L'a'));
 assert(!updates::publisherConfigured());
 assert(updates::validStageName(L"GameCompReady.update-e8d69ae4-2a7b-4cec-9686-694949a17939.exe"));
 assert(!updates::validStageName(L"../GameCompReady.update-e8d69ae4-2a7b-4cec-9686-694949a17939.exe"));

 wchar_t path[MAX_PATH]{}, temp[MAX_PATH]{}, unique[MAX_PATH]{};
 assert(GetModuleFileNameW(nullptr,path,MAX_PATH));
 assert(GetTempPathW(MAX_PATH,temp)&&GetTempFileNameW(temp,L"gcr",0,unique));
 assert(DeleteFileW(unique)&&CreateDirectoryW(unique,nullptr));
 const fs::path directory(unique),target=directory/L"launcher.exe",candidate=directory/L"candidate.exe";
 std::ofstream(target,std::ios::binary)<<"old launcher";
 std::ofstream(candidate,std::ios::binary)<<"invalid executable";
 assert(!updates::verifyPayload(path,available.release));
 assert(!updates::testInstall(target.wstring(),candidate.wstring()));
 std::ifstream previous(target,std::ios::binary);
 assert(std::string(std::istreambuf_iterator<char>(previous),{})=="old launcher");
 previous.close();
 fs::copy_file(path,candidate);
 assert(updates::testInstall(target.wstring(),candidate.wstring()));
 assert(fs::file_size(target)==fs::file_size(path));
 Sleep(700);
 assert(fs::remove_all(directory)==2);
}
