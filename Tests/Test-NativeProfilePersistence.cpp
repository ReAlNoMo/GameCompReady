#define CS2_NATIVE_TESTING
#include "../Native/Full/Profile.cpp"
#include <cassert>
int main(){
 wchar_t tmp[MAX_PATH]{},folder[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,tmp));assert(GetTempFileNameW(tmp,L"csp",0,folder));assert(DeleteFileW(folder));assert(CreateDirectoryW(folder,nullptr));assert(SetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PROFILE_DIR",folder));
 profiles::Settings input;input.active=L"Zwei";input.language=L"en";input.minimize=L"Tray";input.monitor=L"monitor-id";input.corner=L"BottomRight";input.detectedAt=L"2026-01-01T00:00:00Z";input.programs[L"Steam"]=L"C:\\Games\\Steam\\steam.exe";input.profiles={{L"Eins",{L"CS2",L"Steam"},true},{L"Zwei",{L"Discord",L"AntiCheat"},false}};std::wstring error;assert(profiles::save(input,error));
 profiles::Settings loaded;assert(profiles::load(loaded,error));assert(loaded.active==L"Zwei"&&loaded.language==L"en"&&loaded.minimize==L"Tray"&&loaded.monitor==L"monitor-id"&&loaded.corner==L"BottomRight"&&loaded.detectedAt==input.detectedAt&&loaded.programs==input.programs);assert(loaded.profiles.size()==2&&loaded.profiles[0].apps==input.profiles[0].apps&&loaded.profiles[1].apps==input.profiles[1].apps&&!loaded.profiles[1].applyResolution);
 loaded.active=L"Eins";loaded.language=L"de";loaded.profiles.erase(loaded.profiles.begin()+1);assert(profiles::save(loaded,error));profiles::Settings second;assert(profiles::load(second,error));assert(second.active==L"Eins"&&second.language==L"de"&&second.profiles.size()==1&&second.profiles[0].apps==input.profiles[0].apps);
 assert(DeleteFileW(profiles::path().c_str()));assert(SetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PROFILE_DIR",nullptr));assert(RemoveDirectoryW(folder));
}
