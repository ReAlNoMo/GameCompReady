#include "VideoMode.h"
#include <charconv>
#include <cstdint>
#include <string_view>
#include <system_error>
#include <unordered_map>

namespace launcher {
std::optional<VideoMode> parseVideoMode(std::string_view contents) {
    std::unordered_map<std::string_view, std::uint64_t> values;
    constexpr std::string_view prefix = "setting.";
    while (!contents.empty()) {
        const auto end = contents.find('\n');
        auto line = contents.substr(0, end);
        contents = end == std::string_view::npos ? std::string_view{} : contents.substr(end + 1);
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string_view::npos || line[first] != '"') continue;
        line.remove_prefix(first + 1);
        const auto keyEnd = line.find('"');
        if (keyEnd == std::string_view::npos) continue;
        auto key = line.substr(0, keyEnd);
        if (key.size() <= prefix.size() || key.substr(0, prefix.size()) != prefix) continue;
        key.remove_prefix(prefix.size());
        if (key != "defaultres" && key != "defaultresheight" &&
            key != "refreshrate_numerator" && key != "refreshrate_denominator") continue;
        line.remove_prefix(keyEnd + 1);
        const auto start = line.find_first_not_of(" \t");
        if (start == std::string_view::npos || line[start] != '"') continue;
        line.remove_prefix(start + 1);
        const auto valueEnd = line.find('"');
        if (valueEnd == std::string_view::npos || valueEnd == 0) continue;
        std::uint64_t value = 0;
        const auto valueText = line.substr(0, valueEnd);
        const auto result = std::from_chars(valueText.data(), valueText.data() + valueText.size(), value);
        if (result.ec != std::errc{} || result.ptr != valueText.data() + valueText.size()) return std::nullopt;
        if (!values.emplace(key, value).second) return std::nullopt;
    }
    const auto width = values.find("defaultres");
    const auto height = values.find("defaultresheight");
    if (width == values.end() || height == values.end() || width->second < 320 ||
        width->second > 16384 || height->second < 200 || height->second > 16384) return std::nullopt;
    VideoMode mode{static_cast<unsigned>(width->second), static_cast<unsigned>(height->second), std::nullopt};
    const auto numerator = values.find("refreshrate_numerator");
    const auto denominator = values.find("refreshrate_denominator");
    if (numerator != values.end() && denominator != values.end() && denominator->second) {
        const double rate = static_cast<double>(numerator->second) / static_cast<double>(denominator->second);
        if (rate > 1 && rate <= 10000) mode.hertz = rate;
    }
    return mode;
}
}

#include <windows.h>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <vector>
namespace launcher {
std::optional<VideoMode> detectVideoModeWithActiveUser(const std::wstring& steamRoot, std::optional<unsigned> activeUser, std::wstring& state) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path root(steamRoot), users = root / L"userdata";
    if (!fs::is_directory(users, ec)) { state = L"UserDataMissing"; return {}; }
    std::wstring account;
    if (activeUser && *activeUser) {
        auto candidate = std::to_wstring(*activeUser);
        if (fs::is_regular_file(users / candidate / L"730/local/cfg/cs2_video.txt", ec)) account = candidate;
        ec.clear();
    }
    if (account.empty()) {
        const auto login = root / L"config" / L"loginusers.vdf";
        if (fs::is_regular_file(login, ec) && fs::file_size(login, ec) <= 1048576 && !ec) {
            std::ifstream in(login); std::stringstream buffer; buffer << in.rdbuf();
            const std::string text = buffer.str();
            const std::regex entry("\\\"([0-9]{17,20})\\\"\\s*\\{([^{}]*)\\}");
            const std::regex recent("\\\"MostRecent\\\"[ \\t]+\\\"1\\\"");
            std::vector<std::wstring> found;
            for (std::sregex_iterator i(text.begin(), text.end(), entry), end; i != end; ++i) {
                if (!std::regex_search((*i)[2].str(), recent)) continue;
                try { auto id = std::stoull((*i)[1].str()) & 0xffffffffULL; if (id) found.push_back(std::to_wstring(id)); } catch (...) {}
            }
            if (found.size() == 1 && fs::is_regular_file(users / found.front() / L"730/local/cfg/cs2_video.txt", ec)) account = found.front();
            ec.clear();
        }
    }
    if (account.empty()) {
        std::vector<std::wstring> found;
        for (fs::directory_iterator it(users, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
            const auto name = it->path().filename().wstring();
            if (it->is_directory(ec) && std::regex_match(name, std::wregex(L"[1-9][0-9]{0,9}")) && fs::is_regular_file(it->path() / L"730/local/cfg/cs2_video.txt", ec)) found.push_back(name);
            ec.clear();
        }
        if (found.size() != 1) { state = found.empty() ? L"NoVideoConfig" : L"AmbiguousSteamUsers"; return {}; }
        account = found.front();
    }
    const auto path = users / account / L"730/local/cfg/cs2_video.txt";
    auto fileSize = fs::file_size(path, ec);
    if (ec || fileSize > 1048576) { state = L"VideoConfigUnreadable"; return {}; }
    std::ifstream in(path, std::ios::binary);
    if (!in) { state = L"VideoConfigUnreadable"; return {}; }
    std::stringstream buffer; buffer << in.rdbuf();
    auto mode = parseVideoMode(buffer.str()); state = mode ? L"Found" : L"InvalidVideoConfig"; return mode;
}
std::optional<VideoMode> detectVideoMode(const std::wstring& steamRoot, std::wstring& state) {
 std::optional<unsigned> user;
 HKEY key{}; DWORD active=0, size=sizeof(active), type=0, pid=0, pidSize=sizeof(pid);
 if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Valve\\Steam\\ActiveProcess",0,KEY_QUERY_VALUE,&key)==ERROR_SUCCESS) {
  if(RegQueryValueExW(key,L"ActiveUser",nullptr,&type,reinterpret_cast<BYTE*>(&active),&size)==ERROR_SUCCESS && type==REG_DWORD && active &&
     RegQueryValueExW(key,L"pid",nullptr,nullptr,reinterpret_cast<BYTE*>(&pid),&pidSize)==ERROR_SUCCESS && pid) {
   DWORD session=0, ours=0; HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid); wchar_t exe[32768]{}; DWORD length=static_cast<DWORD>(std::size(exe));
   if(process && ProcessIdToSessionId(pid,&session) && ProcessIdToSessionId(GetCurrentProcessId(),&ours) && session==ours && QueryFullProcessImageNameW(process,0,exe,&length)) {
    std::wstring name(exe,length);auto slash=name.find_last_of(L"\\/");if(slash!=std::wstring::npos)name.erase(0,slash+1);if(_wcsicmp(name.c_str(),L"steam.exe")==0)user=active;
   }
   if(process)CloseHandle(process);
  }
  RegCloseKey(key);
 }
 return detectVideoModeWithActiveUser(steamRoot,user,state);
}

}

