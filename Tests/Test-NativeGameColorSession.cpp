#include "GameColorSession.h"

#include <windows.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {
using amdgamecolors::Limits;
using amdgamecolors::Snapshot;
using amdgamecolors::Values;

bool exists(const std::wstring& path) {
 return GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES;
}

std::string snapshotBytes(const std::wstring& path) {
 std::ifstream content(std::filesystem::path(path),std::ios::binary);
 assert(content);
 return {std::istreambuf_iterator<char>(content),std::istreambuf_iterator<char>()};
}

struct FakeColors {
 Snapshot current{L"physical-main-display",std::nullopt,false,{6500,0,0,100,100}};
 Limits limits{{{4000,10000,100},{-100,100,1},{-30,30,1},{0,200,1},{0,200,1}}};
 int writes=0;
 int failures=0;
 bool omitTarget=false;
 bool throwOnWrite=false;

 gamecolors::Backend connection() {
  return {
   [&](Snapshot& snapshot,Limits& ranges) {
    snapshot=current;
    ranges=limits;
    return true;
   },
   [&](const Snapshot& target) {
    ++writes;
    if (throwOnWrite) {
     throwOnWrite=false;
     current.values[4]=target.values[4];
     throw std::runtime_error("Partial color change");
    }
    if (failures>0) {
     --failures;
     current.values[4]=target.values[4];
     return false;
    }
    if (!omitTarget) current=target;
    return true;
   }
  };
 }
};
}

