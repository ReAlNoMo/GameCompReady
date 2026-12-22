#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
namespace topologyv4 {
struct Display { std::wstring device, identity; bool primary=false; DEVMODEW mode{}; };
struct Journal { std::vector<Display> before, target; };
enum class JournalStatus { Missing, Found, Invalid, Error };
struct Ops {
 std::function<bool(std::vector<Display>&)> enumerate;
 std::function<LONG(const Display&)> test;
 // stage must be equivalent to CDS_UPDATEREGISTRY | CDS_NORESET.
 std::function<LONG(const Display&)> stage;
 std::function<LONG()> commit;
 // Must durably create without overwriting an existing journal.
 std::function<bool(const Journal&)> createJournal;
 std::function<JournalStatus(Journal&)> loadJournal;
 std::function<bool()> deleteJournal;
};
enum class Result { Success, InvalidTopology, ExistingJournal, InvalidJournal, JournalReadFailed, EnumerationFailed, JournalFailed, TestFailed, StageFailedRolledBack, CommitFailedRolledBack, VerifyFailedRolledBack, RollbackFailed, CleanupFailed, RecoverySucceeded, RecoveryFailed };
bool topologyExactlyMatches(const std::vector<Display>& a, const std::vector<Display>& b);
// Every operation is injected: callers must provide durable journal storage and
// system-specific identity enumeration before integration in a real launcher.
Result apply(const std::vector<Display>& target, const Ops& ops);
Result recover(const Ops& ops);
}
