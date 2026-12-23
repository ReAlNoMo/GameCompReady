#include "../Native/Full/Diagnostics.h"
#include <windows.h>
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
namespace programs { bool running(const App&) { return false; } }
int main() {
 wchar_t folder[MAX_PATH]{}; assert(GetTempPathW(MAX_PATH,folder)); wchar_t path[MAX_PATH]{}; assert(GetTempFileNameW(folder,L"c2d",0,path)); assert(DeleteFileW(path));
 const std::wstring log=std::wstring(path)+L".jsonl"; unsigned long appendError=0;assert(diagnostics::appendEvent(log,{L"CS2",L"Could not start",42},&appendError));assert(diagnostics::appendEvent(log,{L"sensitive-user",L"secret-token",3},&appendError));assert(diagnostics::appendEvent(log,{L"CS2",L"AmbiguousSteamUsers",ERROR_NOT_FOUND},&appendError));assert(diagnostics::appendEvent(log,{L"Display",L"Display preparation failed",ERROR_NOT_SUPPORTED},&appendError));assert(diagnostics::appendEvent(log,{L"Display",L"Display guard failure 1",5},&appendError));assert(diagnostics::appendEvent(log,{L"Display",L"Display lifecycle failure 12",6},&appendError));assert(diagnostics::appendEvent(log,{L"Display",L"Display finalize failure 9",7},&appendError));auto events=diagnostics::readPersistentEvents(log);assert(events.size()==7 && events[0].code==L"Could_not_start" && !events[0].utc.empty() && events[1].component==L"Other" && events[1].code==L"Other" && events[2].code==L"AmbiguousSteamUsers" && events[3].code==L"Display_preparation_failed" && events[4].code==L"Display_guard_failure_1" && events[5].code==L"Display_lifecycle_failure_12" && events[6].code==L"Display_finalize_failure_9");
 diagnostics::Context c; c.launcherVersion=L"1.0"; c.restoreSnapshotKnown=false; c.persistentLogPath=log;c.apps.push_back({L"CS2",L"Test",L"C:\\private-user-xyz\\absent.exe",L"test.exe"}); wchar_t system[MAX_PATH]{}; assert(GetSystemDirectoryW(system,MAX_PATH)); c.apps.push_back({L"Known",L"Test",std::wstring(system)+L"\\kernel32.dll",L"unused"}); c.events.push_back({L"CS2",L"Could not start",42});
 c.events.push_back({L"private-component",L"private-event-secret",0});
 c.events.push_back({L"Launcher",L"Update failed",0});
 assert(diagnostics::appendEvent(log,{L"Siege",L"Could not start game",5}));
 const auto updated=diagnostics::readPersistentEvents(log);
 assert(updated.back().component==L"Siege"&&updated.back().code==L"Could_not_start_game");
 unsigned long error=0; assert(diagnostics::exportJson(path,c,&error)); std::ifstream in(path,std::ios::binary); std::string json((std::istreambuf_iterator<char>(in)),{}); in.close();
 assert(json.find("\"restoreSnapshotPresent\": null")!=std::string::npos); assert(json.find("\"hvciRunning\": ")!=std::string::npos); if(json.find("\"modeAvailable\":true")!=std::string::npos) { assert(json.find("\"orientation\":")!=std::string::npos); assert(json.find("\"bitsPerPixel\":")!=std::string::npos); }
 assert(json.find("private-user-xyz")==std::string::npos); assert(json.find("sensitive-user")==std::string::npos);assert(json.find("private-component")==std::string::npos);assert(json.find("private-event-secret")==std::string::npos);assert(json.find("Update_failed")!=std::string::npos); assert(json.find("secret-token")==std::string::npos); assert(json.find("\"persistentEvents\"")!=std::string::npos); assert(json.find("absent.exe")==std::string::npos); assert(json.find("kernel32.dll")==std::string::npos); assert(json.find("\"fileAvailable\":false")!=std::string::npos); assert(json.find("\"fileAvailable\":true")!=std::string::npos); assert(json.find("\"fileError\":")!=std::string::npos); assert(json.find("\"pathCategory\":\"other\"")!=std::string::npos); assert(json.find("\"code\":\"Could_not_start\"")!=std::string::npos); assert(json.find("\"systemError\":42")!=std::string::npos); assert(DeleteFileW(path));assert(DeleteFileW(log.c_str()));
}
