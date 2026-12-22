#pragma once
#include <windows.h>
#include <string>
namespace elevationguard {
enum class Result { Allowed, Elevated, Unknown };
inline Result classify(bool queried, bool elevated) { return !queried ? Result::Unknown : elevated ? Result::Elevated : Result::Allowed; }
inline Result current() { HANDLE token=nullptr; if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token)) return Result::Unknown; TOKEN_ELEVATION elevation{}; DWORD size=0; bool ok=GetTokenInformation(token,TokenElevation,&elevation,sizeof(elevation),&size)!=FALSE && size>=sizeof(elevation); CloseHandle(token); return classify(ok,elevation.TokenIsElevated!=0); }
inline std::wstring message(Result result,bool english) { if(result==Result::Elevated) return english ? L"Start the launcher without administrator rights. No selected apps were started." : L"Bitte den Launcher ohne Administratorrechte starten. Es wurden keine ausgewählten Programme gestartet."; return english ? L"Administrator status could not be checked. No selected apps were started." : L"Die Administratorrechte konnten nicht geprüft werden. Es wurden keine ausgewählten Programme gestartet."; }
}
