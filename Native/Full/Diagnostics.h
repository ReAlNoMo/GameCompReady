#pragma once
#include "Programs.h"
#include <string>
#include <vector>
namespace diagnostics {
struct Event { std::wstring component, code; unsigned long systemError=0; std::wstring utc{}; };
struct Context { std::wstring launcherVersion; std::vector<std::wstring> selected; std::vector<programs::App> apps; std::vector<Event> events; int gameWidth=0,gameHeight=0,gameHz=0; bool hasRestoreSnapshot=false; bool restoreSnapshotKnown=true; std::wstring persistentLogPath{}; };
// Writes only on explicit call; report deliberately excludes account names, paths, IPs, logs and credentials.
bool exportJson(const std::wstring& filename,const Context& context,unsigned long* error=nullptr);
// Persist only allowlisted event text and component identifiers; maximum 256 KiB.
bool appendEvent(const std::wstring& filename,const Event& event,unsigned long* error=nullptr);
std::vector<Event> readPersistentEvents(const std::wstring& filename);
}
