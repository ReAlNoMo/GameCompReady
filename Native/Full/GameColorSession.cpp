#include "GameColorSession.h"
#include "NvidiaGameColors.h"

#include <windows.h>
#include <objbase.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>

namespace gamecolors {
namespace {
using amdgamecolors::Limits;
using amdgamecolors::Snapshot;
using amdgamecolors::Values;

constexpr char snapshotMagic[] = "GCRCOLR";
constexpr std::size_t identityCapacity = 1024;
constexpr std::uint32_t nvidiaControls=(1u<<2)|(1u<<4);

bool isNvidia(const std::wstring& identity) {
 return identity.rfind(L"nvidia:",0)==0;
}

struct DiskSnapshot {
 char magic[sizeof(snapshotMagic)];
 std::uint32_t version;
 std::uint32_t enabled;
 std::uint32_t temperatureEnabled;
 std::int32_t colors[5];
 wchar_t identity[identityCapacity];
};

struct File {
 explicit File(HANDLE handle): value(handle) {}
 ~File() { if (valid()) CloseHandle(value); }
 File(const File&) = delete;
 File& operator=(const File&) = delete;
 bool valid() const { return value != INVALID_HANDLE_VALUE; }
 HANDLE value;
};

enum class BackupStatus { Missing, Valid, Invalid, Inaccessible };
enum class PublishResult { Published, AlreadyExists, Failed };

bool validIdentity(const std::wstring& identity) {
 return !identity.empty() && identity.size()<identityCapacity
     && identity.find(L'\0')==std::wstring::npos;
}

bool sameState(const Snapshot& a,const Snapshot& b) {
 return a.identity==b.identity && a.values==b.values &&
        a.legacyMaster==b.legacyMaster && a.temperatureEnabled==b.temperatureEnabled && a.controls==b.controls;
}

bool withinLimits(const Values& values,const Limits& limits) {
 for (std::size_t i=0;i<values.size();++i) {
  const auto& range=limits[i];
  const int value=values[i];
  const auto offset=static_cast<std::int64_t>(value)-range.min;
  if (range.step<=0 || value<range.min || value>range.max || offset%range.step) return false;
 }
 return true;
}

bool regularFile(HANDLE handle) {
 BY_HANDLE_FILE_INFORMATION info{};
 return GetFileInformationByHandle(handle,&info) &&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY));
}

BackupStatus readBackup(const File& file,DWORD openError,Snapshot& baseline) {
 if (!file.valid())
  return openError==ERROR_FILE_NOT_FOUND || openError==ERROR_PATH_NOT_FOUND ?
         BackupStatus::Missing : BackupStatus::Inaccessible;
 if (!regularFile(file.value)) return BackupStatus::Invalid;
 LARGE_INTEGER size{};
 DiskSnapshot disk{};
 DWORD bytes=0;
 if (!GetFileSizeEx(file.value,&size) || size.QuadPart!=sizeof(disk) ||
     !ReadFile(file.value,&disk,sizeof(disk),&bytes,nullptr) || bytes!=sizeof(disk) ||
     std::memcmp(disk.magic,snapshotMagic,sizeof(snapshotMagic))!=0 ||
     (disk.version!=1 && disk.version!=2 && disk.version!=3) || disk.temperatureEnabled>1)
  return BackupStatus::Invalid;

 const wchar_t* end=std::find(std::begin(disk.identity),std::end(disk.identity),L'\0');
 if (end==std::end(disk.identity) || end==disk.identity) return BackupStatus::Invalid;
 baseline.identity.assign(static_cast<const wchar_t*>(disk.identity),end);
 if ((disk.version==3)!=isNvidia(baseline.identity)) return BackupStatus::Invalid;
 if (disk.version==3) {
  if (disk.enabled==0||(disk.enabled&~nvidiaControls)||disk.temperatureEnabled) return BackupStatus::Invalid;
  baseline.controls=disk.enabled;
 } else if (disk.enabled>(disk.version==1?1u:0u)) return BackupStatus::Invalid;
 baseline.legacyMaster=disk.version==1?std::optional<bool>(disk.enabled!=0):std::nullopt;
 baseline.temperatureEnabled=disk.temperatureEnabled!=0;
 std::copy(std::begin(disk.colors),std::end(disk.colors),baseline.values.begin());
 return BackupStatus::Valid;
}

