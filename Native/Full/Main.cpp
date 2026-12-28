#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellscalingapi.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <commdlg.h>
#include <commctrl.h>
#include <future>
#include <shellapi.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <memory>
#include <map>
#include <vector>
#include <cwctype>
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
#include "ProfileSaveDialog.h"
#include "ElevationGuard.h"
#include "Programs.h"
#include "VideoMode.h"
#include "Shortcuts.h"
#include "SettingsDialog.h"
#include "Runner.h"
#include "Tray.h"
#include "Translation.h"
#include "Diagnostics.h"
#include "InfoDialog.h"
#include "GameResolution.h"
#include "GameColorSession.h"
#include "WindowPlacement.h"
#include "WindowSnapshot.h"
#include "FaceitReady.h"
#include "LauncherGeometry.h"
#include "VersionInfo.h"
#include "Updates.h"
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
std::wstring runningGameId;
std::map<std::wstring, runner::Status> appResults;
bool settingsReadable = true;
bool runInProgress = false;
std::atomic<bool> launchCancel{false};
bool scanInProgress = false;
bool pendingRestore = false;
bool gameWindowReady = false;
bool gameHeadingShown = false;
bool newDisplayApplied = false, gameStartRejected = false;
bool newColorsApplied=false,newAudioApplied=false,runningResolution=false;
std::optional<amdgamecolors::Values> runningColors;
gamecolors::Vendor colorVendor=gamecolors::Vendor::None, runningColorVendor=gamecolors::Vendor::None;
bool simulatedRun = false;
unsigned long lastDisplayError = 0;
bool trayVisible = false;
// Re-enable the user update channel once GitHub has a usable release.
constexpr bool userUpdatesEnabled=false;
constexpr UINT_PTR updateTimer=712;
constexpr UINT_PTR priorityTimer=713;
constexpr ULONGLONG priorityChecksMs[]={45000,75000};
constexpr ULONGLONG foregroundSettleMs=250;
struct GamePriorityFollowUp {
    std::wstring id;
    runner::GamePriorityTarget target;
    ULONGLONG started=0;
    size_t check=0;
    bool foreground=false;
    ULONGLONG checkForegroundAt=0;

    bool watchesForeground() const {
        return id==L"CS2" && target.processId && target.running;
    }
};
std::vector<GamePriorityFollowUp> priorityFollowUps;
HWINEVENTHOOK priorityForegroundHook=nullptr;
bool exitAfterPriorityChecks=false;
bool updateUiOpen=false,manualUpdateCheck=false;
std::optional<profiles::Profile> profileDraft;
bool profilePromptOpen=false,automaticUpdateStaged=false;
std::future<updates::Check> updateCheck;
std::future<std::optional<std::wstring>> updateDownload;
updates::Release selectedUpdate;
HICON launcherIcon = nullptr;
UINT taskbarCreatedMessage = 0;
void showStatus(const std::wstring& text) { view.status(translation::text(text, settings.language == L"en")); }
constexpr UINT runEventMessage = WM_APP + 20;
constexpr UINT runFinishedMessage = WM_APP + 21;
constexpr UINT prepareGameMessage = WM_APP + 22;
constexpr UINT externalRestoreMessage = WM_APP + 23;
constexpr UINT scanStartMessage = WM_APP + 24;
constexpr UINT scanDoneMessage = WM_APP + 25;
constexpr UINT faceitWaitMessage = WM_APP + 27;
constexpr UINT priorityChecksMessage = WM_APP + 28;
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


void beginUpdateCheck(HWND window,bool manual){
    if(!userUpdatesEnabled||updateCheck.valid()||updateDownload.valid())return;
    if(manual)view.status(settings.language==L"en"?L"Checking for updates …":L"Suche nach Updates …");
    manualUpdateCheck=manual;
    try{
        updateCheck=std::async(std::launch::async,updates::check);
        SetTimer(window,updateTimer,150,nullptr);
    }catch(...){
        view.status(settings.language==L"en"?L"Update check could not start.":L"Updatesuche konnte nicht gestartet werden.");
    }
}

bool confirmUpdate(HWND owner,const updates::Check& result,bool english){
    const bool manual=result.status==updates::Status::Manual;
    const auto title=(english?L"GameCompReady Update ":L"GameCompReady-Update ")+updates::versionText(result.release.version);
    const wchar_t* action=manual?(english?L"Open release":L"Release öffnen"):
        (english?L"Update now":L"Jetzt aktualisieren");
    const wchar_t* details=manual
        ?(english?L"This version can be downloaded from GitHub Releases.":L"Diese Version steht auf GitHub Releases zum Download bereit.")
        :(english?L"The launcher will restart after the verified download.":L"Der Launcher startet nach dem geprüften Download neu.");
    const TASKDIALOG_BUTTON buttons[]={{IDYES,action},{IDCANCEL,english?L"Later":L"Später"}};
    TASKDIALOGCONFIG dialog{};
    dialog.cbSize=sizeof(dialog);
    dialog.hwndParent=owner;
    dialog.dwFlags=TDF_ALLOW_DIALOG_CANCELLATION|TDF_POSITION_RELATIVE_TO_WINDOW;
    dialog.pszWindowTitle=L"GameCompReady";
    dialog.pszMainInstruction=title.c_str();
    dialog.pszContent=details;
    dialog.pButtons=buttons;
    dialog.cButtons=static_cast<UINT>(std::size(buttons));
    dialog.nDefaultButton=IDCANCEL;
    int chosen=0;
    if(SUCCEEDED(TaskDialogIndirect(&dialog,&chosen,nullptr,nullptr)))return chosen==IDYES;
    return MessageBoxW(owner,details,title.c_str(),MB_YESNO|MB_DEFBUTTON2|MB_ICONINFORMATION)==IDYES;
}

void handleUpdateTimer(HWND window){
    if(updateUiOpen||profilePromptOpen||!IsWindowEnabled(window)||runInProgress||scanInProgress||trayVisible||IsIconic(window))return;
    using namespace std::chrono_literals;
    const bool english=settings.language==L"en";
    if(updateDownload.valid()&&updateDownload.wait_for(0s)==std::future_status::ready){
        if(automaticUpdateStaged&&profileDraft)return;
        std::optional<std::wstring> staged;
        try{staged=updateDownload.get();}catch(...){}
        if(staged&&updates::launchInstaller(*staged,selectedUpdate,english)){
            KillTimer(window,updateTimer);
            SendMessageW(window,WM_CLOSE,0,0);
            return;
        }else{
            if(staged)updates::discard(*staged);
            view.status(english?L"Update failed. The current version is still installed.":L"Update fehlgeschlagen. Die aktuelle Version bleibt installiert.");
            recordDiagnostic({L"Launcher",L"Update failed",0});
        }
    }
    if(updateCheck.valid()&&updateCheck.wait_for(0s)==std::future_status::ready){
        updates::Check result;
        try{result=updateCheck.get();}catch(...){}
        if(result.status==updates::Status::Available||result.status==updates::Status::Manual){
            updateUiOpen=true;
            const bool install=result.status==updates::Status::Available&&settings.automaticUpdates&&!manualUpdateCheck&&!profileDraft&&
                GetFocus()!=GetDlgItem(window,gui::ProfileName);
            const bool proceed=install||confirmUpdate(window,result,english);
            updateUiOpen=false;
            if(proceed&&result.status==updates::Status::Manual){
                ShellExecuteW(window,L"open",updates::releasesPage,nullptr,nullptr,SW_SHOWNORMAL);
            }else if(proceed){
                selectedUpdate=result.release;
                automaticUpdateStaged=install;
                try{
                    updateDownload=std::async(std::launch::async,updates::stage,selectedUpdate);
                    view.status(english?L"Downloading verified update …":L"Lade Update zur Prüfung …");
                }catch(...){
                    view.status(english?L"Update download could not start.":L"Update-Download konnte nicht gestartet werden.");
                }
            }
        }else if(manualUpdateCheck){
            view.status(result.status==updates::Status::Current
                ?(english?L"GameCompReady is up to date.":L"GameCompReady ist aktuell.")
                :(english?L"Could not check for updates.":L"Updatesuche fehlgeschlagen."));
        }
    }
    if(!updateCheck.valid()&&!updateDownload.valid())KillTimer(window,updateTimer);
}
launcher::DisplayControllerPaths displayPaths() {
    std::wstring profilePath = profiles::path();
    auto separator = profilePath.find_last_of(L"\\/");
    std::wstring folder = profilePath.substr(0, separator);
    return {folder + L"\\NativeDisplayBeforeGaming.bin", folder + L"\\NativeIconPositions.bin", folder + L"\\DisplayBeforeGaming.json"};
}
std::wstring colorSnapshotPath(){
    const auto path=profiles::path();
    return path.substr(0,path.find_last_of(L"\\/"))+L"\\NativeGameColorBeforeGaming.bin";
}
std::wstring colorText(const wchar_t* de,const wchar_t* en){
    return settings.language==L"en"?en:de;
}
gamecolors::RestoreResult restoreGameColors(){
    const auto result=gamecolors::restore(colorSnapshotPath());
    if(result==gamecolors::RestoreResult::Restored)
        view.log(colorText(L"Spielfarben zurückgesetzt.",L"Game colors restored."),logview::Kind::Success);
    else if(result==gamecolors::RestoreResult::Failed)
        view.log(colorText(L"Farb-Reset fehlgeschlagen. Der Grafiktreiber oder der gespeicherte Monitor war nicht erreichbar. Die Sicherung bleibt erhalten.",
                           L"Color reset failed. The graphics driver or the saved display was unavailable. The backup was retained."),logview::Kind::Error);
    return result;
}
bool applyGameColors(){
    const auto result=gamecolors::apply(colorSnapshotPath(),*runningColors,runningColorVendor);
    using Result=gamecolors::ApplyResult;
    if(result==Result::Applied||result==Result::Unchanged){
        newColorsApplied=result==Result::Applied;
        view.log(colorText(L"Spielfarben aktiv.",L"Game colors active."),logview::Kind::Success);
        return true;
    }
    std::wstring message;
    switch(result){
    case Result::PendingRestore:
        message=colorText(L"Die Farbsicherung passt nicht zur aktuellen Anzeige oder ihren Farbreglern. Stelle die Farben am ursprünglichen Monitor wieder her.",
                          L"The color backup does not match the current display or its color controls. Restore the colors on the original monitor.");
        break;
    case Result::BackupFailure:
        message=colorText(L"Die Farbsicherung konnte nicht gelesen oder geschrieben werden.",
                          L"The color backup could not be read or written.");
        break;
    case Result::RollbackFailed:
        message=colorText(L"Der Farbwechsel konnte nicht rückgängig gemacht werden. Die ursprüngliche Farbsicherung bleibt erhalten.",
                          L"The color change could not be rolled back. The original color backup was retained.");
        break;
    default:
        message=colorText(L"Spielfarben konnten nicht sicher angewendet werden. Prüfe den Grafiktreiber und den Hauptmonitor.",
                          L"Game colors could not be applied safely. Check the graphics driver and main display.");
        break;
    }
    view.log(message,logview::Kind::Error);
    return false;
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
    view.setAudioEditingEnabled(false);
    view.setColorEditingEnabled(false);
    for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language}) EnableWindow(GetDlgItem(window, id), FALSE);
    view.setAppEditingEnabled(false);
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
uiicons::CategoryIcon appCategoryIcon(const programs::App& app) {
    using uiicons::CategoryIcon;
    if (programs::isGame(app)) return CategoryIcon::Game;
    if (app.id==L"DMT" || app.id==L"ISLC") return CategoryIcon::DesktopTool;
    if (app.id==L"Discord" || app.id==L"Dorion" || app.id==L"Vesktop" ||
        app.id==L"TS3" || app.id==L"TS6") return CategoryIcon::VoiceChat;
    return CategoryIcon::Platform;
}
gui::AppGroup appGroup(const programs::App& app,uiicons::CategoryIcon icon){
    using gui::AppGroup;
    using uiicons::CategoryIcon;
    switch(icon){
    case CategoryIcon::Game: return AppGroup::Games;
    case CategoryIcon::DesktopTool: return AppGroup::Desktop;
    case CategoryIcon::VoiceChat:
        return app.id==L"Dorion"||app.id==L"Vesktop"?AppGroup::VoiceAlternatives:AppGroup::Voice;
    default: return app.id==L"Faceit"||app.id==L"AntiCheat"?AppGroup::Faceit:AppGroup::Platforms;
    }
}

