#pragma once
#include <string>
#include <vector>

namespace gameaudio {
struct Endpoint { std::wstring id, name; };
struct Inventory { std::vector<Endpoint> endpoints; std::wstring defaultId; };

// Lists active render endpoints. defaultId is the Windows multimedia playback default.
bool enumerate(Inventory& inventory, long& error);
enum class OutputSource { Current, Saved, SavedDisconnected, Unknown };
struct OriginalOutput {
    std::wstring name;
    OutputSource source=OutputSource::Unknown;
};
// Read the saved multimedia default if present, otherwise use the current inventory.
OriginalOutput originalOutput(const Inventory& inventory,const std::wstring& backupPath);
enum class SwitchResult { Applied, Unavailable, Failed, RollbackFailed };
// Sets the system playback default for each Windows role. Capture defaults are outside this operation.
SwitchResult selectOutput(const std::wstring& endpointId,const std::wstring& backupPath,long& error);
enum class RestoreResult { None, Restored, Failed };
RestoreResult restoreOutput(const std::wstring& backupPath,long& error);
}
