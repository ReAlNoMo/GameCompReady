#pragma once
#include "DisplayTopologyV4.h"
namespace topologyv4 {
enum class LoadResult { Found, Missing, Invalid, Error };
// Exclusive publication: an existing file is never replaced.
bool writeJournalNew(const std::wstring& path, const Journal& journal, DWORD& error);
// Exclusive caller-owned temporary regular-file handle; truncates, writes and flushes.
bool writeJournalHandle(HANDLE file, const Journal& journal, DWORD& error);
LoadResult readJournal(const std::wstring& path, Journal& journal, DWORD& error);
LoadResult readJournalHandle(HANDLE file, Journal& journal, DWORD& error);
bool writeSnapshotNew(const std::wstring& path, const std::vector<Display>& displays, DWORD& error);
LoadResult readSnapshot(const std::wstring& path, std::vector<Display>& displays, DWORD& error);
// Caller owns a regular-file HANDLE opened for reading and held without write/delete sharing.
LoadResult readSnapshotHandle(HANDLE file, std::vector<Display>& displays, DWORD& error);
}
