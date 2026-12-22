#pragma once
#include <string>
#include <vector>
namespace programs {
struct App { std::wstring id, name, path, process; };
struct LaunchSpec { std::wstring target, arguments; int show; std::wstring workingDirectory; };
LaunchSpec launchSpec(const App& app);
std::vector<App> catalog();
std::vector<App> detect();
bool running(const App& app);
bool start(const App& app, unsigned long* error = nullptr);
}