const programs::App* selectedProfileGame(const profiles::Profile& profile){
    const auto selected=std::find_if(apps.begin(),apps.end(),[&](const programs::App& app){
        if(!programs::isGame(app)||std::find(profile.apps.begin(),profile.apps.end(),app.id)==profile.apps.end())
            return false;
        return programs::running(app)||(!app.path.empty()&&programs::launchSupported(app));
    });
    return selected==apps.end()?nullptr:&*selected;
}

struct GameModeStatus { std::optional<launcher::VideoMode> mode; bool safe=false; std::wstring state; };
GameModeStatus detectGameMode(const std::wstring& id) {
    if(id==L"CS2") { auto steam=std::find_if(apps.begin(),apps.end(),[](const programs::App& item){return item.id==L"Steam";});
        if(steam==apps.end()||steam->path.empty())return {{},false,L"NotFound"};std::wstring state;
        auto mode=launcher::detectVideoMode(steam->path.substr(0,steam->path.find_last_of(L"\\/")),state);return {mode,mode.has_value(),state}; }
    auto result=gameresolution::detect(id);if(result.status!=gameresolution::Status::Found){std::wstring state=result.status==gameresolution::Status::Ambiguous?L"Ambiguous":result.status==gameresolution::Status::Unsupported?L"Unsupported":L"NotFound";return {{},false,state};}
    std::optional<double> hz;if(result.hertz>1)hz=result.hertz;return {launcher::VideoMode{result.width,result.height,hz},result.safeForDisplaySwitch,L""};
}
void refreshColors(const profiles::Profile& profile,const programs::App* game){
    amdgamecolors::Values current{};
    amdgamecolors::Limits limits{};
    colorVendor=game?gamecolors::detect(current,limits):gamecolors::Vendor::None;
    const bool supported=colorVendor!=gamecolors::Vendor::None;
    const auto& savedColors=colorVendor==gamecolors::Vendor::NVIDIA?profile.nvidiaGameColors:profile.gameColors;
    std::vector<gui::ColorRow> colors;
    if(game){
        const auto saved=savedColors.find(game->id);
        const bool present=saved!=savedColors.end();
        colors.push_back({game->id,game->name,present&&saved->second.enabled,supported,present?saved->second.values:current});
    }
    view.setGameColors(colors,limits,colorVendor==gamecolors::Vendor::NVIDIA);
}
void refreshResolutionView(const profiles::Profile& profile){
    DEVMODEW mode{};
    std::wstring device;
    std::wstring original = settings.language == L"en" ? L"Resolution unavailable" : L"Auflösung nicht verfügbar";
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
    std::vector<gui::ResolutionRow> modes;
    const auto* selected=selectedProfileGame(profile);
    if(selected){
        const auto& app=*selected;
        const auto detected=detectGameMode(app.id);
        const bool english=settings.language==L"en";
        std::wstring name=app.name,value;
        bool canApply=false;
        if(detected.mode){
            const auto& game=*detected.mode;
            value=std::to_wstring(game.width)+L" × "+std::to_wstring(game.height);
            DEVMODEW compatible{};
            launcher::RefreshStrategy strategy{};
            const auto support=launcher::checkPrimaryMode(game.width,game.height,game.hertz.value_or(0.0),compatible,strategy);
            if(support==launcher::PrimaryModeSupport::Unsupported)
                name+=english?L" (not supported)":L" (nicht unterstützt)";
            else if(support==launcher::PrimaryModeSupport::Unavailable)
                value+=english?L" · Windows support not verified":L" · Windows-Unterstützung ungeprüft";
            else if(!detected.safe)
                value+=english?L" · Display switch unavailable":L" · Anzeigewechsel nicht verfügbar";
            canApply=support==launcher::PrimaryModeSupport::Supported&&detected.safe;
        }else if(detected.state==L"Ambiguous"||detected.state==L"AmbiguousSteamUsers"){
            value=english?L"Multiple accounts; not selected":L"Mehrere Konten; nicht eindeutig";
        }else{
            value=english?L"Resolution unavailable":L"Auflösung nicht verfügbar";
        }
        modes.push_back({app.id,name,value,profiles::resolutionEnabled(profile,app.id)&&canApply,canApply});
    }
    view.setGameResolutions(modes);
    view.setResolution(L"", original, originalSaved);
    refreshColors(profile,selected);
}
void captureProfileOptions(profiles::Profile& profile){
    profile.audioOutput=view.selectedAudioOutput();
    auto& savedColors=colorVendor==gamecolors::Vendor::NVIDIA?profile.nvidiaGameColors:profile.gameColors;
    for(const auto& color:view.gameColors())if(color.selectable)
        savedColors[color.id]={color.checked,color.values};
    const auto selected=view.selectedGameResolutions();
    for(const auto& app:apps)
        if(view.canSelectGameResolution(app.id))
            profiles::setResolutionEnabled(profile,app.id,std::find(selected.begin(),selected.end(),app.id)!=selected.end());
}
const profiles::Profile* visibleProfile() {
    return profileDraft ? &*profileDraft : activeProfile();
}

void selectActiveProfileInView() {
    std::vector<std::wstring> names;
    for (const auto& profile : settings.profiles) names.push_back(profile.name);
    view.setProfiles(names, settings.active);
}

void refreshLanguage() {
    view.setLanguage(settings.language == L"en");
    if (const auto* profile = visibleProfile()) refreshResolutionView(*profile);
}

std::wstring audioSnapshotPath(){
    const auto path=profiles::path();
    return path.substr(0,path.find_last_of(L"\\/"))+L"\\NativePlaybackBeforeGaming.bin";
}

void refreshAudioView(const std::wstring& selected){
    gameaudio::Inventory audio;
    long error=0;
    const bool enumerated=gameaudio::enumerate(audio,error);
    auto original=gameaudio::originalOutput(audio,audioSnapshotPath());
    if(!enumerated&&original.source==gameaudio::OutputSource::Current)
        original.source=gameaudio::OutputSource::Unknown;
    view.setAudioOutputs(audio.endpoints,selected,std::move(original));
}