int main() {
 using gamecolors::ApplyResult;
 using gamecolors::RestoreResult;
 wchar_t temporary[MAX_PATH]{}, directory[MAX_PATH]{};
 assert(GetTempPathW(MAX_PATH,temporary));
 assert(GetTempFileNameW(temporary,L"gcr",0,directory));
 assert(DeleteFileW(directory) && CreateDirectoryW(directory,nullptr));
 const std::wstring file=std::wstring(directory)+L"\\Colors.snapshot";
 FakeColors device;
 const auto original=device.current;
 const auto backend=device.connection();
 const Values target{7500,17,4,110,128};
 const Values next{8100,1,1,60,80};

 assert(gamecolors::restore(file,backend)==RestoreResult::NothingSaved);
 assert(gamecolors::apply(file,{7550,0,0,100,100},backend)==ApplyResult::Unsupported);
 assert(gamecolors::apply(file,original.values,backend)==ApplyResult::Unchanged);
 assert(device.writes==0 && !exists(file));
 assert(gamecolors::apply(file,target,backend)==ApplyResult::Applied);
 assert(!device.current.legacyMaster && device.current.temperatureEnabled && device.current.values==target);
 assert(exists(file));
 const auto originalBytes=snapshotBytes(file);
 assert(gamecolors::apply(file,next,backend)==ApplyResult::Applied);
 assert(device.writes==2 && device.current.values==next && snapshotBytes(file)==originalBytes);
 assert(gamecolors::apply(file,next,backend)==ApplyResult::Unchanged);
 assert(device.writes==2 && snapshotBytes(file)==originalBytes);

 device.failures=1;
 assert(gamecolors::apply(file,target,backend)==ApplyResult::ApplyFailed);
 assert(device.writes==4 && device.current.values==next && snapshotBytes(file)==originalBytes);

 device.current.identity=L"different-screen";
 assert(gamecolors::apply(file,target,backend)==ApplyResult::PendingRestore);
 assert(gamecolors::restore(file,backend)==RestoreResult::Failed);
 assert(device.writes==4 && snapshotBytes(file)==originalBytes);
 device.current.identity=original.identity;

 assert(gamecolors::restore(file,backend)==RestoreResult::Restored);
 assert(!device.current.legacyMaster && !device.current.temperatureEnabled && device.current.values==original.values);
 assert(!exists(file));

 // An unchanged Kelvin value leaves EDID temperature control untouched.
 assert(gamecolors::apply(file,{6500,17,4,110,128},backend)==ApplyResult::Applied);
 assert(!device.current.temperatureEnabled);
 assert(gamecolors::restore(file,backend)==RestoreResult::Restored);

 // A legacy backup must still carry its original master-switch value.
 device.current.legacyMaster=false;
 assert(gamecolors::apply(file,target,backend)==ApplyResult::Applied);
 device.current.legacyMaster=true;
 assert(gamecolors::restore(file,backend)==RestoreResult::Restored);
 assert(device.current.legacyMaster==false && device.current.values==original.values);
 device.current=original;

 device.failures=1;
 assert(gamecolors::apply(file,target,backend)==ApplyResult::ApplyFailed);
 assert(!device.current.legacyMaster && !exists(file));

 device.throwOnWrite=true;
 assert(gamecolors::apply(file,target,backend)==ApplyResult::ApplyFailed);
 assert(!device.current.legacyMaster && !exists(file));

 device.failures=2;
 assert(gamecolors::apply(file,target,backend)==ApplyResult::RollbackFailed);
 assert(exists(file));
 assert(gamecolors::restore(file,backend)==RestoreResult::Restored);
 assert(!exists(file));
 assert(!device.current.legacyMaster && device.current.values==original.values);

 device.omitTarget=true;
 assert(gamecolors::apply(file,target,backend)==ApplyResult::ApplyFailed);
 assert(!exists(file));
 device.omitTarget=false;

 assert(gamecolors::apply(file,target,backend)==ApplyResult::Applied);
 {
  HANDLE lock=CreateFileW((file+L".lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
                          FILE_ATTRIBUTE_NORMAL,nullptr);
  assert(lock!=INVALID_HANDLE_VALUE);
  assert(gamecolors::restore(file,backend)==RestoreResult::Failed);
  assert(exists(file) && CloseHandle(lock));
 }
 assert(gamecolors::restore(file,backend)==RestoreResult::Restored);

 {
  HANDLE handle=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  assert(handle!=INVALID_HANDLE_VALUE);
  const char malformed='!';
  DWORD written=0;
  assert(WriteFile(handle,&malformed,1,&written,nullptr) && written==1 && CloseHandle(handle));
 }
 const int before=device.writes;
 assert(gamecolors::restore(file,backend)==RestoreResult::Failed);
 assert(gamecolors::apply(file,target,backend)==ApplyResult::BackupFailure);
 assert(device.writes==before && exists(file));
 assert(DeleteFileW(file.c_str()));
 {
  FakeColors nvidia;
  nvidia.current={L"nvidia:fake-adapter|fake-monitor",std::nullopt,false,{0,0,0,0,50},0x10};
  nvidia.limits={{{0,0,1},{0,0,1},{0,0,1},{0,0,1},{0,100,1}}};
  const auto driver=nvidia.connection();
  assert(gamecolors::apply(file,{6500,0,359,100,101},driver)==ApplyResult::Unsupported);
  assert(!exists(file)&&nvidia.writes==0);
  assert(gamecolors::apply(file,{6500,0,359,100,75},driver)==ApplyResult::Applied);
  assert((nvidia.current.values==Values{0,0,0,0,75}));
  assert(nvidia.current.controls==0x10&&!nvidia.current.temperatureEnabled);
  const auto originalNvidiaBytes=snapshotBytes(file);
  assert(gamecolors::apply(file,{6500,0,359,100,65},driver)==ApplyResult::Applied);
  assert((nvidia.current.values==Values{0,0,0,0,65}));
  assert(snapshotBytes(file)==originalNvidiaBytes);
  nvidia.current.controls|=0x04;
  assert(gamecolors::apply(file,{6500,0,0,100,75},driver)==ApplyResult::PendingRestore);
  assert(gamecolors::restore(file,driver)==RestoreResult::Failed&&exists(file));
  nvidia.current.controls=0x10;
  assert(gamecolors::restore(file,driver)==RestoreResult::Restored&&!exists(file));
  assert((nvidia.current.values==Values{0,0,0,0,50}));
 }
 assert(DeleteFileW((file+L".lock").c_str()));
 assert(RemoveDirectoryW(directory));
}
