#pragma once
#include <string>
#include <vector>
namespace programs {
struct App { std::wstring id, name, path, process; };
struct LaunchSpec { std::wstring target, arguments; int show; std::wstring workingDirectory; };
std::wstring dependencyId(const App& app);
std::vector<std::wstring> dependencyIds(const App& app);
bool isGame(const App& app);
std::wstring steamInstalledGame(const std::wstring& library,const std::wstring& id,const std::wstring& executable);
bool launchSupported(const App& app);
LaunchSpec launchSpec(const App& app);
LaunchSpec launchSpec(const App& app,const std::wstring& registeredUbisoftSiegeExecutable);
std::vector<App> catalog();
std::vector<App> detect();
bool running(const App& app);
bool start(const App& app, unsigned long* error = nullptr);
}