bool removeBackup(const File& file) {
 FILE_DISPOSITION_INFO removal{TRUE};
 return SetFileInformationByHandle(file.value,FileDispositionInfo,&removal,sizeof(removal))!=FALSE;
}

PublishResult publishBackup(const std::wstring& path,const Snapshot& baseline) {
 if (!validIdentity(baseline.identity)) return PublishResult::Failed;
 DiskSnapshot disk{};
 std::memcpy(disk.magic,snapshotMagic,sizeof(snapshotMagic));
 if (isNvidia(baseline.identity)) {
  if (!baseline.controls||(baseline.controls&~nvidiaControls)||baseline.temperatureEnabled||baseline.legacyMaster.has_value())
   return PublishResult::Failed;
  disk.version=3;
  disk.enabled=baseline.controls;
 } else {
  disk.version=baseline.legacyMaster.has_value()?1:2;
  disk.enabled=baseline.legacyMaster.value_or(false)?1:0;
 }
 disk.temperatureEnabled=baseline.temperatureEnabled?1:0;
 std::copy(baseline.values.begin(),baseline.values.end(),std::begin(disk.colors));
 std::copy(baseline.identity.begin(),baseline.identity.end(),disk.identity);

 GUID guid{};
 wchar_t suffix[40]{};
 if (FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid,suffix,40)) return PublishResult::Failed;
 const std::wstring temporary=path+suffix+L".tmp";
 bool written=false;
 {
  File file(CreateFileW(temporary.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
                        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
  if (!file.valid()) return PublishResult::Failed;
  DWORD bytes=0;
  written=WriteFile(file.value,&disk,sizeof(disk),&bytes,nullptr) && bytes==sizeof(disk) &&
          FlushFileBuffers(file.value);
  if (!written) removeBackup(file);
 }
 if (!written) return PublishResult::Failed;
 if (MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)) return PublishResult::Published;
 const DWORD error=GetLastError();
 DeleteFileW(temporary.c_str());
 return error==ERROR_ALREADY_EXISTS || error==ERROR_FILE_EXISTS ?
        PublishResult::AlreadyExists : PublishResult::Failed;
}

