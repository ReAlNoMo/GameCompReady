#include "../Native/Full/DesktopIcons.h"
#include <cassert>
#include <iostream>
int main(){ wchar_t dir[MAX_PATH]{},path[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,dir));assert(GetTempFileNameW(dir,L"c2i",0,path));assert(DeleteFileW(path)); unsigned long error=0;
 std::vector<launcher::DesktopIconPosition> input={{L"One",{12,34}},{L"Zwei",{-12,56}}},output;
 assert(launcher::saveDesktopIcons(path,input,error)); assert(!launcher::saveDesktopIcons(path,input,error));assert(launcher::loadDesktopIcons(path,output,error));assert(output.size()==2&&output[1].point.x==-12&&output[0].name==L"One");HANDLE locked=CreateFileW(path,GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);assert(locked!=INVALID_HANDLE_VALUE);output.clear();assert(launcher::loadDesktopIconsHandle(locked,output,error)&&output.size()==2);assert(launcher::loadDesktopIconsHandle(locked,output,error));CloseHandle(locked);assert(DeleteFileW(path));
 input.push_back({L"oNe",{0,0}});assert(!launcher::saveDesktopIcons(path,input,error));assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
 std::cout << "Icon snapshot roundtrip, no overwrite and duplicate rejection passed\n";
}
