#pragma once
#include "TopologyV4Production.h"
namespace displayflow {
enum class Pending { Missing, Present, Error };
enum class Outcome { LegacyNeeded, InspectionFailed, RecoveryFailed, RecoveryCompleted, ResetFailed, Restored, InvalidOperations };
struct Result { Outcome outcome=Outcome::InvalidOperations; DWORD error=0; topologyv4::ProductionResult details{}; };
struct Ops { std::function<Pending(DWORD&)> pending; std::function<topologyv4::ProductionResult()> recover, reset; };
Result restore(const Ops& ops);
}
