#include "../Native/Full/GameResolution.h"
#include <cassert>
using namespace gameresolution;
int main(){auto p=parse(L"PUBG","ResolutionSizeX=1920\nResolutionSizeY=1080\nFullscreenMode=0\n");assert(p.status==Status::Found&&p.width==1920&&p.height==1080&&p.safeForDisplaySwitch&&p.hertz==0);auto b=parse(L"PUBG","ResolutionSizeX=1920\nResolutionSizeY=1080\nFullscreenMode=1\n");assert(b.status==Status::Found&&!b.safeForDisplaySwitch);assert(parse(L"PUBG","ResolutionSizeX=2\nResolutionSizeY=1080\n").status==Status::Invalid);assert(parse(L"PUBG","ResolutionSizeX=1920\nResolutionSizeX=1280\nResolutionSizeY=1080\n").status==Status::Invalid);auto a=parse(L"Apex","\"setting.defaultres\" \"2560\"\n\"setting.defaultresheight\" \"1440\"\n\"setting.fullscreen\" \"1\"\n\"setting.nowindowborder\" \"0\"\n");assert(a.status==Status::Found&&a.width==2560&&a.safeForDisplaySwitch);auto ow=parse(L"Overwatch","FullScreenWidth = \"1920\"\nFullScreenHeight = \"1080\"\n");assert(ow.status==Status::Found&&!ow.safeForDisplaySwitch);
 auto siege=parse(L"Siege","\xEF\xBB\xBF[DISPLAY_SETTINGS]\r\nResolutionWidth=2560\r\nResolutionHeight=1440\r\nRefreshRate=144.001\r\nWindowMode=0\r\n");
 assert(siege.status==Status::Found&&siege.width==2560&&siege.height==1440&&!siege.safeForDisplaySwitch&&siege.hertz==144.001);
 auto splitMode=parse(L"PUBG","ResolutionSizeX=1920\nResolutionSizeY=1080\nFullscreenMode=\n0\n");
 assert(splitMode.status==Status::Found&&!splitMode.safeForDisplaySwitch);

 auto owHz=parse(L"Overwatch","FullScreenWidth = \"1920\"\nFullScreenHeight = \"1080\"\nFullScreenRefresh = \"165\"\n");
 assert(owHz.status==Status::Found&&owHz.hertz==165&&!owHz.safeForDisplaySwitch);
 auto conflictingMode=parse(L"Valorant","ResolutionSizeX=1920\nResolutionSizeY=1080\nFullscreenMode=0\nFullscreenMode=\"0\n");
 assert(conflictingMode.status==Status::Found&&!conflictingMode.safeForDisplaySwitch);
 assert(parse(L"COD","").status==Status::Unsupported);assert(parse(L"PUBG",std::string(1024*1024+1,'x')).status==Status::Invalid);}
