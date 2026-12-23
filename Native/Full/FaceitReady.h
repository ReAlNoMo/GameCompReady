#pragma once
#include <string>
#include <vector>
#include <functional>
namespace faceit {
enum class Readiness { Unknown, Connected, LoginRequired, Disconnected };
Readiness classify(const std::vector<std::wstring>& labels);
Readiness classifyWindows(const std::vector<std::vector<std::wstring>>& windows);
bool connected();
bool waitForConnected(unsigned timeoutMs);
// Poll until a positive status, cancellation, or process exit; unknown is never ready.
bool waitUntilReady(const std::function<bool()>& cancelled,const std::function<bool()>& running,const std::function<bool()>& probe,const std::function<void()>& pause);
}
