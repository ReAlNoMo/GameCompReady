#pragma once
namespace faceit {
// Read-only best effort. False also means unavailable or indeterminate.
bool connected();
// Times out even if a third-party UI Automation provider stops responding.
bool waitForConnected(unsigned timeoutMs);
}
