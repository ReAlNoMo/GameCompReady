#include "../Native/Full/Programs.h"
#include <windows.h>
#include <cassert>
int main(){using namespace programs;
 auto updater=launchSpec({L"Discord",L"Discord",L"C:\\Users\\x\\Discord\\Update.exe",L"Discord.exe"});assert(updater.arguments==L"--processStart Discord.exe" && updater.show==SW_SHOWNORMAL && updater.workingDirectory==L"C:\\Users\\x\\Discord");
 auto direct=launchSpec({L"Discord",L"Discord",L"C:\\Discord\\app-1\\Discord.exe",L"Discord.exe"});assert(direct.arguments.empty());
 auto dmt=launchSpec({L"DMT",L"DMT",L"C:\\DMT.exe",L"DMT.exe"});assert(dmt.show==SW_HIDE);
 auto cs2=launchSpec({L"CS2",L"CS2",L"C:\\cs2.exe",L"cs2.exe"});assert(cs2.target==L"steam://run/730");
}
