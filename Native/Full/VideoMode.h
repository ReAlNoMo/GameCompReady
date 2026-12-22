#pragma once
#include <optional>
#include <string>
#include <string_view>

namespace launcher {
struct VideoMode {
    unsigned width;
    unsigned height;
    std::optional<double> hertz;
};

// Parse the game's key/value configuration without choosing a Steam account.
std::optional<VideoMode> parseVideoMode(std::string_view contents);
}

namespace launcher {
// The optional active user must already be validated against a live same-session Steam process.
std::optional<VideoMode> detectVideoModeWithActiveUser(const std::wstring& steamRoot, std::optional<unsigned> activeUser, std::wstring& state);
// steamRoot is the Steam installation directory. Returns no mode on ambiguous accounts.
std::optional<VideoMode> detectVideoMode(const std::wstring& steamRoot, std::wstring& state);
}
