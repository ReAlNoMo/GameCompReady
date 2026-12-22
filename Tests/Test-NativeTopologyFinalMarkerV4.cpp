#include "../Native/Full/TopologyV4FinalMarker.h"
#include <cassert>
using namespace topologyv4;
int main(){wchar_t dir[MAX_PATH]{},path[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,dir));assert(GetTempFileNameW(dir,L"v4m",0,path));assert(DeleteFileW(path));DWORD error=0;FinalMarker expected{{1,0,1},{1,0,2}},read{};FileIdentity id{};assert(createFinalMarkerNew(path,expected,error));MarkerLease lease;assert(openFinalMarkerLease(path,lease,read,id,error)==MarkerRead::Found);assert(read.display.low==1&&read.icons.low==2);assert(!DeleteFileW(path));assert(deleteLeasedFinalMarker(lease,error));assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);assert(openFinalMarkerLease(path,lease,read,id,error)==MarkerRead::Missing);}
