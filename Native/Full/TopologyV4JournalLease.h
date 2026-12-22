#pragma once
#include "TopologyV4Storage.h"
namespace topologyv4 {
// Exclusive, no-reparse lease. The caller must also hold the session mutex.
// create keeps the exact newly created file open until remove or destruction.
class JournalLease {
public:
 JournalLease()=default; ~JournalLease();
 JournalLease(const JournalLease&)=delete; JournalLease& operator=(const JournalLease&)=delete;
 bool create(const std::wstring& path, const Journal& journal, DWORD& error);
 LoadResult read(Journal& journal, DWORD& error);
 LoadResult open(const std::wstring& path, Journal& journal, DWORD& error);
 bool remove(DWORD& error);
private:
 HANDLE file_=INVALID_HANDLE_VALUE;
};
}
