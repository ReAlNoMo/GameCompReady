#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellscalingapi.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <cstring>
#include <string>
#include <thread>
#include <memory>
#include <map>
#include <vector>
#include "Display.h"
#include "DisplayState.h"
#include "DisplayController.h"
#include "TopologyV4Production.h"
#include "TopologyV4Storage.h"
#include "TopologyV4Windows.h"
#include "TopologyV4Plan.h"
#include "DisplayFlow.h"
#include "AsyncUiRequest.h"
#include "DesktopIcons.h"
#include "Gui.h"
#include "Profile.h"
#include "ElevationGuard.h"
#include "Programs.h"
#include "VideoMode.h"
#include "Shortcuts.h"
#include "SettingsDialog.h"
#include "Runner.h"
#include "Tray.h"
#include "Translation.h"
#include "Diagnostics.h"
#include "WindowPlacement.h"
#include "WindowSnapshot.h"
#include "FaceitReady.h"
#include "LauncherGeometry.h"
#include "VersionInfo.h"
#define CS2_WIDEN_INNER(value) L##value
#define CS2_WIDEN(value) CS2_WIDEN_INNER(value)

namespace {
constexpr wchar_t windowClass[] = L"MiniScripts.CS2Launcher.NativeFull.Draft";
constexpr COLORREF background = RGB(17, 19, 22);
HBRUSH backgroundBrush = nullptr;
HFONT titleFont = nullptr;
gui::View view;
profiles::Settings settings;
std::vector<programs::App> apps;
std::vector<diagnostics::Event> diagnosticEvents;
std::vector<std::wstring> runningSelection;
std::map<std::wstring, runner::Status> appResults;
bool settingsReadable = true;
bool runInProgress = false;
bool scanInProgress = false;
bool pendingRestore = false;
bool gameWindowReady = false;
bool gameHeadingShown = false;
bool simulatedRun = false;
unsigned long lastDisplayError = 0;
bool trayVisible = false;
HICON launcherIcon = nullptr;
UINT taskbarCreatedMessage = 0;
void showStatus(const std::wstring& text) { view.status(translation::text(text, settings.language == L"en")); }
constexpr UINT runEventMessage = WM_APP + 20;
constexpr UINT runFinishedMessage = WM_APP + 21;
constexpr UINT prepareGameMessage = WM_APP + 22;
constexpr UINT externalRestoreMessage = WM_APP + 23;
constexpr UINT scanStartMessage = WM_APP + 24;
constexpr UINT scanDoneMessage = WM_APP + 25;
constexpr UINT confirmAntiCheatMessage = WM_APP + 26;
struct ScanResult { std::vector<programs::App> apps; bool ok = false; };

std::wstring diagnosticLogPath() {
    auto path = profiles::path();
    return path.substr(0, path.find_last_of(L"\\/")) + L"\\NativeEvents.jsonl";
}
void recordDiagnostic(const diagnostics::Event& event) {
    constexpr size_t maxSessionEvents = 1000;
    if (diagnosticEvents.size() >= maxSessionEvents) diagnosticEvents.erase(diagnosticEvents.begin());
    diagnosticEvents.push_back(event);
    bool written = false;
    try {
        auto path = diagnosticLogPath();
        auto folder = path.substr(0, path.find_last_of(L"\\/"));
        CreateDirectoryW(folder.c_str(), nullptr);
        unsigned long error = 0;
        written = diagnostics::appendEvent(path, event, &error);
    } catch (...) {}
    if (!written)
        view.log(translation::text(L"Das lokale Fehlerprotokoll konnte nicht geschrieben werden.", settings.language == L"en"));
}

launcher::DisplayControllerPaths displayPaths() {
    std::wstring profilePath = profiles::path();
    auto separator = profilePath.find_last_of(L"\\/");
    std::wstring folder = profilePath.substr(0, separator);
    return {folder + L"\\NativeDisplayBeforeGaming.bin", folder + L"\\NativeIconPositions.bin", folder + L"\\DisplayBeforeGaming.json"};
}
topologyv4::ProductionPaths displayPathsV4() {
    auto old = displayPaths(); auto slash = old.display.find_last_of(L"\\/"); auto folder = old.display.substr(0, slash);
    return {L"Local\\CS2LauncherDisplayV4", folder + L"\\NativeDisplayV4.bin", folder + L"\\NativeIconsV4.bin", folder + L"\\NativeJournalV4.bin", folder + L"\\NativeFinalizeV4.bin", {old.display, old.icons, old.display + L".gaming", old.legacy}};
}
displayflow::Pending inspectV4(const topologyv4::ProductionPaths& p, DWORD& error) {
    bool present=false; error=ERROR_SUCCESS;
    for (const auto& path : {p.snapshot,p.icons,p.journal,p.marker}) {
        if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) present=true;
        else { DWORD e=GetLastError(); if(e!=ERROR_FILE_NOT_FOUND && e!=ERROR_PATH_NOT_FOUND) { error=e; return displayflow::Pending::Error; } }
    }
    return present?displayflow::Pending::Present:displayflow::Pending::Missing;
}
void displayStatus(const wchar_t* de, const wchar_t* en) { view.status(settings.language == L"en" ? en : de); }
void reportV4Failure(const topologyv4::ProductionResult& result, bool finalize) {
    const bool guard = result.guard != topologyv4::GuardStatus::Ready;
    const wchar_t* code = guard ? L"Display guard failure" : finalize ? L"Display finalize failure" : L"Display lifecycle failure";
    unsigned number = guard ? static_cast<unsigned>(result.guard) : finalize ? static_cast<unsigned>(result.finalize) : static_cast<unsigned>(result.lifecycle);
    recordDiagnostic({L"Display", std::wstring(code) + L" " + std::to_wstring(number), result.error});
    std::wstring message = settings.language == L"en" ? L"Display restore or preparation blocked; backups retained. " : L"Anzeigevorbereitung oder Wiederherstellung blockiert; Sicherungen bleiben erhalten. ";
    message += guard ? L"Guard" : finalize ? L"Finalize" : L"Lifecycle";
    message += L" " + std::to_wstring(number);
    if (result.error) message += L" / Windows " + std::to_wstring(result.error);
    view.status(message); view.log(message, logview::Kind::Error);
}
launcher::DisplayControllerOps displayOperations(const launcher::DisplayControllerPaths& paths, unsigned width, unsigned height, unsigned hz) {
    launcher::DisplayControllerOps ops;
    ops.exists = [](const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; };
    ops.saveDisplay = [paths]() {
        launcher::SavedDisplayState saved{};
        DWORD error = 0;
        if (!launcher::currentPrimaryMode(saved.mode, saved.device)) { lastDisplayError = GetLastError(); return false; }
        if (launcher::saveDisplayState(paths.display, saved, error) != launcher::SaveDisplayResult::Saved) { lastDisplayError = error; return false; }
        return true;
    };
    ops.saveIcons = [paths]() {
        std::vector<launcher::DesktopIconPosition> icons;
        long error = 0;
        unsigned long fileError = 0;
        if (!launcher::readDesktopIcons(icons, error)) { lastDisplayError = static_cast<unsigned long>(error); return false; }
        if (!launcher::saveDesktopIcons(paths.icons, icons, fileError)) { lastDisplayError = fileError; return false; }
        return true;
    };
    ops.applyMode = [paths, width, height, hz]() {
        LONG result = 0;
        DWORD error = 0;
        if (!launcher::applyPrimaryMode(width, height, hz, result)) { lastDisplayError = static_cast<unsigned long>(result); return false; }
        if (launcher::saveGamingTopology(paths.display, error) != launcher::SaveDisplayResult::Saved) { lastDisplayError = error; return false; }
        return true;
    };
    ops.restoreDisplay = [paths]() { LONG result = 0; DWORD error = 0; bool ok = launcher::restoreDisplayState(paths.display, result, error); if (!ok) lastDisplayError = error ? error : static_cast<unsigned long>(result); return ok; };
    ops.restoreIcons = [paths]() {
        std::vector<launcher::DesktopIconPosition> icons;
        unsigned long fileError = 0;
        long error = 0;
        if (!launcher::loadDesktopIcons(paths.icons, icons, fileError)) { lastDisplayError = fileError; return false; }
        if (!launcher::restoreDesktopIcons(icons, error)) { lastDisplayError = static_cast<unsigned long>(error); return false; }
        return true;
    };
    ops.removeIcons = [paths]() { if (!DeleteFileW(paths.icons.c_str())) { lastDisplayError = GetLastError(); return false; } return true; };
    return ops;
}

