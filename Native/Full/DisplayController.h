#pragma once
#include <functional>
#include <string>
namespace launcher {
struct DisplayControllerOps {
 std::function<bool(const std::wstring&)> exists;
 std::function<bool()> saveDisplay, saveIcons, applyMode, restoreDisplay, restoreIcons, removeIcons;
};
enum class DisplayControllerStatus { Applied, AlreadySaved, LegacyConflict, SaveDisplayFailed, SaveIconsFailed, ApplyFailed, Restored, NothingSaved, RestoreDisplayFailed, RestoreIconsFailed, CleanupFailed, IncompleteSnapshot };
struct DisplayControllerPaths { std::wstring display, icons, legacy; };
DisplayControllerStatus beginDisplaySession(const DisplayControllerPaths&, const DisplayControllerOps&);
DisplayControllerStatus restoreDisplaySession(const DisplayControllerPaths&, const DisplayControllerOps&);
}
