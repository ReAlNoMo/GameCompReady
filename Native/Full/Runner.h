#pragma once
#include "Programs.h"
#include <functional>
#include <string>
#include <vector>
namespace runner {
enum class Status { Info, Started, AlreadyRunning, Success, Warning, Error };
struct Event { Status status; std::wstring id, message; unsigned long error=0; };
using Callback = std::function<void(const Event&)>;
// Returns false to abort; argument indicates whether the selected game is already running.
using PrepareGame = std::function<bool(bool)>;
enum class PriorityState { High, Restored, Exited, Failed };
struct PriorityCheck { PriorityState state; unsigned long error=0; };
using PriorityProbe = std::function<PriorityCheck()>;
struct GamePriorityTarget {
 PriorityProbe verify;
 std::function<bool()> running;
 unsigned long processId=0;
};
struct Options { unsigned acTimeoutMs=30000, gameTimeoutMs=180000, pollMs=250, appTimeoutMs=3000, discordTimeoutMs=90000; bool waitForDiscordWindow=false; };
struct Dependencies {
 std::function<bool(const programs::App&)> running;
 std::function<bool(const programs::App&,unsigned long*)> start;
 std::function<bool()> gameWindowReady;
 std::function<void(unsigned)> sleep;
 std::function<bool(const programs::App&,unsigned long*)> setGamePriority;
 std::function<bool(const std::wstring&)> fileExists;
 std::function<bool()> discordWindowReady;
 // Invoked after the AC process is detected; must explicitly confirm readiness.
 std::function<bool()> confirmAntiCheatReady{};
 std::function<bool(const programs::App&)> gameProcessReady{};
 std::function<GamePriorityTarget()> priorityTarget{};
 std::function<void(const std::wstring&,GamePriorityTarget)> schedulePriorityChecks{};
 // A true result prevents further starts and ends readiness polling.
 std::function<bool()> cancelled{};
};
Dependencies systemDependencies();
bool run(const std::vector<programs::App>& apps, const std::vector<std::wstring>& selected, const Callback& callback, const Options& options={}, const Dependencies& deps=systemDependencies(), const PrepareGame& prepareGame={});
}
