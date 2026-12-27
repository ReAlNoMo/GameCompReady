#pragma once
#include <windows.h>
#include "GameAudio.h"
#include "LogView.h"
#include "UiIcons.h"
#include "HoverTracking.h"
#include "AmdGameColors.h"
#include <array>
#include <memory>
#include <string>
#include <vector>
namespace gui {
enum : int { Profile=100, ProfileName, ProfileCreate, ProfileSave, ProfileDelete, Scan, Settings, Shortcut, Restore, Run, ApplyResolution, Diagnostics, Language, MissingToggle, Title, AppsPane, DisplayPane, LogPane, LaunchLog, CancelLaunch, AppFirst=200, ResolutionFirst=300, AppIconFirst=400, ResolutionIconFirst=500, ColorCheckFirst=600, ColorExpandFirst=640, ColorSliderFirst=680, ColorEditFirst=690, AudioExpand=799, AudioFirst=800 };
enum class AppGroup { Games, Platforms, Faceit, Voice, VoiceAlternatives, Desktop, Count };
struct App { std::wstring name; bool available=false, selected=false; uiicons::CategoryIcon icon=uiicons::CategoryIcon::None; std::wstring dependencyName=L""; bool startable=true, selectable=true; AppGroup group=AppGroup::Platforms; };
struct ResolutionRow { std::wstring id, name, value; bool checked=false, selectable=false; };
struct ColorRow { std::wstring id, name; bool checked=false, selectable=false; amdgamecolors::Values values{}; };
// Parent owns controls; parent receives WM_COMMAND with the identifiers above.
class View {
public:
 ~View(); bool create(HWND parent, HINSTANCE instance); void setVersion(const std::wstring& text); void setDisplayAdapter(const std::wstring& name); void paint(HDC dc) const; void layout(int width, int height); void setApps(const std::vector<App>& apps); void setAppState(size_t index, bool checked, bool enabled); void setProfiles(const std::vector<std::wstring>& names, const std::wstring& active); void setResolution(const std::wstring& game, const std::wstring& original, bool saved); void setGameResolutions(const std::vector<ResolutionRow>& rows); std::vector<std::wstring> selectedGameResolutions() const; bool canSelectGameResolution(const std::wstring& game) const;
 void setProfileUnsaved(bool unsaved);
 bool commitColorEdit();
 void setGameColors(const std::vector<ColorRow>& rows,const amdgamecolors::Limits& limits,bool nvidia=false);
 std::vector<ColorRow> gameColors() const;
 bool handleColorCommand(WPARAM command, LPARAM control);
 bool handleColorScroll(HWND control);
 void setAudioOutputs(const std::vector<gameaudio::Endpoint>& endpoints, const std::wstring& selected,
                      gameaudio::OriginalOutput original);
 bool toggleAudioOutputs(HWND control);
 bool isAudioControl(HWND control) const;
 bool selectAudioControl(HWND control);
 std::wstring selectedAudioOutput() const;
 std::wstring selectedAudioName() const;
 void setAudioEditingEnabled(bool enabled);
 void setLaunchInProgress(bool running);
 void setColorEditingEnabled(bool enabled); void refreshAppRow(size_t i); void setApplyResolution(bool checked); bool applyResolution() const; void log(const std::wstring& line, logview::Kind kind=logview::Kind::Info); void logHeading(const std::wstring& line); void clearLog(); void status(const std::wstring& text); void setSummary(unsigned started,unsigned already,unsigned notices); void setLanguage(bool english); HBRUSH controlColor(HDC dc, HWND control=nullptr) const; bool drawButton(const DRAWITEMSTRUCT& item) const; void mouseWheel(WPARAM command, LPARAM screenPoint); void revealFocusedControl(); void setAppEditingEnabled(bool enabled); void mouseMessage(UINT message,LPARAM coordinates); void toggleMissing(); std::vector<int> selectedApps() const;
private:
 struct Decoration { RECT bounds{}; COLORREF fill=0,border=0; int radius=0,row=-1; };
 struct Pane {
  HWND window=nullptr;
  int offset=0,limit=0,page=0,wheel=0,drag=-1;
  bool dirty=false;
  std::vector<Decoration> decorations;
 };
 Pane appPane_,displayPane_,logPane_;
 std::unique_ptr<hover::Tracker> appsHover_;
 std::vector<Decoration> decorations_;
 static LRESULT paneInput(void* context, HWND pane, UINT message, WPARAM wp, LPARAM lp);
 void paintDecorations(HDC dc,const std::vector<Decoration>& parts,bool appRows) const;
 void setDecorations(HWND window,std::vector<Decoration>& previous,std::vector<Decoration> next);
 void scrollPane(Pane& pane,int offset);
 RECT scrollThumb(const Pane& pane) const;
 RECT logoBounds_{};
 bool languageInitialized_=false,profileUnsaved_=false;
 void updateDetectionCount();
 void updateColorLabels();
 void updateColorAvailability();
 void syncColorEditor();
 void setColorInput(size_t index,int value,bool updateEntry);
 void validateColorInput(size_t index,bool commit);
 int colorRowHeight_=32,colorOpen_=-1;
 bool colorSyncing_=false,colorEditingEnabled_=true,nvidiaColors_=false;
 HWND colorHeading_=nullptr,colorRequirement_=nullptr,colorEmptyHint_=nullptr;
 std::vector<ColorRow> colorRows_;
 std::vector<HWND> colorChecks_,colorExpand_;
 struct ColorInput { HWND label=nullptr,slider=nullptr,entry=nullptr; };
 std::array<ColorInput,5> colorInputs_{};
 amdgamecolors::Limits colorLimits_{};
 std::vector<gameaudio::Endpoint> audioOutputs_;
 std::vector<HWND> audioButtons_;
 gameaudio::OriginalOutput originalAudio_;
 HWND audioHeading_=nullptr, audioValue_=nullptr, audioStatus_=nullptr, audioExpand_=nullptr, audioGroupEnd_=nullptr;
 bool audioEditingEnabled_=true, audioUnavailable_=false, audioOpen_=false;
 void updateAudioLabels();
  UINT dpi_=96; bool english_=false, richLog_=false, originalSaved_=false, missingExpanded_=false; std::wstring gameValue_, originalValue_, displayAdapterName_; HWND parent_=nullptr, title_=nullptr, profile_=nullptr, name_=nullptr, create_=nullptr, save_=nullptr, del_=nullptr, scan_=nullptr, settings_=nullptr, shortcut_=nullptr, restore_=nullptr, run_=nullptr, cancel_=nullptr, apply_=nullptr, game_=nullptr, original_=nullptr, displayHeading_=nullptr, displayAdapter_=nullptr, log_=nullptr, status_=nullptr; HWND groups_[static_cast<size_t>(AppGroup::Count)]{}; HWND missingToggle_=nullptr; HWND profileLabel_=nullptr, appsTitle_=nullptr, appsCount_=nullptr; size_t availableCount_=0; bool hasSummary_=false; unsigned summaryStarted_=0, summaryAlready_=0, summaryNotices_=0; HWND statusLabel_=nullptr, summary_=nullptr, diagnostic_=nullptr, version_=nullptr, tooltip_=nullptr, language_=nullptr, gameNumber_=nullptr, originalNumber_=nullptr, gameHint_=nullptr, originalHint_=nullptr, logTitle_=nullptr, logScroll_=nullptr; HINSTANCE instance_=nullptr; HFONT font_=nullptr, appFont_=nullptr, titleFont_=nullptr, valueFont_=nullptr, headingFont_=nullptr, sectionFont_=nullptr; std::vector<HWND> apps_, icons_, labels_; std::vector<std::wstring> iconTooltips_,profileNames_; std::vector<App> appDefinitions_; std::vector<ResolutionRow> resolutionRows_; std::vector<HWND> resolutionChecks_, resolutionLabels_, resolutionValues_, resolutionIcons_; std::unique_ptr<hover::Tracker> hover_; bool updateAppLabel(size_t i); HWND make(const wchar_t* type,const wchar_t* text,DWORD style,int id, HWND owner=nullptr); };
}
