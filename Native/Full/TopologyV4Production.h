#pragma once
#include "TopologyV4Lifecycle.h"
#include "TopologyV4Guard.h"
#include "TopologyV4Finalize.h"
#include "DesktopIcons.h"
namespace topologyv4 {
struct ProductionPaths { std::wstring mutex, snapshot, icons, journal, marker; std::vector<std::wstring> legacy; };
struct ProductionEnvironment { Ops transaction; std::function<bool(std::vector<launcher::DesktopIconPosition>&,long&)> readIcons; std::function<bool(const std::vector<launcher::DesktopIconPosition>&,long&)> restoreIcons; };
struct ProductionResult { GuardStatus guard=GuardStatus::MutexError; LifecycleResult lifecycle=LifecycleResult::TransactionFailed; FinalizeResult finalize=FinalizeResult::InvalidOperations; DWORD error=0; };
enum class ActiveStatus { Active, NotActive, Conflict };
enum class ArchiveStatus { Archived, Blocked, Failed };
ActiveStatus productionAlreadyActive(const ProductionPaths&, const std::vector<Display>& target, const ProductionEnvironment* env=nullptr);
// Call on a COM-initialized STA thread. A successful reset also finalizes verified snapshots.
ProductionResult productionBegin(const ProductionPaths&, const std::vector<Display>& target, const ProductionEnvironment* env=nullptr);
ProductionResult productionReset(const ProductionPaths&, const ProductionEnvironment* env=nullptr);
ProductionResult productionRecover(const ProductionPaths&, const ProductionEnvironment* env=nullptr);
// Preserve an inactive snapshot pair if the full original display topology is already back.
ArchiveStatus productionArchiveInactive(const ProductionPaths&, std::wstring& archive, DWORD& error,
    const ProductionEnvironment* env=nullptr);
}