void refreshView() {
    const auto* profile = visibleProfile();
    if (!profile) return;
    selectActiveProfileInView();
    const auto* gameForProfile=selectedProfileGame(*profile);
    const std::wstring selectedGame=gameForProfile?gameForProfile->id:L"";
    std::vector<std::wstring> required;
    for (const auto& app : apps) if (std::find(profile->apps.begin(), profile->apps.end(), app.id) != profile->apps.end() && (!programs::isGame(app) || app.id==selectedGame))
        for (const auto& id : programs::dependencyIds(app)) if (std::find(required.begin(),required.end(),id)==required.end()) required.push_back(id);
    std::vector<gui::App> items;
    for (const auto& app : apps) {
        bool selected = (std::find(profile->apps.begin(), profile->apps.end(), app.id) != profile->apps.end() && (!programs::isGame(app)||app.id==selectedGame)) || std::find(required.begin(),required.end(),app.id)!=required.end();
        std::wstring dependency; for (const auto& id : programs::dependencyIds(app)) { auto found=std::find_if(apps.begin(),apps.end(),[&](const programs::App& item){return item.id==id;}); if(found!=apps.end()){if(!dependency.empty())dependency+=L" + ";dependency+=found->name;} }
        const bool game=programs::isGame(app);
        const bool needed=std::find(required.begin(),required.end(),app.id)!=required.end();
        const bool startable=!game || app.path.empty() || programs::running(app) || programs::launchSupported(app);
        const bool selectable=!needed&&(!game||selectedGame.empty()||app.id==selectedGame);
        const auto icon=appCategoryIcon(app);
        items.push_back({app.name, !app.path.empty() || programs::running(app), selected, icon, dependency,
                         startable, selectable, appGroup(app,icon)});
    }
    view.setApps(items);
    view.setApplyResolution(profile->applyResolution);
    refreshResolutionView(*profile);
    refreshAudioView(profile->audioOutput);
}

void captureSelection(profiles::Profile& profile) {
    std::vector<std::wstring> chosen;
    bool choseGame=false;
    for(int index:view.selectedApps()){
        if(index<0||static_cast<size_t>(index)>=apps.size())continue;
        const auto& app=apps[static_cast<size_t>(index)];
        if(programs::isGame(app)){
            if(choseGame)continue;
            choseGame=true;
        }
        chosen.push_back(app.id);
    }
    for(const auto& id:profile.apps){
        if(std::find(chosen.begin(),chosen.end(),id)!=chosen.end())continue;
        auto app=std::find_if(apps.begin(),apps.end(),[&](const auto& item){return item.id==id;});
        if(app!=apps.end()&&programs::isGame(*app)&&choseGame)continue;
        if(app==apps.end()||(!programs::running(*app)&&(app->path.empty()||!programs::launchSupported(*app)))){
            chosen.push_back(id);
            if(app!=apps.end()&&programs::isGame(*app))choseGame=true;
        }
    }
    profile.apps=std::move(chosen);
    captureProfileOptions(profile);
    for(const auto& app:apps)if(std::find(profile.apps.begin(),profile.apps.end(),app.id)!=profile.apps.end())
        for(const auto& id:programs::dependencyIds(app))
            if(std::find(profile.apps.begin(),profile.apps.end(),id)==profile.apps.end())profile.apps.push_back(id);
}
void recordProfileEdit(bool appsChanged=false) {
    if (!profileDraft) {
        const auto* current=activeProfile();
        if (!current) return;
        profileDraft=*current;
        view.setProfileUnsaved(true);
    }
    if (appsChanged) captureSelection(*profileDraft);
    else captureProfileOptions(*profileDraft);
}

void clearProfileDraft() {
    profileDraft.reset();
    view.setProfileUnsaved(false);
}

bool saveSelection() {
    if (view.commitColorEdit()) recordProfileEdit();
    if (!settingsReadable) {
        showStatus(L"Einstellungen konnten nicht gelesen werden; Speichern ist gesperrt.");
        return false;
    }
    auto updated=settings;
    auto profile=std::find_if(updated.profiles.begin(),updated.profiles.end(),[&](const auto& item){return item.name==updated.active;});
    if(profile==updated.profiles.end())return false;
    if(profileDraft)*profile=*profileDraft;
    captureSelection(*profile);
    std::wstring error;
    if(!profiles::save(updated,error)){showStatus(error);return false;}
    settings=std::move(updated);
    clearProfileDraft();
    showStatus(L"Profil gespeichert");
    return true;
}

bool resolveProfileChanges(HWND window) {
    if (profilePromptOpen) return false;
    if (view.commitColorEdit()) recordProfileEdit();
    if (!profileDraft) return true;
    profilePromptOpen=true;
    const auto chosen=profilesavedialog::show(window,settings.language==L"en",settings.active);
    profilePromptOpen=false;
    if (chosen==IDYES)return saveSelection();
    if (chosen!=IDNO)return false;
    clearProfileDraft();
    return true;
}

bool prepareDisplayForGame(bool alreadyRunning,bool reconcile=true) {
    lastDisplayError = 0;
    recordDiagnostic({L"Display", L"Display preparation started", 0});
    if (alreadyRunning) { recordDiagnostic({L"Display", L"Display preparation skipped", 0}); view.log(translation::text(L"Das Spiel läuft bereits; die Anzeige bleibt unverändert.", settings.language == L"en")); return true; }
    auto detected=detectGameMode(runningGameId);
    if(!detected.mode || !detected.safe){recordDiagnostic({runningGameId,L"Game display mode not confirmed",ERROR_NOT_FOUND});displayStatus(L"Die Spielauflösung oder der Vollbildmodus konnte nicht eindeutig erkannt werden.",L"The game resolution or fullscreen mode could not be confirmed.");return false;}
    const auto& video=*detected.mode;
    std::wstring device;
    DEVMODEW selectedMode{};
    launcher::RefreshStrategy strategy{};
    const auto support=launcher::checkPrimaryMode(video.width,video.height,video.hertz.value_or(0.0),selectedMode,strategy,&device);
    if(support==launcher::PrimaryModeSupport::Unsupported){
        recordDiagnostic({L"Display",L"Display preparation skipped",ERROR_NOT_SUPPORTED});
        view.log(settings.language==L"en"?L"Windows does not support the game's resolution on the main display. Starting with the current display mode.":
            L"Windows unterstützt die Spielauflösung auf dem Hauptmonitor nicht. Das Spiel startet mit dem aktuellen Anzeigemodus.",logview::Kind::Warning);
        return true;
    }
    if(support==launcher::PrimaryModeSupport::Unavailable){
        recordDiagnostic({L"Display",L"Display preparation failed",ERROR_NOT_FOUND});
        const bool english=settings.language==L"en";
        const wchar_t* message=english?L"Windows could not verify the display mode on the main monitor.":
            L"Windows konnte den Anzeigemodus auf dem Hauptmonitor nicht überprüfen.";
        view.status(message);
        view.log(message,logview::Kind::Error);
        return false;
    }
    unsigned hz = selectedMode.dmDisplayFrequency;
    if (reconcile && strategy != launcher::RefreshStrategy::SavedRefreshRate)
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
                return prepareDisplayForGame(alreadyRunning,false);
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
    if(snapshotState==topologyv4::LoadResult::Missing&&topologyv4::topologyExactlyMatches(target,gamingPlan)){
        recordDiagnostic({L"Display",L"Display preparation skipped",0});
        view.log(settings.language==L"en"?L"The requested display mode is already active.":L"Der gewünschte Anzeigemodus ist bereits aktiv.");
        return true;
    }
    target = std::move(gamingPlan);
    auto active = topologyv4::productionAlreadyActive(v4, target);
    if (active == topologyv4::ActiveStatus::Active) {
        view.log(settings.language == L"en" ? L"The saved gaming display mode is already active." : L"Der gesicherte Spielmodus ist bereits aktiv.", logview::Kind::Success);
        return true;
    }
    if (snapshotState == topologyv4::LoadResult::Found) {
        std::wstring archive;
        DWORD archiveError=0;
        const auto archived=reconcile?topologyv4::productionArchiveInactive(v4,archive,archiveError):topologyv4::ArchiveStatus::Blocked;
        const bool english=settings.language==L"en";
        if(archived==topologyv4::ArchiveStatus::Archived){
            view.log(english?L"The original display mode is already active. The old display and icon backups were archived.":
                L"Der ursprüngliche Anzeigemodus ist bereits aktiv. Die alte Anzeige- und Iconsicherung wurde archiviert.",logview::Kind::Info);
            return prepareDisplayForGame(alreadyRunning,false);
        }
        recordDiagnostic({L"Display",L"Display preparation failed",archiveError?archiveError:ERROR_ALREADY_EXISTS});
        const wchar_t* message=english?L"A display backup is still active or could not be archived. Restore the display first.":
            L"Eine Anzeigesicherung ist noch aktiv oder konnte nicht archiviert werden. Bitte zuerst die Anzeige zurücksetzen.";
        view.status(message);
        view.log(message,logview::Kind::Error);
        return false;
    }
    auto windowPositions = launcher::captureSecondaryWindowPositions();
    auto result = topologyv4::productionBegin(v4, target);
    auto windowsRestored = launcher::restoreSecondaryWindowPositions(windowPositions);
    if (windowsRestored.failed) view.log(settings.language == L"en" ? L"Some secondary-monitor windows could not be restored." : L"Einige Fenster auf Nebenmonitoren konnten nicht zurückgesetzt werden.", logview::Kind::Warning);
    if (result.guard != topologyv4::GuardStatus::Ready || result.lifecycle != topologyv4::LifecycleResult::Success) {
        recordDiagnostic({L"Display", L"Display preparation failed", result.error});
        reportV4Failure(result, false); return false;
    }
    view.log(translation::text(L"Anzeigemodus für das Spiel vorbereitet.", settings.language == L"en"), logview::Kind::Success);
    newDisplayApplied=true;
    recordDiagnostic({L"Display", L"Display preparation succeeded", 0});
    return true;
}