void loadPrograms() {
    apps = programs::catalog();
    for (auto& app : apps) {
        auto found = settings.programs.find(app.id);
        if (found != settings.programs.end()) app.path = found->second;
    }
}
void startScan(HWND window) {
    if (scanInProgress || runInProgress) return;
    scanInProgress = true;
    for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language}) EnableWindow(GetDlgItem(window, id), FALSE);
    for (size_t i = 0; i < apps.size(); ++i) EnableWindow(GetDlgItem(window, gui::AppFirst + static_cast<int>(i)), FALSE);
    showStatus(L"Installierte Programme werden gesucht …");
    try {
        std::thread([window]() {
            std::unique_ptr<ScanResult> result;
            try {
                result = std::make_unique<ScanResult>();
#ifdef CS2_NATIVE_TESTING
                wchar_t delay[16]{};
                if (GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_SCAN_DELAY_MS", delay, 16)) {
                    unsigned long ms = wcstoul(delay, nullptr, 10);
                    Sleep(static_cast<DWORD>(std::min<unsigned long>(ms, 10000)));
                }
#endif
#ifdef CS2_NATIVE_TESTING
                wchar_t failScan[2]{};
                if (!(GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_FAIL_SCAN", failScan, 2) == 1 && failScan[0] == L'1'))
#endif
                { result->apps = programs::detect(); result->ok = true; }
            } catch (...) {}
            auto raw = result.release();
            if (!PostMessageW(window, scanDoneMessage, 0, reinterpret_cast<LPARAM>(raw))) {
                delete raw;
                DWORD_PTR ignored = 0;
                SendMessageTimeoutW(window, scanDoneMessage, 0, 0, SMTO_ABORTIFHUNG, 1000, &ignored);
            }
        }).detach();
    } catch (...) {
        SendMessageW(window, scanDoneMessage, 0, 0);
    }
}
bool saveScanResult(const std::vector<programs::App>& found, std::wstring& error) {
    auto updated = settings;
    updated.programs.clear();
    for (const auto& app : found) updated.programs[app.id] = app.path;
    SYSTEMTIME now{}; GetSystemTime(&now);
    wchar_t timestamp[32]{};
    swprintf(timestamp, std::size(timestamp), L"%04u-%02u-%02uT%02u:%02u:%02uZ",
             now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
    updated.detectedAt = timestamp;
    if (!settingsReadable || !profiles::save(updated, error)) return false;
    settings = std::move(updated); return true;
}

profiles::Profile* activeProfile() {
    for (auto& profile : settings.profiles) if (profile.name == settings.active) return &profile;
    return nullptr;
}
void refreshView() {
    auto* profile = activeProfile();
    if (!profile) return;
    std::vector<std::wstring> names;
    for (const auto& p : settings.profiles) names.push_back(p.name);
    view.setProfiles(names, settings.active);
    std::vector<gui::App> items;
    for (const auto& app : apps) {
        bool selected = std::find(profile->apps.begin(), profile->apps.end(), app.id) != profile->apps.end();
        items.push_back({app.name, !app.path.empty() || programs::running(app), selected, app.path});
    }
    view.setApps(items);
    view.setApplyResolution(profile->applyResolution);
    auto cs2 = std::find_if(apps.begin(), apps.end(), [](const programs::App& a) { return a.id == L"CS2"; });
    auto steam = std::find_if(apps.begin(), apps.end(), [](const programs::App& a) { return a.id == L"Steam"; });
    if (cs2 != apps.end() && steam != apps.end() &&
        std::find(profile->apps.begin(), profile->apps.end(), L"CS2") != profile->apps.end())
        view.setAppState(static_cast<size_t>(std::distance(apps.begin(), steam)), true, false);
    DEVMODEW mode{};
    std::wstring device;
    std::wstring original = translation::text(L"Nicht erkannt", settings.language == L"en");
    launcher::SavedDisplayState saved{};
    DWORD displayError = 0;
    bool originalSaved = launcher::loadDisplayState(displayPaths().display, saved, displayError);
    std::vector<topologyv4::Display> originalTopology;
    if (topologyv4::readSnapshot(displayPathsV4().snapshot, originalTopology, displayError) == topologyv4::LoadResult::Found) {
        auto primary = std::find_if(originalTopology.begin(), originalTopology.end(), [](const topologyv4::Display& d) { return d.primary; });
        if (primary != originalTopology.end()) { mode = primary->mode; originalSaved = true; }
    } else if (originalSaved) mode = saved.mode;
    if (!originalSaved) launcher::currentPrimaryMode(mode, device);
    if (mode.dmPelsWidth && mode.dmPelsHeight)
        original = std::to_wstring(mode.dmPelsWidth) + L" × " + std::to_wstring(mode.dmPelsHeight) + L" · " + std::to_wstring(mode.dmDisplayFrequency) + L" Hz";
    std::wstring game = translation::text(L"Nicht erkannt", settings.language == L"en");
    for (const auto& app : apps) if (app.id == L"Steam" && !app.path.empty()) {
        auto slash = app.path.find_last_of(L"\\/");
        std::wstring state;
        auto video = launcher::detectVideoMode(app.path.substr(0, slash), state);
        if (video) {
            game = std::to_wstring(video->width) + L" × " + std::to_wstring(video->height);
            if (video->hertz) game += L" · " + std::to_wstring(static_cast<int>(*video->hertz + 0.5)) + L" Hz";
        }
        break;
    }
    view.setResolution(game, original, originalSaved);
}
void captureSelection() {
    auto* profile = activeProfile();
    if (!profile) return;
    profile->apps.clear();
    profile->applyResolution = view.applyResolution();
    for (int i : view.selectedApps()) if (i >= 0 && static_cast<size_t>(i) < apps.size()) profile->apps.push_back(apps[static_cast<size_t>(i)].id);
    if (std::find(profile->apps.begin(), profile->apps.end(), L"CS2") != profile->apps.end() &&
        std::find(profile->apps.begin(), profile->apps.end(), L"Steam") == profile->apps.end()) profile->apps.push_back(L"Steam");
}
void saveSelection() {
    if (!settingsReadable) { showStatus(L"Einstellungen konnten nicht gelesen werden; Speichern ist gesperrt."); return; }
    captureSelection();
    std::wstring error;
    if (!profiles::save(settings, error)) showStatus(error);
    else showStatus(L"Profil gespeichert");
}

bool prepareDisplayForGame(bool alreadyRunning) {
    lastDisplayError = 0;
    recordDiagnostic({L"Display", L"Display preparation started", 0});
    if (alreadyRunning) { recordDiagnostic({L"Display", L"Display preparation skipped", 0}); view.log(translation::text(L"CS2 läuft bereits; die Anzeige bleibt unverändert.", settings.language == L"en")); return true; }
    auto steam = std::find_if(apps.begin(), apps.end(), [](const programs::App& a) { return a.id == L"Steam"; });
    if (steam == apps.end() || steam->path.empty()) { recordDiagnostic({L"Display", L"Display preparation failed", ERROR_FILE_NOT_FOUND}); showStatus(L"Steam wurde nicht erkannt."); return false; }
    std::wstring state;
    auto video = launcher::detectVideoMode(steam->path.substr(0, steam->path.find_last_of(L"\\/")), state);
    DEVMODEW current{}; std::wstring device;
    if (!video) {
        recordDiagnostic({L"CS2", state, ERROR_NOT_FOUND});
        recordDiagnostic({L"Display", L"Display preparation failed", ERROR_NOT_FOUND});
        showStatus(state == L"AmbiguousSteamUsers" ? L"Mehrere Steam-Konten gefunden. Melde dich im gewünschten Konto an und starte CS2 einmal." : L"CS2-Auflösung nicht gefunden. Starte CS2 einmal über das gewünschte Steam-Konto.");
        return false;
    }
    if (!launcher::currentPrimaryMode(current, device)) { recordDiagnostic({L"Display", L"Display preparation failed", ERROR_NOT_FOUND}); showStatus(L"CS2-Auflösung oder Hauptmonitor konnte nicht eindeutig ermittelt werden."); return false; }
    auto paths = displayPaths();
    DEVMODEW selectedMode{};
    launcher::RefreshStrategy strategy{};
    if (!launcher::selectPrimaryMode(video->width, video->height, video->hertz.value_or(0.0), selectedMode, strategy)) {
        recordDiagnostic({L"Display", L"Display preparation failed", ERROR_NOT_SUPPORTED});
        showStatus(L"Die CS2-Auflösung wird vom Hauptmonitor nicht unterstützt.");
        return false;
    }
    unsigned hz = selectedMode.dmDisplayFrequency;
    if (strategy != launcher::RefreshStrategy::SavedRefreshRate)
        view.log(translation::text(L"Unterstützte Bildwiederholrate gewählt:", settings.language == L"en") + L" " + std::to_wstring(hz) + L" Hz");
    auto v4 = displayPathsV4();
    std::vector<topologyv4::Display> target;
    DWORD snapshotError = 0;
    auto snapshotState = topologyv4::readSnapshot(v4.snapshot, target, snapshotError);
    if (snapshotState == topologyv4::LoadResult::Found) {
        auto definitelyMissing=[](const std::wstring& path) { if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return false; DWORD e=GetLastError(); return e==ERROR_FILE_NOT_FOUND || e==ERROR_PATH_NOT_FOUND; };
        if (definitelyMissing(v4.icons) && definitelyMissing(v4.journal) && definitelyMissing(v4.marker)) {
            auto recovery=topologyv4::productionRecover(v4);
            if(recovery.guard==topologyv4::GuardStatus::Ready && recovery.lifecycle==topologyv4::LifecycleResult::Success && definitelyMissing(v4.snapshot))
                return prepareDisplayForGame(alreadyRunning);
            recordDiagnostic({L"Display", L"Display preparation failed", recovery.error});
            displayStatus(L"Unvollständige Anzeigesicherung bleibt erhalten; bitte Monitorzustand prüfen.", L"Incomplete display backup retained; check the display state.");
            return false;
        }
    }
    if (snapshotState == topologyv4::LoadResult::Missing) {
        if (!topologyv4::enumerateWindows(target)) { recordDiagnostic({L"Display", L"Display preparation failed", ERROR_NOT_FOUND}); displayStatus(L"Monitore konnten nicht sicher ermittelt werden.", L"Could not safely detect the displays."); return false; }
    } else if (snapshotState != topologyv4::LoadResult::Found) {
        recordDiagnostic({L"Display", L"Display preparation failed", snapshotError}); displayStatus(L"Anzeigesicherung ist beschädigt oder nicht lesbar; bitte Sicherung prüfen.", L"Display backup is invalid or unreadable; inspect the backup."); return false;
    }
    auto primary = std::find_if(target.begin(), target.end(), [](const topologyv4::Display& d){ return d.primary; });
    if (primary == target.end() || _wcsicmp(primary->device.c_str(), device.c_str()) != 0) {
        recordDiagnostic({L"Display", L"Display preparation failed", ERROR_INVALID_DATA}); displayStatus(L"Der gesicherte Hauptmonitor stimmt nicht mit dem aktuellen Hauptmonitor überein.", L"The saved primary display does not match the current primary display."); return false;
    }
    std::vector<topologyv4::Display> gamingPlan;
    if (!topologyv4::makeGamingPlan(target, selectedMode, gamingPlan)) {
        recordDiagnostic({L"Display", L"Display preparation failed", ERROR_NOT_SUPPORTED}); displayStatus(L"Die Monitoranordnung kann für diese Auflösung nicht sicher angepasst werden.", L"The display arrangement cannot be safely adjusted for this resolution."); return false;
    }
    target = std::move(gamingPlan);
    auto active = topologyv4::productionAlreadyActive(v4, target);
    if (active == topologyv4::ActiveStatus::Active) {
        view.log(settings.language == L"en" ? L"The saved gaming display mode is already active." : L"Der gesicherte Spielmodus ist bereits aktiv.", logview::Kind::Success);
        return true;
    }
    if (snapshotState == topologyv4::LoadResult::Found) {
        recordDiagnostic({L"Display", L"Display preparation failed", ERROR_ALREADY_EXISTS}); displayStatus(L"Eine Anzeigesicherung ist vorhanden. Bitte zuerst die Anzeige zurücksetzen.", L"A display backup already exists. Restore the display first."); return false;
    }
    auto windowPositions = launcher::captureSecondaryWindowPositions();
    auto result = topologyv4::productionBegin(v4, target);
    auto windowsRestored = launcher::restoreSecondaryWindowPositions(windowPositions);
    if (windowsRestored.failed) view.log(settings.language == L"en" ? L"Some secondary-monitor windows could not be restored." : L"Einige Fenster auf Nebenmonitoren konnten nicht zurückgesetzt werden.", logview::Kind::Warning);
    if (result.guard != topologyv4::GuardStatus::Ready || result.lifecycle != topologyv4::LifecycleResult::Success) {
        recordDiagnostic({L"Display", L"Display preparation failed", result.error});
        reportV4Failure(result, false); return false;
    }
    view.log(translation::text(L"Anzeigemodus für CS2 vorbereitet.", settings.language == L"en"), logview::Kind::Success);
    recordDiagnostic({L"Display", L"Display preparation succeeded", 0});
    return true;
}

// Position against the monitor work area so the taskbar remains accessible.
void fitToMonitor(HWND window, HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) return;
    UINT dpi = GetDpiForWindow(window);
    bool right = settings.corner == L"TopRight" || settings.corner == L"BottomRight";
    geometry::Monitor target{L"", info.rcWork, (info.dwFlags & MONITORINFOF_PRIMARY) != 0, dpi};
    RECT bounds = geometry::calculate(target, right);
    SetWindowPos(window, nullptr, bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

HMONITOR preferredMonitor() {
    struct Search { std::vector<geometry::Monitor> monitors; std::vector<HMONITOR> handles; } search;
    EnumDisplayMonitors(nullptr, nullptr,
        [](HMONITOR monitor, HDC, LPRECT, LPARAM param) -> BOOL {
            auto& target = *reinterpret_cast<Search*>(param);
            MONITORINFOEXW info{}; info.cbSize = sizeof(info);
            if (!GetMonitorInfoW(monitor, &info)) return TRUE;
            DISPLAY_DEVICEW device{}; device.cb = sizeof(device);
            std::wstring id = L"logical:" + std::wstring(info.szDevice);
            for (DWORD i = 0; EnumDisplayDevicesW(info.szDevice, i, &device, EDD_GET_DEVICE_INTERFACE_NAME); ++i) {
                if ((device.StateFlags & DISPLAY_DEVICE_ACTIVE) && device.DeviceID[0]) { id = device.DeviceID; break; }
                device = {}; device.cb = sizeof(device);
            }
            target.monitors.push_back({id, info.rcWork, (info.dwFlags & MONITORINFOF_PRIMARY) != 0, 96});
            target.handles.push_back(monitor);
            return TRUE;
        }, reinterpret_cast<LPARAM>(&search));
    auto index = geometry::select(search.monitors, settings.monitor);
    if (index < search.handles.size()) return search.handles[index];
    POINT origin{};
    return MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
}

LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == taskbarCreatedMessage && trayVisible) {
        if (!tray::add(window, launcherIcon, L"GameCompReady")) { trayVisible = false; ShowWindow(window, SW_SHOWMINIMIZED); }
        return 0;
    }
    switch (message) {
    case WM_CREATE:
        view.create(window, reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window, GWLP_HINSTANCE)));
        {
            std::wstring error;
            bool firstNativeStart = GetFileAttributesW(profiles::path().c_str()) == INVALID_FILE_ATTRIBUTES;
            settingsReadable = profiles::load(settings, error);
            if (!settingsReadable) showStatus(error);
            view.setLanguage(settings.language == L"en");
            recordDiagnostic({L"Launcher", L"Launcher started", 0});
            view.setVersion(L"v" CS2_WIDEN(CS2_PRODUCT_VERSION_TEXT) L" · " CS2_WIDEN(CS2_UPDATE_DATE_TEXT));
            loadPrograms();
            refreshView();
            if (settingsReadable) showStatus(L"Bereit");
            if (settingsReadable && (firstNativeStart || settings.detectedAt.empty() || settings.programs.empty()) && !PostMessageW(window, scanStartMessage, 0, 0)) startScan(window);
        }
        fitToMonitor(window, preferredMonitor());
        return 0;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED && runInProgress) { ShowWindow(window, SW_RESTORE); return 0; }
        if (wParam == SIZE_MINIMIZED && settings.minimize == L"Tray") {
            if (trayVisible || tray::add(window, launcherIcon, L"GameCompReady")) { trayVisible = true; ShowWindow(window, SW_HIDE); return 0; }
        }
        view.layout(LOWORD(lParam), HIWORD(lParam));
        return 0;
    case tray::CallbackMessage: {
        const bool en = settings.language == L"en";
        auto action = tray::handle(window, lParam, en ? L"Open launcher" : L"Launcher öffnen", en ? L"Exit" : L"Beenden");
        if (action == tray::Action::Restore) {
            tray::remove(window); trayVisible = false;
            ShowWindow(window, SW_RESTORE); SetForegroundWindow(window);
        } else if (action == tray::Action::Exit) SendMessageW(window, WM_CLOSE, 0, 0);
        return 0;
    }
    case WM_VSCROLL:
        if (view.scroll(wParam)) return 0;
        break;
    case scanStartMessage:
        startScan(window);
        return 0;
    case scanDoneMessage: {
        std::unique_ptr<ScanResult> result(reinterpret_cast<ScanResult*>(lParam));
        scanInProgress = false;
        std::wstring error;
        bool ok = false;
        try { ok = result && result->ok && saveScanResult(result->apps, error); } catch (...) {}
        if (ok) apps = std::move(result->apps);
        for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language}) EnableWindow(GetDlgItem(window, id), TRUE);
        refreshView();
        if (!ok) showStatus(error.empty() ? L"Programmsuche fehlgeschlagen; bisherige Erkennung bleibt erhalten." : error);
        else showStatus(L"Programme erneut gesucht");
        if (pendingRestore && !runInProgress) { pendingRestore = false; SendMessageW(window, WM_COMMAND, gui::Restore, 0); }
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == gui::ApplyResolution && HIWORD(wParam) == BN_CLICKED) { view.setApplyResolution(view.applyResolution()); InvalidateRect(window, nullptr, TRUE); return 0; }
        if (LOWORD(wParam) == gui::ProfileSave) { saveSelection(); refreshView(); return 0; }
        if (LOWORD(wParam) == gui::ProfileCreate) {
            if (!settingsReadable) { showStatus(L"Speichern ist wegen eines Lesefehlers gesperrt."); return 0; }
            wchar_t name[128]{};
            GetWindowTextW(GetDlgItem(window, gui::ProfileName), name, 128);
            std::wstring candidate(name);
            auto first = candidate.find_first_not_of(L" \t\r\n");
            auto last = candidate.find_last_not_of(L" \t\r\n");
            if (first == std::wstring::npos) { showStatus(L"Bitte einen Profilnamen eingeben."); return 0; }
            candidate = candidate.substr(first, last - first + 1);
            for (const auto& p : settings.profiles) if (_wcsicmp(p.name.c_str(), candidate.c_str()) == 0) {
                showStatus(L"Dieses Profil existiert bereits."); return 0;
            }
            auto* previous = activeProfile();
            profiles::Profile created = previous ? *previous : profiles::Profile{};
            created.name = candidate;
            settings.profiles.push_back(created);
            settings.active = candidate;
            saveSelection();
            SetWindowTextW(GetDlgItem(window, gui::ProfileName), L"");
            refreshView();
            return 0;
        }
        if (LOWORD(wParam) == gui::ProfileDelete) {
            if (!settingsReadable) { showStatus(L"Speichern ist wegen eines Lesefehlers gesperrt."); return 0; }
            if (settings.profiles.size() < 2) { showStatus(L"Das letzte Profil kann nicht gelöscht werden."); return 0; }
            auto question = translation::text(L"Aktuelles Profil löschen?", settings.language == L"en");
            if (MessageBoxW(window, question.c_str(), L"GameCompReady", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
            settings.profiles.erase(std::remove_if(settings.profiles.begin(), settings.profiles.end(),
                [](const profiles::Profile& p) { return p.name == settings.active; }), settings.profiles.end());
            settings.active = settings.profiles.front().name;
            std::wstring error;
            if (!profiles::save(settings, error)) showStatus(error);
            refreshView();
            return 0;
        }
        if (LOWORD(wParam) == gui::Scan) { captureSelection(); startScan(window); return 0; }
        if (LOWORD(wParam) == gui::Language) {
            if (!settingsReadable) { showStatus(L"Einstellungen konnten nicht gelesen werden; Speichern ist gesperrt."); return 0; }
            captureSelection();
            auto updated = settings;
            updated.language = settings.language == L"en" ? L"de" : L"en";
            std::wstring error;
            if (!profiles::save(updated, error)) { showStatus(error); return 0; }
            settings = updated;
            view.setLanguage(settings.language == L"en");
            refreshView();
            showStatus(L"Bereit");
            InvalidateRect(window, nullptr, TRUE);
            return 0;
        }
        if (LOWORD(wParam) == gui::Settings) {
            if (!settingsReadable) { showStatus(L"Einstellungen sind wegen eines Lesefehlers gesperrt."); return 0; }
            captureSelection();
            wchar_t executable[32768]{};
            DWORD length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
            auto startupFolder = launcher::userStartup();
            if (!length || length >= std::size(executable) || startupFolder.empty()) { showStatus(L"Autostartordner konnte nicht gelesen werden."); return 0; }
            std::wstring target(executable, length), startup = startupFolder + L"\\GameCompReady.lnk";
            bool existed = GetFileAttributesW(startup.c_str()) != INVALID_FILE_ATTRIBUTES;
            long ownershipError = 0;
            bool owned = existed && launcher::shortcutTargets(startup, target, ownershipError);
            bool enabled = owned;
            auto updated = settings;
            if (!settingsdialog::show(window, updated, enabled)) return 0;
            long error = 0;
            bool startupOk = true;
            if (enabled && !owned) startupOk = !existed && launcher::createShortcut(startup, target, L"", target.substr(0, target.find_last_of(L"\\/")), error);
            if (!enabled && owned) startupOk = launcher::removeOwnedShortcut(startup, target, error);
            if (!startupOk) { showStatus(L"Autostart konnte nicht geändert werden; bestehende Verknüpfungen bleiben geschützt."); return 0; }
            std::wstring saveError;
            if (!profiles::save(updated, saveError)) {
                long rollbackError = 0;
                if (enabled && !owned) launcher::removeOwnedShortcut(startup, target, rollbackError);
                if (!enabled && owned) launcher::createShortcut(startup, target, L"", target.substr(0, target.find_last_of(L"\\/")), rollbackError);
                showStatus(saveError);
                return 0;
            }
            settings = updated;
            view.setLanguage(settings.language == L"en");
            refreshView();
            fitToMonitor(window, preferredMonitor());
            showStatus(settings.language == L"en" ? L"Settings saved" : L"Einstellungen gespeichert");
            return 0;
        }
        if (LOWORD(wParam) == gui::Shortcut) {
            wchar_t executable[32768]{};
            DWORD length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
            auto desktop = launcher::userDesktop();
            if (!length || length >= std::size(executable) || desktop.empty()) { showStatus(L"Desktop-Verknüpfung konnte nicht erstellt werden."); return 0; }
            std::wstring target(executable, length);
            auto slash = target.find_last_of(L"\\/");
            const auto directory = target.substr(0, slash);
            const auto sharedDesktop = launcher::publicDesktop();
            std::set<std::wstring> privateNames,sharedNames; unsigned long listError=0;
            if(!launcher::listShortcutNames(desktop,privateNames,listError)||!launcher::listShortcutNames(sharedDesktop,sharedNames,listError)){showStatus(settings.language==L"en"?L"Desktop folder could not be read.":L"Desktopordner konnte nicht gelesen werden.");return 0;}
            auto createLink = [&](const std::wstring& base,const std::wstring& args) {
                launcher::ShortcutChoice choice;long error=0;
                auto probe=[&](const std::wstring& name){auto key=launcher::foldShortcutName(name+L".lnk");if(sharedNames.count(key))return launcher::ShortcutSlot::Occupied;if(!privateNames.count(key))return launcher::ShortcutSlot::Free;auto link=desktop+L"\\"+name+L".lnk";return launcher::shortcutMatches(link,target,args,directory,error)?launcher::ShortcutSlot::Matching:launcher::ShortcutSlot::Occupied;};
                if(!launcher::chooseShortcutName(base,probe,choice))return false;auto path=desktop+L"\\"+choice.name+L".lnk";if(choice.existing){if(!launcher::updateShortcutIcon(path,target,args,directory,error))return false;}else if(!launcher::createShortcut(path,target,args,directory,error))return false;privateNames.insert(launcher::foldShortcutName(choice.name+L".lnk"));
                long placement=0;if(!launcher::placeShortcutOnPrimary(choice.name,path,placement)){view.log(settings.language==L"en"?L"Shortcut created, but its position on the primary display could not be confirmed.":L"Verknüpfung erstellt, aber ihre Position auf dem Hauptmonitor konnte nicht bestätigt werden.",logview::Kind::Warning);return false;}return true;
            };
            bool mainCreated=createLink(L"GameCompReady",L"");bool resetCreated=createLink(L"GameCompReady Display Reset",L"--restore-display");
            if(mainCreated&&resetCreated)showStatus(settings.language==L"en"?L"Desktop shortcuts ready on the primary monitor.":L"Desktop-Verknüpfungen auf dem Hauptmonitor bereit.");
            else showStatus(settings.language==L"en"?L"A shortcut or its position could not be confirmed.":L"Eine Verknüpfung oder ihre Position konnte nicht bestätigt werden.");
            return 0;
        }
        if (LOWORD(wParam) == gui::Diagnostics) {
            wchar_t filename[32768] = L"GameCompReady-Diagnostics.json";
            OPENFILENAMEW dialog{};
            dialog.lStructSize = sizeof(dialog);
            dialog.hwndOwner = window;
            dialog.lpstrFilter = L"JSON (*.json)\0*.json\0\0";
            dialog.lpstrFile = filename;
            dialog.nMaxFile = static_cast<DWORD>(std::size(filename));
            dialog.lpstrDefExt = L"json";
            dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (!GetSaveFileNameW(&dialog)) return 0;
            diagnostics::Context context{};
            context.launcherVersion = CS2_WIDEN(CS2_PRODUCT_VERSION_TEXT);
            context.apps = apps;
            context.events = diagnosticEvents;
            context.persistentLogPath = diagnosticLogPath();
            for (int i : view.selectedApps()) if (i >= 0 && static_cast<size_t>(i) < apps.size()) context.selected.push_back(apps[static_cast<size_t>(i)].id);
            for (const auto& app : apps) if (app.id == L"Steam" && !app.path.empty()) {
                std::wstring state;
                auto video = launcher::detectVideoMode(app.path.substr(0, app.path.find_last_of(L"\\/")), state);
                if (video) { context.gameWidth = static_cast<int>(video->width); context.gameHeight = static_cast<int>(video->height); if (video->hertz) context.gameHz = static_cast<int>(*video->hertz + 0.5); }
            }
            auto dp=displayPaths(); auto v4dp=displayPathsV4();
            for (const auto& candidate : {dp.display, v4dp.snapshot, v4dp.icons, v4dp.journal, v4dp.marker}) {
                if (GetFileAttributesW(candidate.c_str()) != INVALID_FILE_ATTRIBUTES) context.hasRestoreSnapshot=true;
                else { DWORD e=GetLastError(); if (e!=ERROR_FILE_NOT_FOUND && e!=ERROR_PATH_NOT_FOUND) context.restoreSnapshotKnown=false; }
            }
            if (context.hasRestoreSnapshot) context.restoreSnapshotKnown=true;
            unsigned long error = 0;
            if (diagnostics::exportJson(filename, context, &error)) showStatus(L"Diagnosebericht erstellt.");
            else showStatus(L"Diagnosebericht konnte nicht erstellt werden oder die Datei existiert bereits.");
            return 0;
        }
        if (LOWORD(wParam) == gui::Restore) {
            if (runInProgress) return 0;
#ifdef CS2_NATIVE_TESTING
            wchar_t testRestorePath[32768]{};
            DWORD testRestoreLength = GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_RESTORE_LOG", testRestorePath, static_cast<DWORD>(std::size(testRestorePath)));
            if (testRestoreLength && testRestoreLength < std::size(testRestorePath)) {
                HANDLE log = CreateFileW(testRestorePath, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (log != INVALID_HANDLE_VALUE) { DWORD written=0; WriteFile(log, "restore\n", 8, &written, nullptr); CloseHandle(log); }
                return 0;
            }
#endif
            auto paths = displayPaths();
            lastDisplayError = 0;
            auto v4 = displayPathsV4();
            displayflow::Ops flowOps;
            flowOps.pending = [&v4](DWORD& error){ return inspectV4(v4, error); };
            flowOps.recover = [&v4](){ return topologyv4::productionRecover(v4); };
            flowOps.reset = [&v4](){ return topologyv4::productionReset(v4); };
            auto windowPositions = launcher::captureSecondaryWindowPositions();
            auto flow = displayflow::restore(flowOps);
            auto windowsRestored = launcher::restoreSecondaryWindowPositions(windowPositions);
            if (windowsRestored.failed) view.log(settings.language == L"en" ? L"Some secondary-monitor windows could not be restored." : L"Einige Fenster auf Nebenmonitoren konnten nicht zurückgesetzt werden.", logview::Kind::Warning);
            if (flow.outcome != displayflow::Outcome::LegacyNeeded) {
                if (flow.outcome == displayflow::Outcome::Restored) {
                    recordDiagnostic({L"Display", L"Display restore succeeded", 0});
                    displayStatus(L"Anzeige und Desktoppositionen wiederhergestellt.", L"Display and desktop icon positions restored.");
                } else if (flow.outcome == displayflow::Outcome::RecoveryCompleted) {
                    displayStatus(L"Der Anzeigesicherungszustand wurde bereinigt.", L"The display backup state was cleaned up.");
                } else {
                    recordDiagnostic({L"Display", L"Display restore failed", flow.error});
                    if (flow.outcome == displayflow::Outcome::InspectionFailed) displayStatus(L"Sicherungsdateien nicht lesbar; Wiederherstellung blockiert.", L"Backup files are inaccessible; restore is blocked.");
                    else reportV4Failure(flow.details, flow.details.guard == topologyv4::GuardStatus::Ready && (flow.details.lifecycle == topologyv4::LifecycleResult::PendingFinalization || flow.details.lifecycle == topologyv4::LifecycleResult::RestoredSnapshotsRetained));
                }
                refreshView(); return 0;
            }
            topologyv4::SessionGuard legacyGuard(v4.mutex, {v4.snapshot,v4.icons,v4.journal,v4.marker});
            if (legacyGuard.status() != topologyv4::GuardStatus::Ready) {
                topologyv4::ProductionResult blocked; blocked.guard=legacyGuard.status();
                recordDiagnostic({L"Display", L"Display restore failed", 0}); reportV4Failure(blocked, false); refreshView(); return 0;
            }
            auto legacyWindowPositions = launcher::captureSecondaryWindowPositions();
            auto result = launcher::restoreDisplaySession(paths, displayOperations(paths, 0, 0, 0));
            auto legacyWindowsRestored = launcher::restoreSecondaryWindowPositions(legacyWindowPositions);
            if (legacyWindowsRestored.failed) view.log(settings.language == L"en" ? L"Some secondary-monitor windows could not be restored." : L"Einige Fenster auf Nebenmonitoren konnten nicht zurückgesetzt werden.", logview::Kind::Warning);
            if (result == launcher::DisplayControllerStatus::Restored)
                recordDiagnostic({L"Display", L"Display restore succeeded", 0});
            else if (result != launcher::DisplayControllerStatus::NothingSaved)
                recordDiagnostic({L"Display", L"Display restore failed", lastDisplayError});
            if (result == launcher::DisplayControllerStatus::Restored) showStatus(L"Anzeige und Desktoppositionen wiederhergestellt.");
            else if (result == launcher::DisplayControllerStatus::NothingSaved) showStatus(L"Keine native Anzeigesicherung vorhanden.");
            else if (result == launcher::DisplayControllerStatus::LegacyConflict) showStatus(L"Vorherige PowerShell-Sicherung vorhanden: Bitte zuerst dort die Anzeige zurücksetzen.");
            else if (result == launcher::DisplayControllerStatus::RestoreIconsFailed) showStatus(L"Anzeigemodus wiederhergestellt; Icon-Sicherung bleibt für einen erneuten Versuch erhalten.");
            else if (result == launcher::DisplayControllerStatus::IncompleteSnapshot) showStatus(L"Die Anzeigesicherung ist unvollständig; bitte den aktuellen Modus und die verbleibenden Sicherungen prüfen.");
            else showStatus(L"Wiederherstellung unvollständig; vorhandene Sicherungen bleiben erhalten.");
            refreshView();
            return 0;
        }
        if (LOWORD(wParam) == gui::Profile && HIWORD(wParam) == CBN_SELCHANGE) {
            HWND picker = GetDlgItem(window, gui::Profile);
            auto index = SendMessageW(picker, CB_GETCURSEL, 0, 0);
            if (index >= 0 && static_cast<size_t>(index) < settings.profiles.size()) {
                settings.active = settings.profiles[static_cast<size_t>(index)].name;
                refreshView();
            }
            return 0;
        }
        if (LOWORD(wParam) >= gui::AppFirst && LOWORD(wParam) < gui::AppFirst + apps.size()) {
            auto selected = view.selectedApps();
            auto cs2 = std::find_if(apps.begin(), apps.end(), [](const programs::App& a) { return a.id == L"CS2"; });
            auto steam = std::find_if(apps.begin(), apps.end(), [](const programs::App& a) { return a.id == L"Steam"; });
            if (cs2 != apps.end() && steam != apps.end()) {
                auto cs2Index = static_cast<int>(std::distance(apps.begin(), cs2));
                auto steamIndex = static_cast<size_t>(std::distance(apps.begin(), steam));
                bool selectedCs2 = std::find(selected.begin(), selected.end(), cs2Index) != selected.end();
                bool selectedSteam = std::find(selected.begin(), selected.end(), static_cast<int>(steamIndex)) != selected.end();
                view.setAppState(steamIndex, selectedCs2 || selectedSteam, !selectedCs2 && !steam->path.empty());
            }
            InvalidateRect(window, nullptr, TRUE);
            return 0;
        }
        if (LOWORD(wParam) == gui::Run) {
            if (runInProgress) return 0;
            auto elevation = elevationguard::current();
            if (elevation != elevationguard::Result::Allowed) { auto message = elevationguard::message(elevation, settings.language == L"en"); view.clearLog(); view.log(message); showStatus(message); return 0; }
            std::vector<std::wstring> selected;
            for (int i : view.selectedApps()) if (i >= 0 && static_cast<size_t>(i) < apps.size()) selected.push_back(apps[static_cast<size_t>(i)].id);
            if (selected.empty()) { showStatus(L"Bitte Programme auswählen."); return 0; }
            saveSelection();
            bool applyResolution = view.applyResolution();
            auto snapshot = apps;
            runningSelection = selected;
            appResults.clear();
            view.setSummary(0, 0, 0);
            view.clearLog();
            view.logHeading(settings.language == L"en" ? L"Preparation" : L"Vorbereitung");
            gameWindowReady = false;
            gameHeadingShown = false;
#ifdef CS2_NATIVE_TESTING
            wchar_t simulateFlag[2]{};
            simulatedRun = GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_SIMULATE_RUN", simulateFlag, 2) == 1 && simulateFlag[0] == L'1';
#endif
            bool simulate = simulatedRun;
            runInProgress = true;
            for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language})
                EnableWindow(GetDlgItem(window, id), FALSE);
            for (size_t i = 0; i < apps.size(); ++i) EnableWindow(GetDlgItem(window, gui::AppFirst + static_cast<int>(i)), FALSE);
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            showStatus(L"Start läuft …");
            std::thread([window, selected, snapshot, applyResolution, simulate]() {
                HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
                auto dependencies = runner::systemDependencies();
                dependencies.confirmAntiCheatReady = [window, simulate]() {
                    return simulate || faceit::waitForConnected(10000) || asyncui::request(window, confirmAntiCheatMessage, false);
                };
                if (simulate) {
                    dependencies.running = [](const programs::App&) { return true; };
                    dependencies.start = [](const programs::App&, unsigned long* error) { if (error) *error = 0; return true; };
                    dependencies.fileExists = [](const std::wstring&) { return true; };
                    dependencies.gameWindowReady = []() { return true; };
                    dependencies.discordWindowReady = []() { return true; };
                    dependencies.setGamePriority = []() { return true; };
                }
                bool ok = runner::run(snapshot, selected, [window](const runner::Event& event) {
                    auto copy = new runner::Event(event);
                    if (!PostMessageW(window, runEventMessage, 0, reinterpret_cast<LPARAM>(copy))) delete copy;
                }, {}, dependencies, [window, applyResolution, simulate](bool alreadyRunning) {
                    return simulate || !applyResolution || asyncui::request(window, prepareGameMessage, alreadyRunning);
                });
                if (SUCCEEDED(com)) CoUninitialize();
                bool hasGame = std::find(selected.begin(), selected.end(), L"CS2") != selected.end();
                PostMessageW(window, runFinishedMessage, ok ? 1 : 0, hasGame ? 1 : 0);
            }).detach();
            return 0;
        }
        break;
    case prepareGameMessage:
        asyncui::complete(lParam, [](bool alreadyRunning) {
            view.logHeading(settings.language == L"en" ? L"Display" : L"Anzeige");
            return prepareDisplayForGame(alreadyRunning);
        });
        return 0;
    case confirmAntiCheatMessage:
        asyncui::complete(lParam, [window](bool) {
            const bool english = settings.language == L"en";
            const wchar_t* message = english
                ? L"Wait until FACEIT Anti-Cheat has finished loading and shows Connected.\n\nSelect Yes only then to start CS2. Select No to cancel the game launch."
                : L"Warte, bis FACEIT Anti-Cheat vollständig geladen ist und Connected anzeigt.\n\nErst dann Ja wählen, um CS2 zu starten. Mit Nein wird der Spielstart abgebrochen.";
            return MessageBoxW(window, message, L"FACEIT Anti-Cheat", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
        });
        return 0;
    case externalRestoreMessage:
#ifdef CS2_NATIVE_TESTING
        { wchar_t hiddenTest[2]{}; if (!(GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_ISOLATED", hiddenTest, 2) == 1 && hiddenTest[0] == L'1')) {
#endif
        if (trayVisible) { tray::remove(window); trayVisible = false; }
        ShowWindow(window, SW_RESTORE);
        SetForegroundWindow(window);
#ifdef CS2_NATIVE_TESTING
        } }
#endif
        if (runInProgress || scanInProgress) { pendingRestore = true; showStatus(scanInProgress ? (settings.language == L"en" ? L"Display will be restored after the app search." : L"Anzeige wird nach Abschluss der Programmsuche zurückgesetzt.") : L"Anzeige wird nach Abschluss des Starts zurückgesetzt."); return 0; }
        SendMessageW(window, WM_COMMAND, gui::Restore, 0);
        return 0;
    case runEventMessage: {
        auto* event = reinterpret_cast<runner::Event*>(lParam);
        if (event) {
            if (!gameHeadingShown && event->id == L"CS2" && (event->status == runner::Status::Started || event->status == runner::Status::AlreadyRunning)) {
                view.logHeading(settings.language == L"en" ? L"Game launch" : L"Spielstart");
                gameHeadingShown = true;
            }
            if (event->id == L"CS2" && event->status == runner::Status::Success && event->message == L"Game window ready") gameWindowReady = true;
            if (std::find(runningSelection.begin(), runningSelection.end(), event->id) != runningSelection.end() &&
                (event->status == runner::Status::Success || event->status == runner::Status::AlreadyRunning || event->status == runner::Status::Warning || event->status == runner::Status::Error)) {
                auto previous = appResults.find(event->id);
                if (!(event->status == runner::Status::Success && previous != appResults.end() && previous->second == runner::Status::AlreadyRunning))
                    appResults[event->id] = event->status;
                unsigned started = 0, already = 0, notices = 0;
                for (const auto& result : appResults) {
                    if (result.second == runner::Status::Success) ++started;
                    else if (result.second == runner::Status::AlreadyRunning) ++already;
                    else ++notices;
                }
                view.setSummary(started, already, notices);
            }
            recordDiagnostic({event->id, event->message, event->error});
            auto kind = logview::Kind::Info;
            if (event->status == runner::Status::Success || event->status == runner::Status::AlreadyRunning) kind = logview::Kind::Success;
            else if (event->status == runner::Status::Warning) kind = logview::Kind::Warning;
            else if (event->status == runner::Status::Error) kind = logview::Kind::Error;
            auto app = std::find_if(apps.begin(), apps.end(), [&](const programs::App& item) { return item.id == event->id; });
            const auto& label = app == apps.end() ? event->id : app->name;
            view.log(label + L" · " + translation::text(event->message, settings.language == L"en"), kind);
            delete event;
        }
        return 0;
    }
    case runFinishedMessage: {
        bool success = wParam != 0;
        bool preserveWindows = simulatedRun;
#ifdef CS2_NATIVE_TESTING
        wchar_t preserveFlag[2]{};
        preserveWindows = preserveWindows || (GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PRESERVE_WINDOWS", preserveFlag, 2) == 1 && preserveFlag[0] == L'1');
#endif
        if (!preserveWindows) {
            launcher::WindowPlacementResult hidden{};
            if (gameWindowReady) hidden = launcher::hideSteamWindows();
            if (hidden.failed) {
                success = false;
                view.log(translation::text(L"Einige Fenster konnten nicht wie gewünscht platziert werden.", settings.language == L"en"), logview::Kind::Warning);
            }
        }
        runInProgress = false;
        recordDiagnostic({L"Launcher", success ? L"Launch completed" : L"Launch failed", 0});
        for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language})
            EnableWindow(GetDlgItem(window, id), TRUE);
        refreshView();
        SetWindowPos(window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        showStatus(success ? L"Start abgeschlossen" : L"Start mit Fehlern oder Warnungen beendet");
        bool keepVisible = false;
#ifdef CS2_NATIVE_TESTING
        wchar_t keepFlag[2]{};
        keepVisible = GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_KEEP_WINDOW", keepFlag, 2) == 1 && keepFlag[0] == L'1';
#endif
        if (pendingRestore) { pendingRestore = false; SendMessageW(window, WM_COMMAND, gui::Restore, 0); }
        else if (success && lParam && !keepVisible) ShowWindow(window, SW_MINIMIZE);
        return 0;
    }
    case WM_CLOSE:
        if (scanInProgress) { showStatus(L"Bitte warten, bis die Programmsuche abgeschlossen ist."); return 0; }
        if (runInProgress) { showStatus(L"Bitte warten, bis der Start abgeschlossen ist."); return 0; }
        break;
    case WM_DISPLAYCHANGE:
        fitToMonitor(window, preferredMonitor());
        return 0;
    case WM_EXITSIZEMOVE:
        fitToMonitor(window, MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY));
        return 0;
    case WM_DPICHANGED:
        fitToMonitor(window, MonitorFromRect(reinterpret_cast<RECT*>(lParam), MONITOR_DEFAULTTOPRIMARY));
        { RECT client{}; GetClientRect(window, &client); view.layout(client.right, client.bottom); }
        return 0;
    case WM_ERASEBKGND: {
        RECT area{};
        GetClientRect(window, &area);
        FillRect(reinterpret_cast<HDC>(wParam), &area, backgroundBrush);
        return 1;
    }
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        return reinterpret_cast<LRESULT>(view.controlColor(reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));
    case WM_DRAWITEM:
        if (view.drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lParam))) return TRUE;
        break;
    case WM_MOUSEMOVE:
    case WM_MOUSELEAVE:
        view.mouseMessage(message,lParam);
        break;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        view.paint(dc);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        if (trayVisible) tray::remove(window);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    bool restoreRequested = false;
    int argumentCount = 0;
    auto arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (arguments) {
        for (int i = 1; i < argumentCount; ++i) if (_wcsicmp(arguments[i], L"--restore-display") == 0) restoreRequested = true;
        LocalFree(arguments);
    }
    std::wstring mutexName = L"Local\\MiniScripts.CS2Launcher.NativeFull";
