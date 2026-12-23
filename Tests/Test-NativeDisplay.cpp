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
 using launcher::PrimaryModeSupport;
 DEVMODEW desktop{};
 desktop.dmPelsWidth=2560;desktop.dmPelsHeight=1440;desktop.dmDisplayFrequency=200;desktop.dmBitsPerPel=32;
 auto requested=desktop;
 requested.dmPelsWidth=1920;
 auto fallback=requested;
 fallback.dmDisplayFrequency=144;
 DEVMODEW chosen{};
 launcher::RefreshStrategy strategy{};
 std::vector<unsigned> tested;
 const auto accepted=launcher::selectTestedDisplayMode(desktop,{requested,fallback},1920,1440,200,chosen,strategy,
  [&](const auto& candidate){
   tested.push_back(candidate.dmDisplayFrequency);
   return candidate.dmDisplayFrequency==144?DISP_CHANGE_SUCCESSFUL:DISP_CHANGE_BADMODE;
  });
 assert((accepted==PrimaryModeSupport::Supported&&chosen.dmDisplayFrequency==144&&tested==std::vector<unsigned>{200,144}));
 assert(launcher::selectTestedDisplayMode(desktop,{requested},1920,1440,0,chosen,strategy,
  [](const auto&){return DISP_CHANGE_BADMODE;})==PrimaryModeSupport::Unsupported);
 assert(launcher::selectTestedDisplayMode(desktop,{requested},1920,1440,0,chosen,strategy,
  [](const auto&){return DISP_CHANGE_FAILED;})==PrimaryModeSupport::Unavailable);
 assert(launcher::selectTestedDisplayMode(desktop,{requested},12345,6789,0,chosen,strategy,
  [](const auto&)->LONG{assert(false);return DISP_CHANGE_FAILED;})==PrimaryModeSupport::Unsupported);
 auto screens = launcher::monitors();
 DEVMODEW current{}; std::wstring device;
 if (!screens.empty()) { assert(launcher::currentPrimaryMode(current, device)); assert(!device.empty()); assert(current.dmPelsWidth && current.dmPelsHeight); }
 std::cout << "Video parser and read-only monitor checks passed; displays: " << screens.size() << "\n";
}
