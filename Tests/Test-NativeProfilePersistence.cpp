#define CS2_NATIVE_TESTING
#include "../Native/Full/Profile.cpp"
#include <cassert>
int main(){
 wchar_t tmp[MAX_PATH]{},folder[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,tmp));assert(GetTempFileNameW(tmp,L"csp",0,folder));assert(DeleteFileW(folder));assert(CreateDirectoryW(folder,nullptr));assert(SetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PROFILE_DIR",folder));
 profiles::Settings input;input.active=L"Zwei";input.language=L"en";input.minimize=L"Tray";input.exitAfterLaunch=true;input.automaticUpdates=true;input.monitor=L"monitor-id";input.corner=L"BottomRight";input.detectedAt=L"2026-01-01T00:00:00Z";input.programs[L"Steam"]=L"C:\\Games\\Steam\\steam.exe";input.profiles={{L"Eins",{L"CS2",L"Steam"},true},{L"Zwei",{L"Discord",L"AntiCheat"},false}};profiles::setResolutionEnabled(input.profiles[1],L"PUBG",true);input.profiles[1].gameColors[L"PUBG"]={true,{6500,-5,2,110,140}};input.profiles[1].nvidiaGameColors[L"PUBG"]={true,{0,0,25,0,80}};input.profiles[1].audioOutput=L"{local-device-id}";std::wstring error;assert(profiles::save(input,error));
 profiles::Settings loaded;assert(profiles::load(loaded,error));assert(loaded.active==L"Zwei"&&loaded.language==L"en"&&loaded.minimize==L"Tray"&&loaded.exitAfterLaunch&&loaded.automaticUpdates&&loaded.monitor==L"monitor-id"&&loaded.corner==L"BottomRight"&&loaded.detectedAt==input.detectedAt&&loaded.programs==input.programs);assert(profiles::resolutionEnabled(loaded.profiles[1],L"PUBG"));assert(loaded.profiles[0].gameColors.empty());assert(loaded.profiles[1].gameColors.at(L"PUBG").enabled);assert(loaded.profiles[1].gameColors.at(L"PUBG").values==input.profiles[1].gameColors.at(L"PUBG").values);assert(!profiles::resolutionEnabled(loaded.profiles[1],L"CS2"));assert(!profiles::resolutionEnabled(loaded.profiles[1],L"Apex"));assert(loaded.profiles.size()==2&&loaded.profiles[0].apps==input.profiles[0].apps&&loaded.profiles[1].apps==input.profiles[1].apps&&!loaded.profiles[1].applyResolution);
 assert(loaded.profiles[0].audioOutput.empty()&&loaded.profiles[1].audioOutput==input.profiles[1].audioOutput);
 const auto archive=std::wstring(folder)+L"\\profiles.json";
 assert(!profiles::exportAll(profiles::path(),loaded,error));
 assert(profiles::exportAll(archive,loaded,error));
 std::vector<profiles::Profile> transferred;
 assert(profiles::importAll(archive,transferred,error));
 assert(transferred.size()==2&&transferred[0].name==L"Eins"&&transferred[1].name==L"Zwei");
 assert(transferred[1].apps==loaded.profiles[1].apps);
 assert(profiles::resolutionEnabled(transferred[1],L"PUBG"));
 assert(transferred[1].gameColors.at(L"PUBG").values==loaded.profiles[1].gameColors.at(L"PUBG").values);
 assert(transferred[0].nvidiaGameColors.empty());
 assert(transferred[1].nvidiaGameColors.at(L"PUBG").values==input.profiles[1].nvidiaGameColors.at(L"PUBG").values);
 assert(transferred[1].audioOutput.empty());
 assert(!profiles::importAll(profiles::path(),transferred,error)&&transferred.size()==2);
 assert(DeleteFileW(archive.c_str()));
 loaded.active=L"Eins";loaded.language=L"de";loaded.profiles.erase(loaded.profiles.begin()+1);assert(profiles::save(loaded,error));profiles::Settings second;assert(profiles::load(second,error));assert(second.active==L"Eins"&&second.language==L"de"&&second.exitAfterLaunch&&second.automaticUpdates&&second.minimize==L"Tray"&&second.profiles.size()==1&&second.profiles[0].apps==input.profiles[0].apps);
 assert(DeleteFileW(profiles::path().c_str()));assert(SetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PROFILE_DIR",nullptr));assert(RemoveDirectoryW(folder));
}