#ifdef CS2_NATIVE_TESTING
    wchar_t isolated[2]{};
    if (GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_ISOLATED", isolated, 2) == 1 && isolated[0] == L'1') mutexName += L".Test." + std::to_wstring(GetCurrentProcessId());
#endif
    HANDLE instanceMutex = CreateMutexW(nullptr, TRUE, mutexName.c_str());
    if (!instanceMutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (restoreRequested) {
            HWND existing = FindWindowW(windowClass, nullptr);
            if (!existing || !PostMessageW(existing, externalRestoreMessage, 0, 0))
                MessageBoxW(nullptr, L"Der laufende Launcher ist noch nicht erreichbar. Bitte versuche den Anzeige-Reset erneut.", L"GameCompReady", MB_OK | MB_ICONWARNING);
        }
        if (instanceMutex) CloseHandle(instanceMutex);
        return 0;
    }
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    // Per-monitor awareness keeps monitor rectangles and window coordinates in
    // physical pixels when displays use different Windows scaling settings.
    auto user32 = GetModuleHandleW(L"user32.dll");
    using SetContext = BOOL(WINAPI*)(HANDLE);
    auto address = GetProcAddress(user32, "SetProcessDpiAwarenessContext");
    SetContext setContext = nullptr;
    static_assert(sizeof(address) == sizeof(setContext), "function pointer size mismatch");
    std::memcpy(&setContext, &address, sizeof(setContext));
    if (!setContext || !setContext(reinterpret_cast<HANDLE>(-4))) SetProcessDPIAware();
    backgroundBrush = CreateSolidBrush(background);
    taskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");
    launcherIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    if (!launcherIcon) launcherIcon = LoadIconW(nullptr, IDI_APPLICATION);
    titleFont = CreateFontW(-28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    WNDCLASSEXW cls{};
    cls.cbSize = sizeof(cls);
    cls.hInstance = instance;
    cls.lpfnWndProc = windowProcedure;
    cls.lpszClassName = windowClass;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = backgroundBrush;
    cls.hIcon = launcherIcon;
    cls.hIconSm = launcherIcon;
    if (!RegisterClassExW(&cls)) return 1;
    HWND window = CreateWindowExW(0, windowClass, L"GameCompReady",
                                  WS_OVERLAPPEDWINDOW | WS_VSCROLL, CW_USEDEFAULT, CW_USEDEFAULT,
                                  856, 900, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    BOOL dark = TRUE;
    if (FAILED(DwmSetWindowAttribute(window, 20, &dark, sizeof(dark))))
        DwmSetWindowAttribute(window, 19, &dark, sizeof(dark));
    ShowWindow(window, show);
    UpdateWindow(window);
    if (restoreRequested) PostMessageW(window, externalRestoreMessage, 0, 0);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    DeleteObject(titleFont);
    DeleteObject(backgroundBrush);
    if (SUCCEEDED(com)) CoUninitialize();
    ReleaseMutex(instanceMutex);
    CloseHandle(instanceMutex);
    return static_cast<int>(message.wParam);
}
