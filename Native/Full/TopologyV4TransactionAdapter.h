#pragma once
#include "DisplayTopologyV4.h"
#include "TopologyV4JournalLease.h"
namespace topologyv4 {
// Caller holds the session mutex during every use. Adapter must outlive Ops.
class TransactionAdapter {
public:
 explicit TransactionAdapter(std::wstring journalPath);
 Ops ops();
 DWORD error() const { return error_; }
private:
 std::wstring path_; JournalLease lease_; bool held_=false; DWORD error_=0;
};
}
