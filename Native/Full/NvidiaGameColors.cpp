#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "NvidiaGameColors.h"
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <set>
#include <vector>

namespace nvidiagamecolors {
namespace {
using amdgamecolors::Limits;
using amdgamecolors::Snapshot;
using amdgamecolors::Values;

constexpr std::size_t hueIndex=2, vibranceIndex=4;
constexpr std::uint32_t hueBit=1u<<hueIndex, vibranceBit=1u<<vibranceIndex;
constexpr std::uint32_t supportedBits=hueBit|vibranceBit;

struct VibranceInfo {
    std::uint32_t version=0x00010014;
    std::int32_t current=0, minimum=0, maximum=0, initial=0;
};
struct HueInfo {
    std::uint32_t version=0x0001000c;
    std::int32_t current=0, initial=0;
};
static_assert(sizeof(VibranceInfo)==20 && sizeof(HueInfo)==12);

using Handle=void*;
using Status=int;
using Query=void* (__cdecl*)(std::uint32_t);
using Lifecycle=Status (__cdecl*)();
using Associate=Status (__cdecl*)(const char*,Handle*);
using Vibrance=Status (__cdecl*)(Handle,std::uint32_t,VibranceInfo*);
using ReadHue=Status (__cdecl*)(Handle,std::uint32_t,HueInfo*);
using WriteHue=Status (__cdecl*)(Handle,std::uint32_t,std::int32_t);

template<typename Function,typename Address>
Function pointer(Address address) {
    static_assert(sizeof(Function)==sizeof(Address));
    Function function=nullptr;
    std::memcpy(&function,&address,sizeof(function));
    return function;
}

class Driver {
public:
    Driver(){
        wchar_t systemDirectory[MAX_PATH]{};
        const UINT length=GetSystemDirectoryW(systemDirectory,MAX_PATH);
        if(!length||length>=MAX_PATH)return;
        const std::wstring filename=std::wstring(systemDirectory,length)+L"\\nvapi64.dll";
        module_=LoadLibraryExW(filename.c_str(),nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!module_)return;
        const auto query=pointer<Query>(GetProcAddress(module_,"nvapi_QueryInterface"));
        if(!query)return;
        const auto initialize=pointer<Lifecycle>(query(0x0150e828));
        unload_=pointer<Lifecycle>(query(0xd22bdd7e));
        associate=pointer<Associate>(query(0x35c29134));
        if(!initialize||!unload_||!associate||initialize()!=0)return;
        initialized_=true;

        // The installed NVAPI user-mode library exposes these optional entrypoints.
        // ABI references: falahati/NvAPIWrapper, Native/Delegates/Display.cs and Display/Structures.
        getVibrance=pointer<Vibrance>(query(0x0e45002d));
        setVibrance=pointer<Vibrance>(query(0x4a82c2b1));
        getHue=pointer<ReadHue>(query(0x95b64341));
        setHue=pointer<WriteHue>(query(0xf5a0f22c));
    }
    ~Driver(){
        if(initialized_)unload_();
        if(module_)FreeLibrary(module_);
    }
    Driver(const Driver&)=delete;
    Driver& operator=(const Driver&)=delete;

    bool ready()const{return initialized_&&((getVibrance&&setVibrance)||(getHue&&setHue));}

