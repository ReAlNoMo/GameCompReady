// Isolated parser tests: does not call load/save or touch real user settings.
#include "../Native/Full/Profile.cpp"
#include <cassert>
int main() {
    std::wstring json=LR"({"Version":1,"Active":"Test","Programs":{"Steam":"C:\\Steam\\steam.exe"},"Profiles":[{"Name":"Test","Apps":["CS2","FACEIT"],"ApplyGameResolution":false}]})";
    profiles::Parser parser{json}; auto parsed=parser.value(); profiles::Settings settings; profiles::decode(parsed,settings);
    assert(settings.active==L"Test"); assert(settings.profiles.size()==1); assert(settings.profiles[0].apps.size()==2); assert(!settings.profiles[0].applyResolution); assert(settings.programs[L"Steam"]==L"C:\\Steam\\steam.exe");
    assert(!profiles::resolutionEnabled(settings.profiles[0],L"CS2")); assert(!profiles::resolutionEnabled(settings.profiles[0],L"PUBG")); profiles::setResolutionEnabled(settings.profiles[0],L"PUBG",true); assert(profiles::resolutionEnabled(settings.profiles[0],L"PUBG")); profiles::setResolutionEnabled(settings.profiles[0],L"CS2",true); assert(settings.profiles[0].applyResolution);
    auto escaped=profiles::quote(L"a\"b\\c"); profiles::Parser quoted{escaped}; assert(quoted.value().s==L"a\"b\\c");
    std::wstring bad=L"{"; bool failed=false; try { profiles::Parser invalid{bad}; invalid.value(); } catch (...) { failed=true; } assert(failed);
}
