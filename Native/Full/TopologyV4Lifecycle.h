#pragma once
#include "DisplayTopologyV4.h"
namespace topologyv4 {
enum class SnapshotStatus { Missing, Found, Invalid, Error };
struct LifecycleOps {
 Ops transaction;
 // Legacy V3 or PowerShell snapshot presence must block all V4 mutations.
 std::function<bool()> legacyExists;
 // Found/invalid/error all block mutation; finalize valid marker separately.
 std::function<SnapshotStatus()> finalMarkerStatus;
 std::function<SnapshotStatus(std::vector<Display>&)> loadSnapshot;
 std::function<bool(const std::vector<Display>&)> createSnapshot;
 // Snapshot creation must be durable and never replace an existing file.
 std::function<SnapshotStatus()> iconSnapshotStatus;
 std::function<bool()> createIconSnapshot;
 std::function<bool()> deleteIconSnapshot;
 std::function<bool()> restoreIcons;
 std::function<bool()> deleteSnapshot;
};
enum class LifecycleResult { Success, RestoredSnapshotsRetained, RecoverySucceededResetRequired, NoPendingRecovery, LegacyConflict, PendingFinalization, FinalMarkerInvalid, FinalMarkerReadError, SnapshotExists, SnapshotMissing, SnapshotInvalid, SnapshotReadError, IconSnapshotExists, IconSnapshotInvalid, IconSnapshotReadError, IconSnapshotCreateFailed, EnumerationFailed, SnapshotCreateFailed, PendingJournal, JournalInvalid, JournalReadError, TransactionFailed, IconRestoreFailed, SnapshotCleanupFailed, RecoveryFailed };
LifecycleResult beginSession(const std::vector<Display>& target,const LifecycleOps& ops);
LifecycleResult resetSession(const LifecycleOps& ops);
LifecycleResult recoverSession(const LifecycleOps& ops);
}