HANDLE lockSession(const std::wstring& path) {
 if (!std::filesystem::path(path).is_absolute()) return INVALID_HANDLE_VALUE;
 return CreateFileW((path+L".lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
}

HANDLE openBackup(const std::wstring& path) {
 return CreateFileW(path.c_str(),GENERIC_READ|DELETE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
}

bool canRestore(const Snapshot& current,const Limits& limits,const Snapshot& baseline) {
 return current.identity==baseline.identity && current.controls==baseline.controls && withinLimits(baseline.values,limits);
}

bool inspectHardware(const Backend& backend,Snapshot& snapshot,Limits& limits) {
 try { return backend.inspect(snapshot,limits); }
 catch (...) { return false; }
}

bool writeHardware(const Backend& backend,const Snapshot& snapshot) {
 try { return backend.apply(snapshot); }
 catch (...) { return false; }
}

bool restoreChecked(const Backend& backend,const Snapshot& baseline) {
 Snapshot current;
 Limits limits{};
 if (!inspectHardware(backend,current,limits) || !canRestore(current,limits,baseline)) return false;
 if (sameState(current,baseline)) return true;
 return writeHardware(backend,baseline) && inspectHardware(backend,current,limits) && sameState(current,baseline);
}

ApplyResult applyChecked(const Backend& backend,const Snapshot& before,const Snapshot& target,
                         const Snapshot& original) {
 Snapshot current;
 Limits limits{};
 if (!inspectHardware(backend,current,limits) || !sameState(current,before) ||
     !canRestore(current,limits,original) || !withinLimits(target.values,limits))
  return ApplyResult::Unsupported;
 if (writeHardware(backend,target) && inspectHardware(backend,current,limits) && sameState(current,target))
  return ApplyResult::Applied;
 return restoreChecked(backend,before) ? ApplyResult::ApplyFailed : ApplyResult::RollbackFailed;
}

const Backend amdBackend{amdgamecolors::inspect,amdgamecolors::apply};
const Backend nvidiaBackend{nvidiagamecolors::inspect,nvidiagamecolors::apply};
const Backend legacyBackend{amdgamecolors::inspectLegacy,amdgamecolors::applyLegacy};
}

Vendor detect(Values& defaults,Limits& limits) {
 if(amdgamecolors::detect(defaults,limits))return Vendor::AMD;
 if(nvidiagamecolors::detect(defaults,limits))return Vendor::NVIDIA;
 return Vendor::None;
}

ApplyResult apply(const std::wstring& path,const Values& values,Vendor vendor) {
 if(vendor==Vendor::None)return ApplyResult::Unsupported;
 return apply(path,values,vendor==Vendor::NVIDIA?nvidiaBackend:amdBackend);
}

ApplyResult apply(const std::wstring& path,const Values& values,const Backend& backend) {
 const File lock(lockSession(path));
 if (!lock.valid() || !regularFile(lock.value) || !backend.inspect || !backend.apply)
  return ApplyResult::BackupFailure;
 const File existing(openBackup(path));
 const DWORD existingError=existing.valid()?ERROR_SUCCESS:GetLastError();
 Snapshot original;
 const auto status=readBackup(existing,existingError,original);
 if (status!=BackupStatus::Missing && status!=BackupStatus::Valid)
  return ApplyResult::BackupFailure;

 Snapshot before;
 Limits limits{};
 if (!inspectHardware(backend,before,limits) || !validIdentity(before.identity) ||
     !withinLimits(before.values,limits))
  return ApplyResult::Unsupported;
 if (status==BackupStatus::Valid && !canRestore(before,limits,original))
  return ApplyResult::PendingRestore;

 Snapshot target=before;
 for(std::size_t i=0;i<values.size();++i)
  if(before.controls&(1u<<i))target.values[i]=values[i];
 if(!withinLimits(target.values,limits))return ApplyResult::Unsupported;
 if(before.controls&1u)target.temperatureEnabled=before.temperatureEnabled || target.values[0]!=before.values[0];
 if (sameState(before,target)) return ApplyResult::Unchanged;
 if (status==BackupStatus::Valid) {
  // Keep the first desktop snapshot and roll back a failed write to the colors before this attempt.
  return applyChecked(backend,before,target,original);
 }

 const auto published=publishBackup(path,before);
 if (published!=PublishResult::Published)
  return published==PublishResult::AlreadyExists ? ApplyResult::PendingRestore : ApplyResult::BackupFailure;
 const File backup(openBackup(path));
 const DWORD openError=backup.valid()?ERROR_SUCCESS:GetLastError();
 Snapshot persisted;
 if (readBackup(backup,openError,persisted)!=BackupStatus::Valid || !sameState(persisted,before))
  return ApplyResult::BackupFailure;

 const auto result=applyChecked(backend,before,target,persisted);
 if (result==ApplyResult::Applied || result==ApplyResult::RollbackFailed) return result;
 return removeBackup(backup) ? result : ApplyResult::BackupFailure;
}

namespace {
RestoreResult restoreFromBackup(const std::wstring& path,const Backend& amd,const Backend& nvidia,const Backend& legacy) {
 if (!std::filesystem::path(path).is_absolute())
  return RestoreResult::Failed;
 const File lock(lockSession(path));
 if (!lock.valid())
  return GetLastError()==ERROR_PATH_NOT_FOUND ? RestoreResult::NothingSaved : RestoreResult::Failed;
 if (!regularFile(lock.value)) return RestoreResult::Failed;

 const File backup(openBackup(path));
 const DWORD openError=backup.valid()?ERROR_SUCCESS:GetLastError();
 Snapshot baseline;
 const auto status=readBackup(backup,openError,baseline);
 if (status==BackupStatus::Missing) return RestoreResult::NothingSaved;
 if (status!=BackupStatus::Valid)return RestoreResult::Failed;
 const auto& backend=isNvidia(baseline.identity)?nvidia:baseline.legacyMaster.has_value()?legacy:amd;
 return backend.inspect && backend.apply && restoreChecked(backend,baseline) && removeBackup(backup)
     ?RestoreResult::Restored:RestoreResult::Failed;
}
}

RestoreResult restore(const std::wstring& path) {
 amdgamecolors::Operation operation;
 return restoreFromBackup(path,amdBackend,nvidiaBackend,legacyBackend);
}

RestoreResult restore(const std::wstring& path,const Backend& backend) {
 return restoreFromBackup(path,backend,backend,backend);
}
}