int manualWindowHeight=0;

int fixedWindowWidth(HWND window,HMONITOR monitor){
    const UINT dpi=GetDpiForWindow(window);
    const int scale=dpi?dpi:96;
    RECT frame{0,0,MulDiv(geometry::defaultLogicalWidth,scale,96),0};
    AdjustWindowRectExForDpi(&frame,static_cast<DWORD>(GetWindowLongPtrW(window,GWL_STYLE)),
                           FALSE,static_cast<DWORD>(GetWindowLongPtrW(window,GWL_EXSTYLE)),scale);
    MONITORINFO info{};
    info.cbSize=sizeof(info);
    const int width=frame.right-frame.left;
    return GetMonitorInfoW(monitor,&info)?std::min<int>(width,info.rcWork.right-info.rcWork.left):width;
}

// Position against the monitor work area so the taskbar remains accessible.
void fitToMonitor(HWND window, HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) return;
    UINT dpi = GetDpiForWindow(window);
    bool right = settings.corner == L"TopRight" || settings.corner == L"BottomRight";
    geometry::Monitor target{L"", info.rcWork, (info.dwFlags & MONITORINFOF_PRIMARY) != 0, dpi};
    const int width=fixedWindowWidth(window,monitor);
    RECT bounds=geometry::calculate(target,right,0);
    if(right)bounds.left=bounds.right-width;
    else bounds.right=bounds.left+width;
    if(manualWindowHeight)bounds.bottom=std::min(bounds.bottom,bounds.top+MulDiv(manualWindowHeight,dpi,96));
    RECT current{};
    if (GetWindowRect(window, &current) && EqualRect(&current, &bounds)){
        RECT client{};
        GetClientRect(window,&client);
        view.layout(client.right,client.bottom);
        return;
    }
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

