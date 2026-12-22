#pragma once
#include "Programs.h"
#include <functional>
#include <string>
#include <vector>
namespace runner {
enum class Status { Info, Started, AlreadyRunning, Success, Warning, Error };
struct Event { Status status; std::wstring id, message; unsigned long error=0; };
using Callback = std::function<void(const Event&)>;
// Returns false to abort; argument indicates whether CS2 is already running.
using PrepareGame = std::function<bool(bool)>;
struct Options { unsigned acTimeoutMs=30000, gameTimeoutMs=180000, pollMs=250, appTimeoutMs=3000, discordTimeoutMs=90000; bool waitForDiscordWindow=false; };
struct Dependencies {
 std::function<bool(const programs::App&)> running;
 std::function<bool(const programs::App&,unsigned long*)> start;
 std::function<bool()> gameWindowReady;
 std::function<void(unsigned)> sleep;
 std::function<bool()> setGamePriority;
 std::function<bool(const std::wstring&)> fileExists;
 std::function<bool()> discordWindowReady;
 // Invoked after the AC process is detected; must explicitly confirm readiness.
 std::function<bool()> confirmAntiCheatReady{};
};
Dependencies systemDependencies();
bool run(const std::vector<programs::App>& apps, const std::vector<std::wstring>& selected, const Callback& callback, const Options& options={}, const Dependencies& deps=systemDependencies(), const PrepareGame& prepareGame={});
}
