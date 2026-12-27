#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace amdgamecolors {
using Values = std::array<int, 5>; // Temperature, brightness, hue, contrast, saturation.
struct Range { int min=0, max=0, step=0; };
using Limits = std::array<Range, 5>;

struct Snapshot {
    std::wstring identity;
    std::optional<bool> legacyMaster;
    bool temperatureEnabled=false;
    Values values{};
    std::uint32_t controls=0x1f; // One bit per value in the display's color controls.
};

// Keep any automatically acquired Adrenalin window available throughout a transaction.
class Operation {
public:
    Operation();
    ~Operation();
    Operation(const Operation&)=delete;
    Operation& operator=(const Operation&)=delete;
};

bool detect(Values& defaults, Limits& limits);
bool inspect(Snapshot& current, Limits& limits);
bool inspectLegacy(Snapshot& current, Limits& limits);
// This operation can fail after modifying hardware. Persist the original snapshot before calling.
bool apply(const Snapshot& target);
bool applyLegacy(const Snapshot& target);
}
