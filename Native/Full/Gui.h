#pragma once
#include <windows.h>
#include "LogView.h"
#include "UiIcons.h"
#include "HoverTracking.h"
#include <memory>
#include <string>
#include <vector>
namespace gui {
enum : int { Profile=100, ProfileName, ProfileCreate, ProfileSave, ProfileDelete, Scan, Settings, Shortcut, Restore, Run, ApplyResolution, Diagnostics, Language, MissingToggle, AppFirst=200, ResolutionFirst=300, AppIconFirst=400, ResolutionIconFirst=500 };
struct App { std::wstring name; bool available=false, selected=false; uiicons::CategoryIcon icon=uiicons::CategoryIcon::None; std::wstring dependencyName=L""; bool startable=true, selectable=true; };
struct ResolutionRow { std::wstring id, name, value; bool checked=false, selectable=false; };
// Parent owns controls; parent receives WM_COMMAND with the identifiers above.
class View {
public:
 ~View(); void create(HWND parent, HINSTANCE instance); void setVersion(const std::wstring& text); void paint(HDC dc) const; void layout(int width, int height); void setApps(const std::vector<App>& apps); void setAppState(size_t index, bool checked, bool enabled); void setProfiles(const std::vector<std::wstring>& names, const std::wstring& active); void setResolution(const std::wstring& game, const std::wstring& original, bool saved); void setGameResolutions(const std::vector<ResolutionRow>& rows); std::vector<std::wstring> selectedGameResolutions() const; bool canSelectGameResolution(const std::wstring& game) const; void refreshAppRow(size_t i); void setApplyResolution(bool checked); bool applyResolution() const; void log(const std::wstring& line, logview::Kind kind=logview::Kind::Info); void logHeading(const std::wstring& line); void clearLog(); void status(const std::wstring& text); void setSummary(unsigned started,unsigned already,unsigned notices); void setLanguage(bool english); HBRUSH controlColor(HDC dc, HWND control=nullptr) const; bool drawButton(const DRAWITEMSTRUCT& item) const; bool scroll(WPARAM command); void mouseMessage(UINT message,LPARAM coordinates); void toggleMissing(); std::vector<int> selectedApps() const;
private:
 struct Decoration { RECT bounds{}; COLORREF fill=0,border=0; int radius=0,row=-1; };
 std::vector<Decoration> decorations_;
 RECT logoBounds_{};
 bool languageInitialized_=false;
 void updateDecorations();
 void updateDetectionCount();
 int scrollY_=0, contentHeight_=0, headerOffset_=0; UINT dpi_=96; int logicalWidth_=0; bool english_=false, richLog_=false, originalSaved_=false, missingExpanded_=false; std::wstring gameValue_, originalValue_; HWND parent_=nullptr, title_=nullptr, profile_=nullptr, name_=nullptr, create_=nullptr, save_=nullptr, del_=nullptr, scan_=nullptr, settings_=nullptr, shortcut_=nullptr, restore_=nullptr, run_=nullptr, apply_=nullptr, game_=nullptr, original_=nullptr, log_=nullptr, status_=nullptr; HWND groups_[5]{}; HWND missingToggle_=nullptr; std::vector<int> rowPositions_, rowHeights_; int missingY_=0; HWND profileLabel_=nullptr, appsTitle_=nullptr, appsCount_=nullptr; size_t availableCount_=0; bool hasSummary_=false; unsigned summaryStarted_=0, summaryAlready_=0, summaryNotices_=0; HWND statusLabel_=nullptr, summary_=nullptr, diagnostic_=nullptr, version_=nullptr, tooltip_=nullptr, language_=nullptr, gameNumber_=nullptr, originalNumber_=nullptr, gameHint_=nullptr, originalHint_=nullptr, logTitle_=nullptr, logScroll_=nullptr; HINSTANCE instance_=nullptr; HFONT font_=nullptr, appFont_=nullptr, titleFont_=nullptr, valueFont_=nullptr, headingFont_=nullptr, sectionFont_=nullptr; std::vector<HWND> apps_, icons_, labels_; std::vector<std::wstring> iconTooltips_,profileNames_; std::vector<App> appDefinitions_; std::vector<ResolutionRow> resolutionRows_; std::vector<HWND> resolutionChecks_, resolutionLabels_, resolutionValues_, resolutionIcons_; int resolutionLogY_=462,rightOffset_=0,leftPanelHeight_=0; std::unique_ptr<hover::Tracker> hover_; bool updateAppLabel(size_t i); HWND make(const wchar_t* type,const wchar_t* text,DWORD style,int id); };
}
