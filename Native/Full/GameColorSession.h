#pragma once

#include "AmdGameColors.h"
#include <functional>
#include <string>

namespace gamecolors {
enum class ApplyResult {
 Applied, Unsupported, PendingRestore, BackupFailure, ApplyFailed, RollbackFailed
};
enum class RestoreResult { Restored, NothingSaved, Failed };

struct Backend {
 std::function<bool(amdgamecolors::Snapshot&,amdgamecolors::Limits&)> inspect;
 std::function<bool(const amdgamecolors::Snapshot&)> apply;
};

ApplyResult apply(const std::wstring& fullSnapshotPath,const amdgamecolors::Values& values);
RestoreResult restore(const std::wstring& fullSnapshotPath);
ApplyResult apply(const std::wstring& fullSnapshotPath,const amdgamecolors::Values& values,const Backend& backend);
RestoreResult restore(const std::wstring& fullSnapshotPath,const Backend& backend);
}