    Associate associate=nullptr;
    Vibrance getVibrance=nullptr, setVibrance=nullptr;
    ReadHue getHue=nullptr;
    WriteHue setHue=nullptr;
private:
    HMODULE module_=nullptr;
    Lifecycle unload_=nullptr;
    bool initialized_=false;
};

std::wstring upperAscii(std::wstring text){
    for(auto& character:text)
        if(character>=L'a'&&character<=L'z')character-=L'a'-L'A';
    return text;
}

template<std::size_t N>
std::wstring deviceName(const wchar_t (&buffer)[N]){
    const auto end=std::find(buffer,buffer+N,L'\0');
    return end==buffer+N?std::wstring{}:std::wstring(buffer,end);
}

std::wstring primaryName(){
    std::wstring name;
    for(DWORD index=0;;++index){
        DISPLAY_DEVICEW device{};
        device.cb=sizeof(device);
        if(!EnumDisplayDevicesW(nullptr,index,&device,0))break;
        constexpr DWORD flags=DISPLAY_DEVICE_PRIMARY_DEVICE|DISPLAY_DEVICE_ATTACHED_TO_DESKTOP;
        if((device.StateFlags&flags)!=flags||(device.StateFlags&DISPLAY_DEVICE_MIRRORING_DRIVER))continue;
        if(!name.empty())return {};
        name=upperAscii(deviceName(device.DeviceName));
        if(name.empty())return {};
    }
    return name;
}

bool activePaths(std::vector<DISPLAYCONFIG_PATH_INFO>& paths){
    for(int attempt=0;attempt<3;++attempt){
        UINT32 pathCount=0,modeCount=0;
        if(GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&pathCount,&modeCount)!=ERROR_SUCCESS
           ||!pathCount||pathCount>64||!modeCount||modeCount>512)return false;
        paths.resize(pathCount);
        std::vector<DISPLAYCONFIG_MODE_INFO> modes(modeCount);
        const auto status=QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&pathCount,paths.data(),&modeCount,modes.data(),nullptr);
        if(status==ERROR_INSUFFICIENT_BUFFER)continue;
        if(status!=ERROR_SUCCESS||pathCount>paths.size())return false;
        paths.resize(pathCount);
        return !paths.empty();
    }
    return false;
}

bool standardColor(const DISPLAYCONFIG_PATH_TARGET_INFO& target){
    // DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO ABI, including SDK versions that omit this type.
    struct AdvancedColor {
        DISPLAYCONFIG_DEVICE_INFO_HEADER header;
        UINT32 flags, encoding, bitsPerChannel;
    };
    static_assert(sizeof(AdvancedColor)==sizeof(DISPLAYCONFIG_DEVICE_INFO_HEADER)+12);
    constexpr auto getAdvancedColor=static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(9);
    constexpr UINT32 advancedColorEnabled=1u<<1, wideColorEnforced=1u<<2;
    AdvancedColor color{{getAdvancedColor,sizeof(color),target.adapterId,target.id},0,0,0};
    return DisplayConfigGetDeviceInfo(&color.header)==ERROR_SUCCESS
        && !(color.flags&(advancedColorEnabled|wideColorEnforced));
}

struct Target {
    std::wstring identity;
    Handle handle=nullptr;
};

bool resolve(const Driver& driver,Target& target){
    if(!driver.ready())return false;
    const auto primary=primaryName();
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    if(primary.empty()||!activePaths(paths))return false;
    const DISPLAYCONFIG_PATH_INFO* mainPath=nullptr;
    std::set<std::wstring> sources, targets;
    std::wstring mainMonitor;
    for(const auto& path:paths){
        DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
        source.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(source),path.sourceInfo.adapterId,path.sourceInfo.id};
        DISPLAYCONFIG_TARGET_DEVICE_NAME monitor{};
        monitor.header={DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,sizeof(monitor),path.targetInfo.adapterId,path.targetInfo.id};
        if(!path.targetInfo.targetAvailable||DisplayConfigGetDeviceInfo(&source.header)!=ERROR_SUCCESS
           || DisplayConfigGetDeviceInfo(&monitor.header)!=ERROR_SUCCESS)return false;
        auto name=upperAscii(deviceName(source.viewGdiDeviceName));
        auto monitorPath=upperAscii(deviceName(monitor.monitorDevicePath));
        if(name.empty()||monitorPath.empty()||!sources.insert(name).second||!targets.insert(monitorPath).second)return false;
        if(name!=primary)continue;
        mainPath=&path;
        mainMonitor=std::move(monitorPath);
    }
    if(!mainPath)return false;
    const auto& source=mainPath->sourceInfo;
    const auto& monitor=mainPath->targetInfo;
    if(source.adapterId.LowPart!=monitor.adapterId.LowPart||source.adapterId.HighPart!=monitor.adapterId.HighPart
       || !standardColor(monitor))return false;
    DISPLAYCONFIG_ADAPTER_NAME adapter{};
    adapter.header={DISPLAYCONFIG_DEVICE_INFO_GET_ADAPTER_NAME,sizeof(adapter),monitor.adapterId,0};
    if(DisplayConfigGetDeviceInfo(&adapter.header)!=ERROR_SUCCESS)return false;
    const auto adapterPath=upperAscii(deviceName(adapter.adapterDevicePath));
    if(adapterPath.rfind(L"\\\\?\\PCI#VEN_10DE&",0)!=0)return false;

    std::string gdiName;
    for(const wchar_t character:primary){
        if(character>127)return false;
        gdiName.push_back(static_cast<char>(character));
    }
    Handle handle=nullptr;
    if(driver.associate(gdiName.c_str(),&handle)!=0||!handle)return false;
    target={L"nvidia:"+adapterPath+L"|"+mainMonitor,handle};
    return true;
}

