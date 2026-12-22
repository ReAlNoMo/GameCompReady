#include "../Native/Full/DisplayState.h"
#include "../Native/Full/Display.h"
#include <windows.h>
#include <iostream>
#include <string>
int main() {
 wchar_t parent[MAX_PATH]{}; wchar_t unique[MAX_PATH]{};
 if(!GetTempPathW(MAX_PATH,parent) || !GetTempFileNameW(parent,L"c2i",0,unique)) {std::cerr<<"Temporary path unavailable\n";return 1;}
 if(!DeleteFileW(unique) || !CreateDirectoryW(unique,nullptr)) {std::cerr<<"Temporary directory creation failed\n";return 1;}
 const std::wstring directory=unique, snapshot=directory+L"\\snapshot.bin";
 launcher::SavedDisplayState state{}; DWORD error=0;
 bool mode=launcher::currentPrimaryMode(state.mode,state.device);
 bool saved=mode && launcher::saveDisplayState(snapshot,state,error)==launcher::SaveDisplayResult::Saved;
 bool valid=saved && launcher::validateDisplayRestore(snapshot,error);
 bool removed=(!saved || DeleteFileW(snapshot.c_str())!=FALSE) && RemoveDirectoryW(directory.c_str())!=FALSE;
 if(!mode || !saved || !valid || !removed) {std::cerr<<"Live read-only identity smoke failed; error="<<error<<" mode="<<mode<<" saved="<<saved<<" valid="<<valid<<" cleanup="<<removed<<"\n";return 1;}
 std::cout<<"Live identity and original snapshot validated without display changes; temporary data removed\n";
}
