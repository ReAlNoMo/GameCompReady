#include "../Native/Full/Programs.h"
#include <windows.h>
#include <cassert>
#include <filesystem>
#include <fstream>
int main(){using namespace programs;
 auto updater=launchSpec({L"Discord",L"Discord",L"C:\\Users\\x\\Discord\\Update.exe",L"Discord.exe"});assert(updater.arguments==L"--processStart Discord.exe" && updater.show==SW_SHOWNORMAL && updater.workingDirectory==L"C:\\Users\\x\\Discord");
 auto direct=launchSpec({L"Discord",L"Discord",L"C:\\Discord\\app-1\\Discord.exe",L"Discord.exe"});assert(direct.arguments.empty());
 auto dmt=launchSpec({L"DMT",L"DMT",L"C:\\DMT.exe",L"DMT.exe"});assert(dmt.show==SW_HIDE);
 auto cs2=launchSpec({L"CS2",L"CS2",L"C:\\cs2.exe",L"cs2.exe"});assert(cs2.target==L"steam://run/730");
 auto list=catalog();assert(list.size()==20);assert(dependencyId(list[11])==L"Steam" && isGame(list[11]));assert(dependencyId(list[18]).empty() && !isGame(list[18]));assert(dependencyId(list[15])==L"Riot");assert(launchSpec(list[11]).target==L"steam://run/578080");assert(launchSpec(list[14]).target==L"steam://run/2357570");assert(launchSpec(list[15]).target.empty());
 namespace fs=std::filesystem;auto base=fs::temp_directory_path()/(L"gcr-siege-test-"+std::to_wstring(GetCurrentProcessId()));auto dir=base/L"steamapps/common/Siege";fs::create_directories(dir);auto exe=dir/L"RainbowSix.exe";std::ofstream(exe.string()) << "test";App siege{L"Siege",L"Siege",exe.wstring(),L"RainbowSix.exe"};assert(launchSpec(siege).target.empty());assert(!launchSupported(siege));assert(dependencyIds(siege).size()==1);{std::ofstream m((base/L"steamapps/appmanifest_359550.acf").string());m << "\"installdir\" \"Other\"\n";}assert(launchSpec(siege).target.empty());{std::ofstream m((base/L"steamapps/appmanifest_359550.acf").string());m << "\"installdir\" \"Siege\"\n";}assert(launchSpec(siege).target==L"steam://run/359550");assert(launchSupported(siege));assert(dependencyIds(siege).size()==2);
 auto ubisoftDir=base/L"Ubisoft/Siege";fs::create_directories(ubisoftDir);
 auto ubisoftExe=ubisoftDir/L"RainbowSix.exe";std::ofstream(ubisoftExe.string()) << "test";
 // Startup restores the executable path onto a fresh catalog entry.
 auto connectSiege=catalog().at(16);
 connectSiege.path=ubisoftExe.wstring();
 assert(launchSpec(connectSiege,L"").target.empty());
 assert(launchSpec(connectSiege,exe.wstring()).target.empty());
 assert(launchSpec(connectSiege,ubisoftExe.wstring()).target==L"uplay://launch/635/0");
 assert(launchSpec(siege,ubisoftExe.wstring()).target==L"steam://run/359550");
 assert((dependencyIds(connectSiege)==std::vector<std::wstring>{L"Ubisoft"}));
 auto ow=base/L"steamapps/common/Overwatch";fs::create_directories(ow);std::ofstream((ow/L"Overwatch.exe").string()) << "test";assert(steamInstalledGame(base.wstring(),L"2357570",L"Overwatch.exe").empty());{std::ofstream m((base/L"steamapps/appmanifest_2357570.acf").string());m << "\"installdir\" \"Overwatch\"\n";}assert(!steamInstalledGame(base.wstring(),L"2357570",L"Overwatch.exe").empty());assert(steamInstalledGame(base.wstring(),L"2357570",L"_retail_/Overwatch.exe").empty());assert(steamInstalledGame(base.wstring(),L"2357570",L"../Overwatch.exe").empty());fs::remove_all(base);
}