void transferProfiles(HWND owner,settingsdialog::ProfileTransfer action) {
    const bool exporting=action==settingsdialog::ProfileTransfer::Export;
    const auto title=exporting?colorText(L"Profile exportieren",L"Export Profiles")
                               :colorText(L"Profile importieren",L"Import Profiles");
    wchar_t filename[32768]{};
    if (exporting) wcscpy_s(filename,L"GameCompReady-Profile.json");
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=owner;
    dialog.lpstrTitle=title.c_str();
    dialog.lpstrFilter=L"JSON (*.json)\0*.json\0\0";
    dialog.lpstrFile=filename;
    dialog.nMaxFile=static_cast<DWORD>(std::size(filename));
    dialog.lpstrDefExt=L"json";
    dialog.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(exporting?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(exporting?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return;

    std::wstring error;
    auto updated=settings;
    if(exporting){
        if(profileDraft){
            auto profile=std::find_if(updated.profiles.begin(),updated.profiles.end(),[&](const auto& entry){
                return entry.name==settings.active;
            });
            if(profile!=updated.profiles.end())*profile=*profileDraft;
        }
        const bool ok=profiles::exportAll(filename,updated,error);
        MessageBoxW(owner,(ok?colorText(L"Alle Profile wurden exportiert.",L"All profiles were exported.")
            :colorText(L"Die Profile konnten nicht exportiert werden. Prüfe den Zielordner und die Datei.",
                       L"Could not export the profiles. Check the destination folder and file.")).c_str(),
            title.c_str(),MB_OK|(ok?MB_ICONINFORMATION:MB_ICONERROR));
        return;
    }

    std::vector<profiles::Profile> imported;
    if(!profiles::importAll(filename,imported,error)){
        MessageBoxW(owner,colorText(L"Die Datei konnte nicht als GameCompReady-Profilarchiv gelesen werden.",
            L"Could not read the file as a GameCompReady profile archive.").c_str(),title.c_str(),MB_OK|MB_ICONERROR);
        return;
    }
    const auto nameTaken=[&](const std::wstring& name){
        return std::any_of(updated.profiles.begin(),updated.profiles.end(),[&](const auto& entry){
            return _wcsicmp(entry.name.c_str(),name.c_str())==0;
        });
    };
    for(auto& profile:imported){
        const auto base=profile.name;
        for(unsigned number=2;nameTaken(profile.name);++number){
            const auto suffix=L" ("+std::to_wstring(number)+L")";
            profile.name=base.substr(0,127-suffix.size())+suffix;
        }
        updated.profiles.push_back(std::move(profile));
    }
    if(!profiles::save(updated,error)){
        MessageBoxW(owner,colorText(L"Die importierten Profile konnten nicht gespeichert werden.",
            L"Could not save the imported profiles.").c_str(),title.c_str(),MB_OK|MB_ICONERROR);
        return;
    }
    settings=std::move(updated);
    refreshView();
    const auto message=std::to_wstring(imported.size())
        +colorText(L" Profile hinzugefügt. Vorhandene Profile bleiben erhalten.",
                   L" profiles added. Existing profiles were kept.");
    MessageBoxW(owner,message.c_str(),title.c_str(),MB_OK|MB_ICONINFORMATION);
}

void exportDiagnostics(HWND owner) {
            wchar_t filename[32768] = L"GameCompReady-Diagnostics.json";
            OPENFILENAMEW dialog{};
            dialog.lStructSize = sizeof(dialog);
            dialog.hwndOwner = owner;
            dialog.lpstrFilter = L"JSON (*.json)\0*.json\0\0";
            dialog.lpstrFile = filename;
            dialog.nMaxFile = static_cast<DWORD>(std::size(filename));
            dialog.lpstrDefExt = L"json";
            dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (!GetSaveFileNameW(&dialog)) return;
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
}

void logPriorityCheck(const std::wstring& id,const std::wstring& message,unsigned long error=0) {
    recordDiagnostic({id,message,error});
    const auto app=std::find_if(apps.begin(),apps.end(),[&](const auto& entry){return entry.id==id;});
    const auto& label=app==apps.end()?id:app->name;
    view.log(label+L" · "+translation::text(message,settings.language==L"en"),
        error?logview::Kind::Warning:logview::Kind::Info);
}

DWORD windowProcessId(HWND window) {
    DWORD processId=0;
    if(window)GetWindowThreadProcessId(window,&processId);
    return processId;
}

void observePriorityForeground(DWORD processId,ULONGLONG now) {
    if(!processId)return;
    for(auto& followUp:priorityFollowUps){
        if(!followUp.watchesForeground())continue;
        const bool foreground=processId==followUp.target.processId;
        if(foreground==followUp.foreground)continue;
        followUp.foreground=foreground;
        followUp.checkForegroundAt=foreground?now+foregroundSettleMs:0;
    }
}

void CALLBACK priorityForegroundChanged(HWINEVENTHOOK,DWORD,HWND window,LONG,LONG,DWORD,DWORD) {
    observePriorityForeground(windowProcessId(window),GetTickCount64());
}

void removePriorityForegroundHook() {
    if(!priorityForegroundHook)return;
    UnhookWinEvent(priorityForegroundHook);
    priorityForegroundHook=nullptr;
}

bool finishPriorityCheck(GamePriorityFollowUp& followUp,ULONGLONG now,DWORD foregroundPid) {
    const bool watch=followUp.watchesForeground();
    if(watch&&!followUp.target.running())return true;
    const bool timed=followUp.check<std::size(priorityChecksMs)
        && now-followUp.started>=priorityChecksMs[followUp.check];
    const bool returned=watch && foregroundPid==followUp.target.processId
        && followUp.checkForegroundAt && now>=followUp.checkForegroundAt;
    if(!timed&&!returned)return false;
    if(timed)++followUp.check;
    if(returned)followUp.checkForegroundAt=0;

    const auto result=followUp.target.verify();
    switch(result.state){
    case runner::PriorityState::Exited:
        return true;
    case runner::PriorityState::Failed:
        logPriorityCheck(followUp.id,L"Could not confirm high priority",result.error);
        return !watch;
    case runner::PriorityState::Restored:
        logPriorityCheck(followUp.id,returned
            ? L"High priority restored after returning to the game"
            : L"High priority restored after launch");
        break;
    case runner::PriorityState::High:
        logPriorityCheck(followUp.id,returned
            ? L"High priority verified after returning to the game"
            : L"High priority verified after launch");
        break;
    }
    return !watch && followUp.check==std::size(priorityChecksMs);
}

void handlePriorityTimer(HWND window) {
    const auto now=GetTickCount64();
    const auto foregroundPid=windowProcessId(GetForegroundWindow());
    observePriorityForeground(foregroundPid,now);
    for(auto followUp=priorityFollowUps.begin();followUp!=priorityFollowUps.end();){
        if(finishPriorityCheck(*followUp,now,foregroundPid))followUp=priorityFollowUps.erase(followUp);
        else ++followUp;
    }
    if(std::none_of(priorityFollowUps.begin(),priorityFollowUps.end(),
        [](const auto& followUp){return followUp.watchesForeground();}))removePriorityForegroundHook();
    if(priorityFollowUps.empty()){
        KillTimer(window,priorityTimer);
        const bool closeAfterLaunch=exitAfterPriorityChecks;
        exitAfterPriorityChecks=false;
        if(closeAfterLaunch&&settings.exitAfterLaunch&&!runInProgress&&!scanInProgress)
            SendMessageW(window,WM_CLOSE,0,0);
    }
}

enum class DisplayRestore { None, Restored, Failed };
DisplayRestore restoreSavedDisplay() {
    auto paths = displayPaths();
    lastDisplayError = 0;
    auto v4 = displayPathsV4();
    displayflow::Ops flowOps;
    flowOps.pending = [&v4](DWORD& error){ return inspectV4(v4, error); };
    flowOps.recover = [&v4](){ return topologyv4::productionRecover(v4); };
    flowOps.reset = [&v4](){ return topologyv4::productionReset(v4); };
    auto windowPositions = launcher::captureSecondaryWindowPositions();
    auto flow = displayflow::restore(flowOps);
    launcher::WindowRestoreResult windowsRestored{};
    if(flow.outcome==displayflow::Outcome::Restored||flow.outcome==displayflow::Outcome::RecoveryCompleted)
        windowsRestored=launcher::restoreSecondaryWindowPositions(windowPositions);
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
        return flow.outcome==displayflow::Outcome::Restored||flow.outcome==displayflow::Outcome::RecoveryCompleted
            ?DisplayRestore::Restored:DisplayRestore::Failed;
    }
    topologyv4::SessionGuard legacyGuard(v4.mutex, {v4.snapshot,v4.icons,v4.journal,v4.marker});
    if (legacyGuard.status() != topologyv4::GuardStatus::Ready) {
        topologyv4::ProductionResult blocked; blocked.guard=legacyGuard.status();
        recordDiagnostic({L"Display", L"Display restore failed", 0}); reportV4Failure(blocked, false); return DisplayRestore::Failed;
    }
    auto legacyWindowPositions = launcher::captureSecondaryWindowPositions();
    auto result = launcher::restoreDisplaySession(paths, displayOperations(paths, 0, 0, 0));
    launcher::WindowRestoreResult legacyWindowsRestored{};
    if(result==launcher::DisplayControllerStatus::Restored||result==launcher::DisplayControllerStatus::RestoreIconsFailed)
        legacyWindowsRestored=launcher::restoreSecondaryWindowPositions(legacyWindowPositions);
    if (legacyWindowsRestored.failed) view.log(settings.language == L"en" ? L"Some secondary-monitor windows could not be restored." : L"Einige Fenster auf Nebenmonitoren konnten nicht zurückgesetzt werden.", logview::Kind::Warning);
    if (result == launcher::DisplayControllerStatus::Restored)
        recordDiagnostic({L"Display", L"Display restore succeeded", 0});
    else if (result != launcher::DisplayControllerStatus::NothingSaved)
        recordDiagnostic({L"Display", L"Display restore failed", lastDisplayError});
    if (result == launcher::DisplayControllerStatus::Restored) {
        showStatus(L"Anzeige und Desktoppositionen wiederhergestellt.");
        return DisplayRestore::Restored;
    }
    else if (result == launcher::DisplayControllerStatus::NothingSaved) {
        showStatus(L"Keine native Anzeigesicherung vorhanden.");
        return DisplayRestore::None;
    }
    else if (result == launcher::DisplayControllerStatus::LegacyConflict) showStatus(L"Vorherige PowerShell-Sicherung vorhanden: Bitte zuerst dort die Anzeige zurücksetzen.");
    else if (result == launcher::DisplayControllerStatus::RestoreIconsFailed) showStatus(L"Anzeigemodus wiederhergestellt; Icon-Sicherung bleibt für einen erneuten Versuch erhalten.");
    else if (result == launcher::DisplayControllerStatus::IncompleteSnapshot) showStatus(L"Die Anzeigesicherung ist unvollständig; bitte den aktuellen Modus und die verbleibenden Sicherungen prüfen.");
    else showStatus(L"Wiederherstellung unvollständig; vorhandene Sicherungen bleiben erhalten.");
    return DisplayRestore::Failed;
}

bool restoreLaunchSettings(bool display,bool colors,bool audio){
    const auto displayResult=display?restoreSavedDisplay():DisplayRestore::None;
    const auto colorResult=colors?restoreGameColors():gamecolors::RestoreResult::NothingSaved;
    long error=0;
    const auto audioResult=audio?gameaudio::restoreOutput(audioSnapshotPath(),error):gameaudio::RestoreResult::None;
    if(audioResult==gameaudio::RestoreResult::Restored)
        view.log(colorText(L"Vorheriger Windows-Audioausgang wiederhergestellt.",L"Previous Windows playback restored."),logview::Kind::Success);
    else if(audioResult==gameaudio::RestoreResult::Failed){
        view.log(colorText(L"Audio konnte nicht zurückgesetzt werden. Prüfe, ob die früheren Audiogeräte angeschlossen sind. Die Sicherung bleibt erhalten.",
                           L"Audio reset failed. Check that the previous audio devices are connected. The backup was retained.")
                 +L" ("+std::to_wstring(error)+L")",logview::Kind::Error);
    }
    if(colorResult==gamecolors::RestoreResult::Failed||audioResult==gameaudio::RestoreResult::Failed){
        view.status(colorText(L"Reset unvollständig. Details stehen im Protokoll.",L"Reset incomplete. See the launch log."));
        return false;
    }
    if(displayResult==DisplayRestore::Failed)return false;
    if(colorResult==gamecolors::RestoreResult::Restored||audioResult==gameaudio::RestoreResult::Restored)
        view.status(colorText(L"Gesicherte Einstellungen wiederhergestellt.",L"Saved settings restored."));
    return true;
}

void requestLaunchCancel(HWND window){
    if(launchCancel.exchange(true))return;
    EnableWindow(GetDlgItem(window,gui::CancelLaunch),FALSE);
    view.status(colorText(L"Start wird abgebrochen …",L"Cancelling launch …"));
}

LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == taskbarCreatedMessage && trayVisible) {
        if (!tray::add(window, launcherIcon, L"GameCompReady")) { trayVisible = false; ShowWindow(window, SW_SHOWMINIMIZED); }
        return 0;
    }
    switch (message) {
    case WM_TIMER:
        if(wParam==updateTimer){handleUpdateTimer(window);return 0;}
        if(wParam==priorityTimer){handlePriorityTimer(window);return 0;}
        break;
    case WM_CREATE:
        if (!view.create(window,reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window,GWLP_HINSTANCE))))return -1;
        {
            std::wstring error;
            bool firstNativeStart = GetFileAttributesW(profiles::path().c_str()) == INVALID_FILE_ATTRIBUTES;
            settingsReadable = profiles::load(settings, error);
            if (!settingsReadable) showStatus(error);
            view.setLanguage(settings.language == L"en");
            view.setDisplayAdapter(launcher::primaryDisplayAdapterName());
            recordDiagnostic({L"Launcher", L"Launcher started", 0});
            view.setVersion(L"v" CS2_WIDEN(CS2_PRODUCT_VERSION_TEXT) L" · " CS2_WIDEN(CS2_UPDATE_DATE_TEXT));
            loadPrograms();
            refreshView();
            if (settingsReadable) showStatus(L"Bereit");
            bool catalogChanged=std::any_of(apps.begin(),apps.end(),[](const programs::App& app){return settings.programs.find(app.id)==settings.programs.end();});
            if (settingsReadable && (firstNativeStart || settings.detectedAt.empty() || settings.programs.empty() || catalogChanged) && !PostMessageW(window, scanStartMessage, 0, 0)) startScan(window);
        }
        fitToMonitor(window, preferredMonitor());
        return 0;
    case WM_ACTIVATEAPP:
        if(wParam&&visibleProfile())refreshAudioView(view.selectedAudioOutput());
        break;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED && runInProgress) { ShowWindow(window, SW_RESTORE); return 0; }
        if (wParam == SIZE_MINIMIZED && settings.minimize == L"Tray") {
            if (trayVisible || tray::add(window, launcherIcon, L"GameCompReady")) { trayVisible = true; ShowWindow(window, SW_HIDE); return 0; }
        }
        if (wParam == SIZE_MINIMIZED) return 0;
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
    case WM_MOUSEWHEEL:
        view.mouseWheel(wParam,lParam);
        return 0;
    case scanStartMessage:
        startScan(window);
        return 0;
    case scanDoneMessage: {
        std::unique_ptr<ScanResult> result(reinterpret_cast<ScanResult*>(lParam));
        scanInProgress = false;
        view.setAudioEditingEnabled(true);
        view.setColorEditingEnabled(true);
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
    case WM_HSCROLL:
        if(!runInProgress&&!scanInProgress&&view.handleColorScroll(reinterpret_cast<HWND>(lParam))){
            recordProfileEdit();
            return 0;
        }
        break;
    case WM_COMMAND:
        if(LOWORD(wParam)==gui::AudioExpand&&HIWORD(wParam)==BN_CLICKED
           &&view.toggleAudioOutputs(reinterpret_cast<HWND>(lParam)))return 0;
        if(lParam&&LOWORD(wParam)>=gui::AudioFirst&&HIWORD(wParam)==BN_CLICKED
           &&view.selectAudioControl(reinterpret_cast<HWND>(lParam))){
            if(!runInProgress&&!scanInProgress)recordProfileEdit();
            return 0;
        }
        if(lParam&&LOWORD(wParam)>=gui::ColorCheckFirst&&!runInProgress&&!scanInProgress){
            const auto before=view.gameColors();
            if(view.handleColorCommand(wParam,lParam)){
                const auto after=view.gameColors();
                const bool changed=before.size()!=after.size()||!std::equal(before.begin(),before.end(),after.begin(),[](const auto& a,const auto& b){
                    return a.checked==b.checked&&a.values==b.values;
                });
                const bool clicked=LOWORD(wParam)<gui::ColorExpandFirst&&HIWORD(wParam)==BN_CLICKED;
                if(changed||clicked)recordProfileEdit();
                return 0;
            }
        }
        if(LOWORD(wParam)>=gui::ResolutionFirst&&LOWORD(wParam)<gui::ResolutionFirst+apps.size()&&HIWORD(wParam)==BN_CLICKED){
            recordProfileEdit();
            return 0;
        }
        if (LOWORD(wParam) == gui::ApplyResolution && HIWORD(wParam) == BN_CLICKED) { recordProfileEdit(); return 0; }
        if (LOWORD(wParam) == gui::ProfileSave) { if(saveSelection())refreshView(); return 0; }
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
            if (view.commitColorEdit()) recordProfileEdit();
            const auto* previous = visibleProfile();
            profiles::Profile created = previous ? *previous : profiles::Profile{};
            created.name = candidate;
            captureSelection(created);
            auto updated=settings;
            updated.profiles.push_back(std::move(created));
            updated.active=candidate;
            std::wstring error;
            if(!profiles::save(updated,error)){showStatus(error);return 0;}
            settings=std::move(updated);
            clearProfileDraft();
            showStatus(L"Profil gespeichert");
            SetWindowTextW(GetDlgItem(window, gui::ProfileName), L"");
            refreshView();
            return 0;
        }
        if (LOWORD(wParam) == gui::ProfileDelete) {
            if (!settingsReadable) { showStatus(L"Speichern ist wegen eines Lesefehlers gesperrt."); return 0; }
            if (settings.profiles.size() < 2) { showStatus(L"Das letzte Profil kann nicht gelöscht werden."); return 0; }
            const auto question = profileDraft
                ?colorText(L"Profil löschen und ungespeicherte Änderungen verwerfen?",L"Delete this profile and discard its unsaved changes?")
                :translation::text(L"Aktuelles Profil löschen?",settings.language==L"en");
            if (MessageBoxW(window, question.c_str(), L"GameCompReady", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
            auto updated=settings;
            updated.profiles.erase(std::remove_if(updated.profiles.begin(),updated.profiles.end(),
                [&](const profiles::Profile& profile){return profile.name==updated.active;}),updated.profiles.end());
            updated.active=updated.profiles.front().name;
            std::wstring error;
            if(!profiles::save(updated,error)){showStatus(error);return 0;}
            settings=std::move(updated);
            clearProfileDraft();
            refreshView();
            return 0;
        }
        if (LOWORD(wParam) == gui::Scan) { startScan(window); return 0; }
        if (LOWORD(wParam) == gui::Language) {
            if (!settingsReadable) { showStatus(L"Einstellungen konnten nicht gelesen werden; Speichern ist gesperrt."); return 0; }
            auto updated = settings;
            updated.language = settings.language == L"en" ? L"de" : L"en";
            std::wstring error;
            if (!profiles::save(updated, error)) { showStatus(error); return 0; }
            settings = updated;
            refreshLanguage();
            showStatus(L"Bereit");
            return 0;
        }
        if (LOWORD(wParam) == gui::Settings) {
            if (!settingsReadable) { showStatus(L"Einstellungen sind wegen eines Lesefehlers gesperrt."); return 0; }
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
            bool requestedCheck=false;
            updateUiOpen=true;
            bool accepted=settingsdialog::show(window,updated,enabled,exportDiagnostics,
                userUpdatesEnabled?&requestedCheck:nullptr,transferProfiles);
            updateUiOpen=false;
            if(requestedCheck)beginUpdateCheck(window,true);
            if(!accepted)return 0;
            updated.profiles=settings.profiles;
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
            const bool languageChanged=updated.language!=settings.language;
            const bool placementChanged=updated.monitor!=settings.monitor||updated.corner!=settings.corner;
            settings = updated;
            if (languageChanged) refreshLanguage();
            if (placementChanged) fitToMonitor(window, preferredMonitor());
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
            const bool mainCreated=createLink(L"GCR",L"");
            const std::wstring resetName=L"GCR Restore Original Settings";
            const auto resetFile=resetName+L".lnk";
            const auto resetKey=launcher::foldShortcutName(resetFile);
            bool renamed=false;
            if(!privateNames.count(resetKey)&&!sharedNames.count(resetKey)){
                for(const auto* name:{L"GCR Reset Display & Audio.lnk",L"GCR Display Reset.lnk"}){
                    const auto old=desktop+L"\\"+name;
                    long error=0;
                    if(launcher::shortcutMatches(old,target,L"--restore-display",directory,error)
                       &&MoveFileExW(old.c_str(),(desktop+L"\\"+resetFile).c_str(),MOVEFILE_WRITE_THROUGH)){
                        renamed=true;
                        break;
                    }
                }
            }
            const bool resetCreated=renamed||createLink(resetName,L"--restore-display");
            if(mainCreated&&resetCreated)showStatus(settings.language==L"en"?L"Desktop shortcuts ready on the primary monitor.":L"Desktop-Verknüpfungen auf dem Hauptmonitor bereit.");
            else showStatus(settings.language==L"en"?L"A shortcut or its position could not be confirmed.":L"Eine Verknüpfung oder ihre Position konnte nicht bestätigt werden.");
            return 0;
        }
        if (LOWORD(wParam) == gui::Diagnostics) { infodialog::show(window, settings.language == L"en", apps); return 0; }
        if (LOWORD(wParam) == gui::MissingToggle) {
            view.toggleMissing();
            return 0;
        }
        if (LOWORD(wParam) == gui::CancelLaunch && HIWORD(wParam)==BN_CLICKED){
            if(runInProgress)requestLaunchCancel(window);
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
            restoreLaunchSettings(true,true,true);
            refreshView();
            return 0;
        }
        if (LOWORD(wParam) == gui::Profile && HIWORD(wParam) == CBN_SELCHANGE) {
            HWND picker = GetDlgItem(window, gui::Profile);
            auto index = SendMessageW(picker, CB_GETCURSEL, 0, 0);
            if (index >= 0 && static_cast<size_t>(index) < settings.profiles.size()) {
                const auto next=settings.profiles[static_cast<size_t>(index)].name;
                if(next==settings.active)return 0;
                if(!resolveProfileChanges(window)){
                    selectActiveProfileInView();
                    return 0;
                }
                settings.active=next;
                refreshView();
            }
            return 0;
        }
        if (LOWORD(wParam) >= gui::AppFirst && LOWORD(wParam) < gui::AppFirst + apps.size()) {
            auto selected = view.selectedApps();
            std::wstring selectedGame;
            for(int index:selected) if(index>=0 && static_cast<size_t>(index)<apps.size() && programs::isGame(apps[static_cast<size_t>(index)])){selectedGame=apps[static_cast<size_t>(index)].id;break;}
            std::vector<std::wstring> required;
            for(int index:selected) if(index>=0 && static_cast<size_t>(index)<apps.size())
                for(const auto& id:programs::dependencyIds(apps[static_cast<size_t>(index)])) if(std::find(required.begin(),required.end(),id)==required.end()) required.push_back(id);
            for(size_t i=0;i<apps.size();++i) {
                bool checked=std::find(selected.begin(),selected.end(),static_cast<int>(i))!=selected.end();bool available=!apps[i].path.empty()||programs::running(apps[i]);
                if(apps[i].id==L"Steam"||apps[i].id==L"Riot"||apps[i].id==L"Ubisoft") {bool needed=std::find(required.begin(),required.end(),apps[i].id)!=required.end();view.setAppState(i,needed||checked,!needed&&available);}
                else if(programs::isGame(apps[i])) {bool chosen=apps[i].id==selectedGame;view.setAppState(i,checked&&chosen,available&&(selectedGame.empty()||chosen));}
            }
            view.commitColorEdit();
            recordProfileEdit(true);
            const auto clicked=static_cast<size_t>(LOWORD(wParam)-gui::AppFirst);
            view.refreshAppRow(clicked);
            if(programs::isGame(apps[clicked])){
                if(const auto* profile=visibleProfile())refreshResolutionView(*profile);
            }
            return 0;
        }
        if (LOWORD(wParam) == gui::Run) {
            if (runInProgress) return 0;
            auto elevation = elevationguard::current();
            if (elevation != elevationguard::Result::Allowed) { auto message = elevationguard::message(elevation, settings.language == L"en"); view.clearLog(); view.log(message); showStatus(message); return 0; }
            std::vector<std::wstring> selected;
            for (int i : view.selectedApps()) if (i >= 0 && static_cast<size_t>(i) < apps.size()) selected.push_back(apps[static_cast<size_t>(i)].id);
            if (selected.empty()) { showStatus(L"Bitte Programme auswählen."); return 0; }
            if(!saveSelection())return 0;
            runningGameId.clear();for(const auto& app:apps)if(programs::isGame(app)&&std::find(selected.begin(),selected.end(),app.id)!=selected.end()){runningGameId=app.id;break;}
            auto selectedModes=view.selectedGameResolutions();
            runningResolution=!runningGameId.empty()&&std::find(selectedModes.begin(),selectedModes.end(),runningGameId)!=selectedModes.end();
            runningColors.reset();
            runningColorVendor=colorVendor;
            for(const auto& color:view.gameColors())
                if(color.id==runningGameId&&color.selectable&&color.checked)runningColors=color.values;
            const bool needsDisplayPreparation=runningResolution||runningColors.has_value();
            auto snapshot = apps;
            runningSelection = selected;
            appResults.clear();
            view.setSummary(0, 0, 0);
            view.clearLog();
            view.logHeading(settings.language == L"en" ? L"Preparation" : L"Vorbereitung");
            gameWindowReady = false;
            gameHeadingShown = false;
            newDisplayApplied=false;
            newColorsApplied=false;
            newAudioApplied=false;
            gameStartRejected=false;
#ifdef CS2_NATIVE_TESTING
            wchar_t simulateFlag[2]{};
            simulatedRun = GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_SIMULATE_RUN", simulateFlag, 2) == 1 && simulateFlag[0] == L'1';
#endif
            bool simulate = simulatedRun;
            const auto audioOutput=view.selectedAudioOutput();
            if(!simulate&&!audioOutput.empty()){
                long error=0;
                const auto audioName=view.selectedAudioName();
                const auto result=gameaudio::selectOutput(audioOutput,audioSnapshotPath(),error);
                refreshAudioView(audioOutput);
                const bool english=settings.language==L"en";
                if(result!=gameaudio::SwitchResult::Applied){
                    std::wstring message;
                    if(result==gameaudio::SwitchResult::Unavailable)
                        message=english?L"Saved audio output unavailable. Reconnect it or choose another output."
                                       :L"Gespeicherter Audioausgang nicht verfügbar. Gerät verbinden oder einen anderen Ausgang wählen.";
                    else if(result==gameaudio::SwitchResult::RollbackFailed)
                        message=english?L"Audio could not be restored. Check Windows sound settings."
                                       :L"Audio konnte nicht wiederhergestellt werden. Windows-Soundeinstellungen prüfen.";
                    else
                        message=english?L"Could not select the audio output. Check Windows sound settings."
                                       :L"Audioausgang konnte nicht ausgewählt werden. Windows-Soundeinstellungen prüfen.";
                    view.log(message+L" ("+std::to_wstring(error)+L")",logview::Kind::Error);
                    view.status(english?L"Launch stopped. See the audio message in the log."
                                       :L"Start abgebrochen. Siehe Audiohinweis im Protokoll.");
                    return 0;
                }
                newAudioApplied=true;
                view.log((english?L"Playback output selected: ":L"Wiedergabeausgang eingestellt: ")
                         +audioName,logview::Kind::Success);
            }
            exitAfterPriorityChecks = false;
            runInProgress = true;
            view.setAudioEditingEnabled(false);
            view.setColorEditingEnabled(false);
            launchCancel.store(false);
            for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language})
                EnableWindow(GetDlgItem(window, id), FALSE);
            view.setAppEditingEnabled(false);
            view.setLaunchInProgress(true);
            SetFocus(GetDlgItem(window,gui::CancelLaunch));
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            showStatus(L"Start läuft …");
            std::thread([window, selected, snapshot, needsDisplayPreparation, simulate]() {
                HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
                auto dependencies = runner::systemDependencies();
                dependencies.cancelled=[](){return launchCancel.load();};
                dependencies.schedulePriorityChecks=[window](const std::wstring& id,runner::GamePriorityTarget target) {
                    auto followUp=std::make_unique<GamePriorityFollowUp>(GamePriorityFollowUp{id,std::move(target),GetTickCount64()});
                    if(PostMessageW(window,priorityChecksMessage,0,reinterpret_cast<LPARAM>(followUp.get())))
                        followUp.release();
                };
                dependencies.confirmAntiCheatReady = [window, simulate, snapshot]() {
                    if (simulate) return true;
                    auto ac = std::find_if(snapshot.begin(), snapshot.end(), [](const programs::App& a) { return a.id == L"AntiCheat"; });
                    if (ac == snapshot.end()) return false;
                    PostMessageW(window, faceitWaitMessage, 1, 0);
                    bool ready = faceit::waitUntilReady([](){return launchCancel.load();}, [&](){return programs::running(*ac);}, [](){return faceit::waitForConnected(3000);}, [](){Sleep(250);});
                    PostMessageW(window, faceitWaitMessage, 0, 0);
                    return ready && !launchCancel.load();
                };
                if (simulate) {
                    dependencies.running = [](const programs::App&) { return true; };
                    dependencies.start = [](const programs::App&, unsigned long* error) { if (error) *error = 0; return true; };
                    dependencies.fileExists = [](const std::wstring&) { return true; };
                    dependencies.gameWindowReady = []() {
                        wchar_t waitFlag[2]{};
                        return GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_WAIT_FOR_CANCEL",waitFlag,2)!=1||waitFlag[0]!=L'1';
                    };
                    dependencies.discordWindowReady = []() { return true; };
                    dependencies.setGamePriority = [](const programs::App&,unsigned long*) { return true; };
                    dependencies.gameProcessReady = {};
                }
                bool ok = runner::run(snapshot, selected, [window](const runner::Event& event) {
                    auto copy = new runner::Event(event);
                    if (!PostMessageW(window, runEventMessage, 0, reinterpret_cast<LPARAM>(copy))) delete copy;
                }, {}, dependencies, [window, needsDisplayPreparation, simulate](bool alreadyRunning) {
                    return simulate || !needsDisplayPreparation || asyncui::request(window, prepareGameMessage, alreadyRunning);
                });
                if (SUCCEEDED(com)) CoUninitialize();
                bool hasGame = std::any_of(snapshot.begin(), snapshot.end(), [&](const programs::App& app){return programs::isGame(app) && std::find(selected.begin(),selected.end(),app.id)!=selected.end();});
                PostMessageW(window, runFinishedMessage, ok ? 1 : 0, hasGame ? 1 : 0);
            }).detach();
            return 0;
        }
        break;
    case prepareGameMessage:
        asyncui::complete(lParam, [](bool alreadyRunning) {
            if(launchCancel.load())return false;
            view.logHeading(settings.language == L"en" ? L"Display" : L"Anzeige");
            if(runningResolution&&!prepareDisplayForGame(alreadyRunning))return false;
            if(runningColors&&!applyGameColors()){
                gameStartRejected=true;
                return false;
            }
            return true;
        });
        return 0;
    case faceitWaitMessage:
        if (wParam&&!launchCancel.load()) {
            SetWindowPos(window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            view.log(settings.language == L"en" ? L"FACEIT Anti-Cheat: Open Anti-Cheat, sign in and wait for Connected. The game starts automatically when detected. Use Cancel launch to stop." : L"FACEIT Anti-Cheat: Anti-Cheat öffnen, anmelden und auf Connected warten. Das Spiel startet automatisch, sobald der Status erkannt wird. Mit Start abbrechen kannst du den Vorgang stoppen.", logview::Kind::Info);
            view.status(settings.language == L"en" ? L"Waiting for FACEIT Anti-Cheat sign-in ..." : L"Warte auf FACEIT Anti-Cheat-Anmeldung ...");
        } else if (runInProgress&&!launchCancel.load()) {
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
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
        if(runInProgress||scanInProgress){
            pendingRestore=true;
            if(runInProgress)requestLaunchCancel(window);
            else view.status(colorText(L"Reset folgt nach der Programmsuche.",L"Reset will run after the app search."));
            return 0;
        }
        SendMessageW(window, WM_COMMAND, gui::Restore, 0);
        return 0;
    case priorityChecksMessage: {
        std::unique_ptr<GamePriorityFollowUp> followUp(reinterpret_cast<GamePriorityFollowUp*>(lParam));
        if(priorityFollowUps.empty()&&!SetTimer(window,priorityTimer,250,nullptr)) {
            const auto error=GetLastError();
            logPriorityCheck(followUp->id,L"Could not schedule high priority checks",error?error:ERROR_GEN_FAILURE);
        } else {
            if(followUp->watchesForeground()){
                followUp->foreground=windowProcessId(GetForegroundWindow())==followUp->target.processId;
                if(!priorityForegroundHook)priorityForegroundHook=SetWinEventHook(
                    EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,
                    priorityForegroundChanged,0,0,WINEVENT_OUTOFCONTEXT);
            }
            priorityFollowUps.push_back(std::move(*followUp));
        }
        return 0;
    }
    case runEventMessage: {
        auto* event = reinterpret_cast<runner::Event*>(lParam);
        if (event) {
            if(event->status==runner::Status::Error&&event->id==runningGameId&&
               (event->message==L"Could not start"||event->message==L"Could not start game"))gameStartRejected=true;
            if (!gameHeadingShown && event->id == L"CS2" && (event->status == runner::Status::Started || event->status == runner::Status::AlreadyRunning)) {
                view.logHeading(settings.language == L"en" ? L"Game Launch" : L"Spielstart");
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
        const bool cancelled=launchCancel.exchange(false);
        bool success = wParam != 0&&!cancelled;
        bool preserveWindows = simulatedRun;
#ifdef CS2_NATIVE_TESTING
        wchar_t preserveFlag[2]{};
        preserveWindows = preserveWindows || (GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_PRESERVE_WINDOWS", preserveFlag, 2) == 1 && preserveFlag[0] == L'1');
#endif
        if (!preserveWindows&&!cancelled) {
            launcher::WindowPlacementResult hidden{};
            if (gameWindowReady) hidden = launcher::hideSteamWindows();
            if (hidden.failed) {
                success = false;
                view.log(translation::text(L"Einige Fenster konnten nicht wie gewünscht platziert werden.", settings.language == L"en"), logview::Kind::Warning);
            }
        }
        runInProgress = false;
        view.setAudioEditingEnabled(true);
        view.setColorEditingEnabled(true);
        recordDiagnostic({L"Launcher", cancelled?L"Launch cancelled":success?L"Launch completed":L"Launch failed", 0});
        for (int id : {gui::Run, gui::Profile, gui::ProfileName, gui::ProfileCreate, gui::ProfileSave, gui::ProfileDelete, gui::Scan, gui::Settings, gui::Shortcut, gui::Restore, gui::ApplyResolution, gui::Diagnostics, gui::Language})
            EnableWindow(GetDlgItem(window, id), TRUE);
        refreshView();
        SetWindowPos(window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        view.setLaunchInProgress(false);
        if(cancelled){
            SetFocus(GetDlgItem(window,gui::Run));
            view.log(colorText(L"Start abgebrochen.",L"Launch cancelled."),logview::Kind::Info);
            const bool all=std::exchange(pendingRestore,false);
            const bool restored=restoreLaunchSettings(all||newDisplayApplied,all||newColorsApplied,all||newAudioApplied);
            refreshView();
            view.status(restored?colorText(L"Start abgebrochen.",L"Launch cancelled.")
                                :colorText(L"Start abgebrochen. Reset unvollständig.",L"Launch cancelled. Reset incomplete."));
            return 0;
        }
        showStatus(success ? L"Start abgeschlossen" : L"Start mit Fehlern oder Warnungen beendet");
        bool keepVisible = false;
#ifdef CS2_NATIVE_TESTING
        wchar_t keepFlag[2]{};
        keepVisible = GetEnvironmentVariableW(L"CS2_LAUNCHER_TEST_KEEP_WINDOW", keepFlag, 2) == 1 && keepFlag[0] == L'1';
#endif
        if (pendingRestore) { pendingRestore = false; SendMessageW(window, WM_COMMAND, gui::Restore, 0); }
        else if(newDisplayApplied&&gameStartRejected){
            const auto failed=std::find_if(apps.begin(),apps.end(),[](const auto& app){return app.id==runningGameId;});
            if(failed!=apps.end()&&!programs::running(*failed)){
                view.log(settings.language==L"en"?L"The game start was rejected. Restoring the previous display mode.":
                    L"Der Spielstart wurde abgewiesen. Die vorherige Anzeige wird wiederhergestellt.",logview::Kind::Warning);
                SendMessageW(window,WM_COMMAND,gui::Restore,0);
            }
        }
        else if(newColorsApplied&&!success){
            const auto failed=std::find_if(apps.begin(),apps.end(),[](const auto& app){return app.id==runningGameId;});
            if(failed!=apps.end()&&!programs::running(*failed))restoreGameColors();
        }
        else if (success && !keepVisible && settings.exitAfterLaunch) {
            if(priorityFollowUps.empty())SendMessageW(window,WM_CLOSE,0,0);
            else {exitAfterPriorityChecks=true;ShowWindow(window,SW_MINIMIZE);}
        }
        else if (success && lParam && !keepVisible) ShowWindow(window, SW_MINIMIZE);
        return 0;
    }
    case WM_CLOSE:
        if (scanInProgress) { showStatus(L"Bitte warten, bis die Programmsuche abgeschlossen ist."); return 0; }
        if (runInProgress) { requestLaunchCancel(window); return 0; }
        if (!resolveProfileChanges(window)) return 0;
        break;
    case WM_DISPLAYCHANGE:
        fitToMonitor(window, preferredMonitor());
        if(!runInProgress&&!scanInProgress){
            if(const auto* profile=visibleProfile())refreshResolutionView(*profile);
        }
        return 0;
    case WM_GETMINMAXINFO: {
        const auto result=DefWindowProcW(window,message,wParam,lParam);
        auto& limits=*reinterpret_cast<MINMAXINFO*>(lParam);
        const int width=fixedWindowWidth(window,MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST));
        limits.ptMinTrackSize.x=limits.ptMaxTrackSize.x=width;
        return result;
    }
    case WM_NCHITTEST: {
        const auto hit=DefWindowProcW(window,message,wParam,lParam);
        if(hit==HTLEFT||hit==HTRIGHT)return HTBORDER;
        if(hit==HTTOPLEFT||hit==HTTOPRIGHT)return HTTOP;
        if(hit==HTBOTTOMLEFT||hit==HTBOTTOMRIGHT)return HTBOTTOM;
        return hit;
    }
    case WM_WINDOWPOSCHANGING: {
        auto& pos=*reinterpret_cast<WINDOWPOS*>(lParam);
        if(!(pos.flags&SWP_NOSIZE)&&!IsIconic(window)){
            const POINT origin{pos.x,pos.y};
            const auto monitor=(pos.flags&SWP_NOMOVE)?MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST)
                                                     :MonitorFromPoint(origin,MONITOR_DEFAULTTONEAREST);
            pos.cx=fixedWindowWidth(window,monitor);
        }
        break;
    }
    case WM_SIZING: {
        const auto& bounds=*reinterpret_cast<const RECT*>(lParam);
        const auto dpi=GetDpiForWindow(window);
        manualWindowHeight=MulDiv(bounds.bottom-bounds.top,96,dpi);
        break;
    }
    case WM_EXITSIZEMOVE:
        if(!manualWindowHeight)fitToMonitor(window,MonitorFromWindow(window,MONITOR_DEFAULTTOPRIMARY));
        return 0;
    case WM_DPICHANGED:
        fitToMonitor(window, MonitorFromRect(reinterpret_cast<RECT*>(lParam), MONITOR_DEFAULTTOPRIMARY));
        { RECT client{}; GetClientRect(window, &client); view.layout(client.right, client.bottom); }
        return 0;
    // Paint the background together with the decorations in one pass.
    case WM_ERASEBKGND: return 1;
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
        if (!IsRectEmpty(&paint.rcPaint)) {
            HDC bufferDc=nullptr;
            auto buffer=BeginBufferedPaint(dc,&paint.rcPaint,BPBF_COMPATIBLEBITMAP,nullptr,&bufferDc);
            HDC target=buffer?bufferDc:dc;
            FillRect(target,&paint.rcPaint,backgroundBrush);
            view.paint(target);
            if(buffer) EndBufferedPaint(buffer,TRUE);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_PRINTCLIENT: {
        RECT area{};
        GetClientRect(window,&area);
        HDC dc=reinterpret_cast<HDC>(wParam);
        FillRect(dc,&area,backgroundBrush);
        view.paint(dc);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(window,priorityTimer);
        removePriorityForegroundHook();
        priorityFollowUps.clear();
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
    std::wstring updateReady;
    auto arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (arguments) {
        for(int i=1;i<argumentCount;++i){
            if(_wcsicmp(arguments[i],L"--restore-display")==0)restoreRequested=true;
            else if(wcscmp(arguments[i],L"--update-ready")==0&&i+1<argumentCount)updateReady=arguments[++i];
        }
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
                                  (WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX) | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                                  geometry::defaultLogicalWidth, 900, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    const bool bufferedPaintInitialized=SUCCEEDED(BufferedPaintInit());
    BOOL dark = TRUE;
    if (FAILED(DwmSetWindowAttribute(window, 20, &dark, sizeof(dark))))
        DwmSetWindowAttribute(window, 19, &dark, sizeof(dark));
    ShowWindow(window, show);
    UpdateWindow(window);
    if(restoreRequested)PostMessageW(window,externalRestoreMessage,0,0);
    else {
        updates::signalReady(updateReady);
#ifndef CS2_NATIVE_TESTING
        beginUpdateCheck(window,false);
#endif
    }
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if(message.message==WM_MOUSEWHEEL&&(message.hwnd==window||IsChild(window,message.hwnd))
           &&!(GET_KEYSTATE_WPARAM(message.wParam)&(MK_CONTROL|MK_SHIFT))){
            view.mouseWheel(message.wParam,message.lParam);
            continue;
        }
        const auto previousFocus=GetFocus();
        const bool audioArrow=message.wParam>=VK_LEFT&&message.wParam<=VK_DOWN
            &&view.isAudioControl(previousFocus);
        const bool navigate=message.message==WM_KEYDOWN&&(message.wParam==VK_TAB||audioArrow)
            &&IsWindowEnabled(window);
        if (!navigate||!IsDialogMessageW(window,&message)){
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if(IsWindow(window)&&GetFocus()!=previousFocus)view.revealFocusedControl();
    }
    if(updateDownload.valid()){
        try{if(auto staged=updateDownload.get())updates::discard(*staged);}catch(...){}
    }
    if(updateCheck.valid())updateCheck.wait();
    if(bufferedPaintInitialized)BufferedPaintUnInit();
    DeleteObject(titleFont);
    DeleteObject(backgroundBrush);
    if (SUCCEEDED(com)) CoUninitialize();
    ReleaseMutex(instanceMutex);
    CloseHandle(instanceMutex);
    return static_cast<int>(message.wParam);
}
