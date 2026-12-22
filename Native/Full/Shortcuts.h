#pragma once
#include <string>
#include <functional>
#include <set>
namespace launcher {
bool listShortcutNames(const std::wstring& directory, std::set<std::wstring>& names, unsigned long& error);
std::wstring foldShortcutName(std::wstring name);
enum class ShortcutSlot { Free, Matching, Occupied, Error };
struct ShortcutChoice { std::wstring name; bool existing=false; };
// Probe must inspect both private and public desktop namespaces.
bool chooseShortcutName(const std::wstring& base,const std::function<ShortcutSlot(const std::wstring&)>& probe,ShortcutChoice& choice);
// Refuses to overwrite any existing shortcut. Pass explicit Unicode full paths.
bool createShortcut(const std::wstring& link, const std::wstring& target, const std::wstring& arguments, const std::wstring& workingDirectory, long& error);
bool createDisplayResetShortcut(const std::wstring& link, const std::wstring& target, const std::wstring& workingDirectory, long& error);
bool shortcutTargets(const std::wstring& link, const std::wstring& expectedTarget, long& error);
bool shortcutMatches(const std::wstring& link,const std::wstring& target,const std::wstring& arguments,const std::wstring& workingDirectory,long& error);
bool updateShortcutIcon(const std::wstring& link,const std::wstring& target,const std::wstring& arguments,const std::wstring& workingDirectory,long& error);
std::wstring publicDesktop();
// Deletes only a shortcut whose resolved target matches expectedTarget.
bool removeOwnedShortcut(const std::wstring& link, const std::wstring& expectedTarget, long& error);
std::wstring userDesktop();
std::wstring userStartup();
}
