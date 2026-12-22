#include "../Native/Full/VideoMode.h"
#include "../Native/Full/Display.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
 using launcher::parseVideoMode;
 auto mode = parseVideoMode("\"setting.defaultres\" \"1920\"\n\"setting.defaultresheight\" \"1440\"\n\"setting.refreshrate_numerator\" \"200000\"\n\"setting.refreshrate_denominator\" \"1000\"\n");
 assert(mode && mode->width == 1920 && mode->height == 1440 && mode->hertz && std::abs(*mode->hertz - 200) < 0.001);
 assert(!parseVideoMode("\"setting.defaultres\" \"1920\"\n"));
 assert(!parseVideoMode("\"setting.defaultres\" \"1920\"\n\"setting.defaultres\" \"1280\"\n\"setting.defaultresheight\" \"1440\"\n"));
 assert(!parseVideoMode("\"setting.defaultres\" \"10\"\n\"setting.defaultresheight\" \"1440\"\n"));
 auto noRate = parseVideoMode("\"setting.defaultres\" \"2560\"\n\"setting.defaultresheight\" \"1440\"\n\"setting.refreshrate_numerator\" \"200\"\n\"setting.refreshrate_denominator\" \"0\"\n");
 assert(noRate && !noRate->hertz);
 auto screens = launcher::monitors();
 DEVMODEW current{}; std::wstring device;
 if (!screens.empty()) { assert(launcher::currentPrimaryMode(current, device)); assert(!device.empty()); assert(current.dmPelsWidth && current.dmPelsHeight); }
 std::cout << "Video parser and read-only monitor checks passed; displays: " << screens.size() << "\n";
}