bool within(int value,int minimum,int maximum){
    return value>=minimum&&value<=maximum;
}

bool observe(const Driver& driver,const Target& target,Snapshot& current,Limits& limits,Values& defaults){
    Snapshot found;
    found.identity=target.identity;
    found.controls=0;
    Limits ranges;
    ranges.fill({0,0,1});
    Values initial{};

    // Output zero designates the output associated with the explicitly named handle.
    HueInfo hue;
    if(driver.getHue&&driver.setHue&&driver.getHue(target.handle,0,&hue)==0
       &&within(hue.current,0,359)&&within(hue.initial,0,359)){
        found.controls|=hueBit;
        found.values[hueIndex]=hue.current;
        ranges[hueIndex]={0,359,1};
        initial[hueIndex]=hue.initial;
    }

    VibranceInfo vibrance;
    constexpr int minSafe=-100, maxSafe=100;
    if(driver.getVibrance&&driver.setVibrance&&driver.getVibrance(target.handle,0,&vibrance)==0
       &&vibrance.minimum>=minSafe&&vibrance.maximum<=maxSafe&&vibrance.minimum<vibrance.maximum
       &&within(vibrance.current,vibrance.minimum,vibrance.maximum)
       &&within(vibrance.initial,vibrance.minimum,vibrance.maximum)){
        found.controls|=vibranceBit;
        found.values[vibranceIndex]=vibrance.current;
        ranges[vibranceIndex]={vibrance.minimum,vibrance.maximum,1};
        initial[vibranceIndex]=vibrance.initial;
    }
    if(!found.controls)return false;
    current=std::move(found);
    limits=ranges;
    defaults=initial;
    return true;
}

bool read(Snapshot& current,Limits& limits,Values& defaults){
    Driver driver;
    Target target;
    return resolve(driver,target)&&observe(driver,target,current,limits,defaults);
}

bool validState(const Snapshot& target,const Snapshot& current,const Limits& limits){
    if(target.identity!=current.identity||target.controls!=current.controls)return false;
    for(std::size_t index=0;index<target.values.size();++index)
        if(!within(target.values[index],limits[index].min,limits[index].max))return false;
    return true;
}
}

bool detect(Values& defaults,Limits& limits){
    Snapshot current;
    return read(current,limits,defaults);
}

bool inspect(Snapshot& current,Limits& limits){
    Values defaults;
    return read(current,limits,defaults);
}

bool apply(const Snapshot& requested){
    if(!requested.controls||(requested.controls&~supportedBits)||requested.legacyMaster
       || requested.temperatureEnabled)return false;

    Driver driver;
    Target target;
    Snapshot current;
    Limits limits;
    Values defaults;
    if(!resolve(driver,target)||!observe(driver,target,current,limits,defaults)||!validState(requested,current,limits))
        return false;

    if((requested.controls&hueBit)&&current.values[hueIndex]!=requested.values[hueIndex]){
        if(driver.setHue(target.handle,0,requested.values[hueIndex])!=0)return false;
        // Rebind after the first write in case a topology change invalidated the handle.
        if(!resolve(driver,target)||!observe(driver,target,current,limits,defaults)||!validState(requested,current,limits)
           ||current.values[hueIndex]!=requested.values[hueIndex])return false;
    }
    if((requested.controls&vibranceBit)&&current.values[vibranceIndex]!=requested.values[vibranceIndex]){
        VibranceInfo level;
        level.current=requested.values[vibranceIndex];
        if(driver.setVibrance(target.handle,0,&level)!=0)return false;
    }

    return resolve(driver,target)&&observe(driver,target,current,limits,defaults)
        && validState(requested,current,limits)&&current.values==requested.values;
}
}
