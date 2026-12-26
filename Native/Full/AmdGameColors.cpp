#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "AmdGameColors.h"
#include <windows.h>
#include <shlobj.h>
#include <uiautomation.h>
#include <softpub.h>
#include <wintrust.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <memory>
#include <set>
#include <vector>

namespace amdgamecolors {
namespace {

// Stable Windows ABI declarations for the public AMD Display Library (ADL) API.
constexpr size_t adlNameSize=256;
struct AdlAdapter {
    int size, index;
    char udid[adlNameSize];
    int bus, device, function, vendor;
    char adapterName[adlNameSize], windowsName[adlNameSize];
    int present, exists;
    char driverPath[adlNameSize], extendedDriverPath[adlNameSize], pnp[adlNameSize];
    int windowsIndex;
};
struct AdlDisplay {
    int logical, physical, logicalAdapter, physicalAdapter, controller;
    char name[adlNameSize], manufacturer[adlNameSize];
    int type, outputType, connector, mask, flags;
};
static_assert(sizeof(AdlAdapter)==1572 && sizeof(AdlDisplay)==552);
constexpr int connectedAndMapped=3;
constexpr int temperatureFromEdid=1<<5, temperatureFromUser=1<<6;
constexpr std::array<int,5> colors{1<<4,1<<0,1<<3,1<<1,1<<2};

template<class T> T loadProc(HMODULE module,const char* name) {
    FARPROC raw=GetProcAddress(module,name);
    T result=nullptr;
    static_assert(sizeof(raw)==sizeof(result));
    std::memcpy(&result,&raw,sizeof(result));
    return result;
}
void* WINAPI allocateAdl(int bytes) {
    return bytes>0?std::malloc(static_cast<size_t>(bytes)):nullptr;
}
struct Adl {
    Adl():module(LoadLibraryExW(L"atiadlxx.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        if(!module)return;
        auto create=loadProc<int(*)(decltype(&allocateAdl),int,void**)>(module,"ADL2_Main_Control_Create");
        destroy=loadProc<int(*)(void*)>(module,"ADL2_Main_Control_Destroy");
        number=loadProc<int(*)(void*,int*)>(module,"ADL2_Adapter_NumberOfAdapters_Get");
        adapters=loadProc<int(*)(void*,AdlAdapter*,int)>(module,"ADL2_Adapter_AdapterInfo_Get");
        displays=loadProc<int(*)(void*,int,int*,AdlDisplay**,int)>(module,"ADL2_Display_DisplayInfo_Get");
        gpuScaling=loadProc<int(*)(void*,int,int,int*,int*,int*)>(module,"ADL2_DFP_GPUScalingEnable_Get");
        get=loadProc<int(*)(void*,int,int,int,int*,int*,int*,int*,int*)>(module,"ADL2_Display_Color_Get");
        set=loadProc<int(*)(void*,int,int,int,int)>(module,"ADL2_Display_Color_Set");
        temperatureSource=loadProc<int(*)(void*,int,int,int*)>(module,"ADL2_Display_ColorTemperatureSource_Get");
        setTemperatureSource=loadProc<int(*)(void*,int,int,int)>(module,"ADL2_Display_ColorTemperatureSource_Set");
        if(create&&destroy&&number&&adapters&&displays&&get&&set&&temperatureSource)
            ready=create(allocateAdl,1,&context)==0 && context;
    }
    ~Adl() {
        if(context&&destroy)destroy(context);
        if(module)FreeLibrary(module);
    }
    Adl(const Adl&)=delete;
    Adl& operator=(const Adl&)=delete;

    HMODULE module=nullptr;
    void* context=nullptr;
    bool ready=false;
    int (*destroy)(void*)=nullptr;
    int (*number)(void*,int*)=nullptr;
    int (*adapters)(void*,AdlAdapter*,int)=nullptr;
    int (*displays)(void*,int,int*,AdlDisplay**,int)=nullptr;
    int (*gpuScaling)(void*,int,int,int*,int*,int*)=nullptr;
    int (*get)(void*,int,int,int,int*,int*,int*,int*,int*)=nullptr;
    int (*set)(void*,int,int,int,int)=nullptr;
    int (*temperatureSource)(void*,int,int,int*)=nullptr;
    int (*setTemperatureSource)(void*,int,int,int)=nullptr;
};

struct Target {
    std::wstring identity;
    int adapter=-1, display=-1;
    bool gpuScaling=false;
    int outputs=0;
};

bool windowsTargets(std::wstring& mainName,std::wstring& identity,std::set<std::wstring>& activeNames) {
    for(DWORD index=0;;++index){
        DISPLAY_DEVICEW adapter{};
        adapter.cb=sizeof(adapter);
        if(!EnumDisplayDevicesW(nullptr,index,&adapter,0))break;
        constexpr DWORD required=DISPLAY_DEVICE_PRIMARY_DEVICE|DISPLAY_DEVICE_ATTACHED_TO_DESKTOP;
        if((adapter.StateFlags&required)!=required || (adapter.StateFlags&DISPLAY_DEVICE_MIRRORING_DRIVER))continue;
        if(!mainName.empty())return false;
        mainName=adapter.DeviceName;
    }
    UINT32 pathCount=0,modeCount=0;
    if(mainName.empty()||GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&pathCount,&modeCount)!=ERROR_SUCCESS
        ||pathCount==0||pathCount>64||modeCount==0||modeCount>512)return false;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(pathCount);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(modeCount);
    if(QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&pathCount,paths.data(),&modeCount,modes.data(),nullptr)!=ERROR_SUCCESS)
        return false;
    for(UINT32 index=0;index<pathCount;++index){
        const auto& path=paths[index];
        DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
        source.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(source),path.sourceInfo.adapterId,path.sourceInfo.id};
        if(DisplayConfigGetDeviceInfo(&source.header)!=ERROR_SUCCESS||!*source.viewGdiDeviceName
            ||!activeNames.insert(source.viewGdiDeviceName).second)return false;
        if(_wcsicmp(mainName.c_str(),source.viewGdiDeviceName))continue;
        DISPLAYCONFIG_TARGET_DEVICE_NAME target{};
        target.header={DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,sizeof(target),path.targetInfo.adapterId,path.targetInfo.id};
        if(!identity.empty()||!path.targetInfo.targetAvailable||DisplayConfigGetDeviceInfo(&target.header)!=ERROR_SUCCESS
            ||!*target.monitorDevicePath)return false;
        identity=target.monitorDevicePath;
    }
    return !identity.empty();
}

std::wstring windowsName(const AdlAdapter& adapter){
    wchar_t buffer[adlNameSize]{};
    const auto end=std::find(std::begin(adapter.windowsName),std::end(adapter.windowsName),'\0');
    if(end==std::end(adapter.windowsName)||end==std::begin(adapter.windowsName))return {};
    const int n=MultiByteToWideChar(CP_ACP,0,adapter.windowsName,static_cast<int>(end-std::begin(adapter.windowsName)),
                                  buffer,static_cast<int>(std::size(buffer)));
    return n>0?std::wstring(buffer,n):std::wstring();
}

bool resolve(const Adl& adl,Target& target,bool legacy=false){
    if(!adl.ready)return false;
    std::wstring mainName, identity;
    std::set<std::wstring> activeNames;
    if(!windowsTargets(mainName,identity,activeNames))return false;
    int count=0;
    if(adl.number(adl.context,&count)||count<1||count>128)return false;
    std::vector<AdlAdapter> adapters(static_cast<size_t>(count));
    for(auto& adapter:adapters)adapter.size=sizeof(adapter);
    if(adl.adapters(adl.context,adapters.data(),count*static_cast<int>(sizeof(AdlAdapter))))return false;
    auto main=std::find_if(adapters.begin(),adapters.end(),[&](const AdlAdapter& entry){
        return entry.present && !_wcsicmp(mainName.c_str(),windowsName(entry).c_str());
    });
    if(main==adapters.end())return false;
    Target candidate;
    candidate.identity=std::move(identity);
    candidate.adapter=main->index;
    int num=0;
    AdlDisplay* items=nullptr;
    const auto displayCode=adl.displays(adl.context,candidate.adapter,&num,&items,0);
    std::unique_ptr<AdlDisplay,decltype(&std::free)> owned(items,std::free);
    if(displayCode||!items||num<1||num>256)return false;
    std::set<std::pair<int,int>> physicalOutputs;
    int on=0, off=0;
    for(int index=0;index<num;++index){
        const auto& item=items[index];
        if((item.flags&connectedAndMapped)!=connectedAndMapped)continue;
        if(!physicalOutputs.emplace(item.physicalAdapter,item.physical).second)return false;
        const auto matchesItem=[&](const AdlAdapter& entry){
            return entry.present && entry.index==item.logicalAdapter;
        };
        auto adapter=std::find_if(adapters.begin(),adapters.end(),matchesItem);
        if(adapter==adapters.end()||std::find_if(adapter+1,adapters.end(),matchesItem)!=adapters.end())return false;
        const auto gdiName=windowsName(*adapter);
        auto active=std::find_if(activeNames.begin(),activeNames.end(),[&](const auto& device){
            return _wcsicmp(device.c_str(),gdiName.c_str())==0;
        });
        if(active==activeNames.end())return false;
        activeNames.erase(active);
        int value=0;
        if(legacy){
            int supported=0,fallback=0;
            if(!adl.gpuScaling||adl.gpuScaling(adl.context,item.logicalAdapter,item.logical,&supported,&value,&fallback)
                ||!supported||(value!=0&&value!=1))return false;
            if(value)++on;else ++off;
        }
        if(item.logicalAdapter!=candidate.adapter)continue;
        if(candidate.display!=-1||_wcsicmp(gdiName.c_str(),mainName.c_str()))return false;
        candidate.display=item.logical;
        candidate.gpuScaling=value!=0;
    }
    // Adrenalin does not expose a stable UIA monitor ID. A GPU-scaling state
    // unique among all mapped outputs proves which output its open panel controls.
    if(!activeNames.empty()||candidate.display<0||(legacy&&(candidate.gpuScaling?on:off)!=1))return false;
    candidate.outputs=on+off;
    target=std::move(candidate);
    return true;
}

template<class T> struct Release {
    void operator()(T* ptr)const {if(ptr)ptr->Release();}
};
template<class T> using Com=std::unique_ptr<T,Release<T>>;

bool amdSignature(const std::wstring& path) {
    WINTRUST_FILE_INFO file{};
    file.cbStruct=sizeof(file);
    file.pcwszFilePath=path.c_str();
    WINTRUST_DATA data{};
    data.cbStruct=sizeof(data);
    data.dwUIChoice=WTD_UI_NONE;
    data.fdwRevocationChecks=WTD_REVOKE_NONE;
    data.dwUnionChoice=WTD_CHOICE_FILE;
    data.pFile=&file;
    data.dwStateAction=WTD_STATEACTION_VERIFY;
    data.dwProvFlags=WTD_CACHE_ONLY_URL_RETRIEVAL;
    GUID policy=WINTRUST_ACTION_GENERIC_VERIFY_V2;
    bool valid=false;
    if(WinVerifyTrust(reinterpret_cast<HWND>(INVALID_HANDLE_VALUE),&policy,&data)==ERROR_SUCCESS){
        auto* provider=WTHelperProvDataFromStateData(data.hWVTStateData);
        auto* signer=provider?WTHelperGetProvSignerFromChain(provider,0,FALSE,0):nullptr;
        auto* certificate=signer&&signer->csCertChain?signer->pasCertChain[0].pCert:nullptr;
        wchar_t publisher[128]{};
        if(certificate&&CertGetNameStringW(certificate,CERT_NAME_ATTR_TYPE,0,const_cast<char*>(szOID_ORGANIZATION_NAME),
                                          publisher,static_cast<DWORD>(std::size(publisher)))>1)
            valid=_wcsicmp(publisher,L"Advanced Micro Devices")==0||_wcsicmp(publisher,L"Advanced Micro Devices, Inc.")==0;
    }
    data.dwStateAction=WTD_STATEACTION_CLOSE;
    WinVerifyTrust(reinterpret_cast<HWND>(INVALID_HANDLE_VALUE),&policy,&data);
    return valid;
}

std::wstring trustedAppPath(){
    PWSTR programFiles=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFiles,0,nullptr,&programFiles)))return {};
    const std::wstring path=std::wstring(programFiles)+L"\\AMD\\CNext\\CNext\\RadeonSoftware.exe";
    CoTaskMemFree(programFiles);
    return amdSignature(path)?path:std::wstring();
}

struct App {
    std::wstring path;
    DWORD session=0, pid=0;
    HWND window=nullptr;
    bool duplicate=false;
};
BOOL CALLBACK findWindow(HWND window,LPARAM value) {
    auto& app=*reinterpret_cast<App*>(value);
    wchar_t title[128]{};
    if(!GetWindowTextW(window,title,static_cast<int>(std::size(title)))
        ||wcscmp(title,L"AMD Software: Adrenalin Edition"))return TRUE;
    DWORD pid=0,session=0;
    GetWindowThreadProcessId(window,&pid);
    if(!pid||!ProcessIdToSessionId(pid,&session)||session!=app.session)return TRUE;
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return TRUE;
    wchar_t path[32768]{};
    DWORD length=static_cast<DWORD>(std::size(path));
    const bool match=QueryFullProcessImageNameW(process,0,path,&length)&&_wcsicmp(path,app.path.c_str())==0;
    CloseHandle(process);
    if(!match)return TRUE;
    if(app.window){app.duplicate=true;return FALSE;}
    app.window=window;app.pid=pid;
    return TRUE;
}

bool appWindowMatches(const App& app){
    DWORD pid=0;
    return app.window&&GetWindowThreadProcessId(app.window,&pid)&&pid==app.pid;
}

bool findAppWindow(App& app){
    app.window=nullptr;
    app.pid=0;
    app.duplicate=false;
    EnumWindows(findWindow,reinterpret_cast<LPARAM>(&app));
    return app.window&&!app.duplicate;
}

bool startApp(const std::wstring& path){
    STARTUPINFOW startup{};
    startup.cb=sizeof(startup);
    startup.dwFlags=STARTF_USESHOWWINDOW;
    startup.wShowWindow=SW_SHOWNOACTIVATE;
    PROCESS_INFORMATION process{};
    if(!CreateProcessW(path.c_str(),nullptr,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process))
        return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

struct UiSession {
    UiSession(){
        const auto init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        undoCom=SUCCEEDED(init);
        if(FAILED(init)&&init!=RPC_E_CHANGED_MODE)return;
        app.path=trustedAppPath();
        if(app.path.empty()||!ProcessIdToSessionId(GetCurrentProcessId(),&app.session))return;
        IUIAutomation2* object=nullptr;
        if(FAILED(CoCreateInstance(CLSID_CUIAutomation8,nullptr,CLSCTX_INPROC_SERVER,IID_IUIAutomation2,
                                   reinterpret_cast<void**>(&object)))||!object)return;
        automation.reset(object);
        if(FAILED(automation->put_ConnectionTimeout(800))||FAILED(automation->put_TransactionTimeout(1200)))
            automation.reset();
    }

    ~UiSession(){
        if(restore>=0&&appWindowMatches(app))ShowWindowAsync(app.window,restore);
        automation.reset();
        if(undoCom)CoUninitialize();
    }

    bool acquire(){
        if(!automation)return false;
        if(appWindowMatches(app))return !app.duplicate;
        restore=-1;
        if(findAppWindow(app))return true;
        if(app.duplicate||!startApp(app.path))return false;
        for(unsigned attempt=0;attempt<60;++attempt){
            if(findAppWindow(app)){
                restore=SW_HIDE;
                return true;
            }
            if(app.duplicate)return false;
            Sleep(50);
        }
        return false;
    }

    bool reveal(){
        if(!appWindowMatches(app))return false;
        const bool hidden=!IsWindowVisible(app.window);
        const bool minimized=IsIconic(app.window);
        if(!hidden&&!minimized)return true;
        if(restore<0)restore=hidden?SW_HIDE:SW_SHOWMINNOACTIVE;
        // Showing a tray window with ShowWindowAsync exposes an empty Qt shell.
        // Running the signed executable lets AMD wake its own existing UI.
        return startApp(app.path);
    }

    UiSession(const UiSession&)=delete;
    UiSession& operator=(const UiSession&)=delete;

    App app;
    Com<IUIAutomation2> automation;
    int restore=-1;
    bool undoCom=false;
};

thread_local unsigned operationDepth=0;
thread_local std::unique_ptr<UiSession> operationUi;

UiSession& session(){
    if(!operationUi)operationUi=std::make_unique<UiSession>();
    return *operationUi;
}

Com<IUIAutomationElementArray> findControls(const UiSession& ui,CONTROLTYPEID type=0){
    if(!ui.automation||!appWindowMatches(ui.app))return {};
    IUIAutomationElement* element=nullptr;
    if(FAILED(ui.automation->ElementFromHandle(ui.app.window,&element))||!element)return {};
    Com<IUIAutomationElement> root(element);
    IUIAutomationCondition* condition=nullptr;
    VARIANT value{};
    value.vt=VT_I4;
    value.lVal=type;
    const auto hr=type?ui.automation->CreatePropertyCondition(UIA_ControlTypePropertyId,value,&condition)
                      :ui.automation->CreateTrueCondition(&condition);
    if(FAILED(hr)||!condition)return {};
    Com<IUIAutomationCondition> match(condition);
    IUIAutomationElementArray* matches=nullptr;
    if(FAILED(root->FindAll(TreeScope_Descendants,match.get(),&matches)))return {};
    return Com<IUIAutomationElementArray>(matches);
}

struct Panel {
    Com<IUIAutomationTogglePattern> master;
    Com<IUIAutomationTogglePattern> temperature;
};

bool readToggle(IUIAutomationTogglePattern* toggle,bool& value){
    ToggleState current=ToggleState_Indeterminate;
    if(!toggle||FAILED(toggle->get_CurrentToggleState(&current))
       ||(current!=ToggleState_Off&&current!=ToggleState_On))return false;
    value=current==ToggleState_On;
    return true;
}

bool readPanel(const UiSession& ui,Panel& panel,bool& gpuScaling) {
    auto controls=findControls(ui);
    if(!controls)return false;
    int count=0;
    if(FAILED(controls->get_Length(&count))||count<=0||count>512)return false;
    bool globalPage=false;
    Com<IUIAutomationTogglePattern> scaling;
    Panel found;
    for(int i=0;i<count;++i){
        IUIAutomationElement* child=nullptr;
        if(FAILED(controls->GetElement(i,&child))||!child)return false;
        Com<IUIAutomationElement> control(child);
        CONTROLTYPEID type=0;
        if(FAILED(control->get_CurrentControlType(&type))
           ||(type!=UIA_TextControlTypeId&&type!=UIA_CheckBoxControlTypeId))continue;
        BSTR bstr=nullptr;
        if(FAILED(control->get_CurrentName(&bstr)))continue;
        const std::wstring name=bstr?bstr:L"";
        SysFreeString(bstr);
        if(type==UIA_TextControlTypeId){
            if(name==L"Global Display"||name==L"Globale Anzeige"||name==L"Globale Anzeigeeinstellungen")globalPage=true;
            continue;
        }
        auto* destination=name==L"GPU Scaling"||name==L"GPU-Skalierung"?&scaling
            :name==L"Custom Color"||name==L"Benutzerdefinierte Farbe"||name==L"Benutzerdefinierte Farben"?&found.master
            :name==L"Color Temperature Control"||name==L"Farbtemperatursteuerung"||name==L"Farbtemperaturregelung"?&found.temperature
            :nullptr;
        if(!destination)continue;
        if(*destination)return false;
        BOOL enabled=FALSE,offscreen=TRUE;
        if(FAILED(control->get_CurrentIsEnabled(&enabled))||FAILED(control->get_CurrentIsOffscreen(&offscreen)))
            return false;
        if(!enabled||offscreen){
            if(destination==&found.temperature)continue;
            return false;
        }
        IUIAutomationTogglePattern* toggle=nullptr;
        if(FAILED(control->GetCurrentPatternAs(UIA_TogglePatternId,IID_IUIAutomationTogglePattern,
                                               reinterpret_cast<void**>(&toggle)))||!toggle)return false;
        destination->reset(toggle);
    }
    bool gpu=false;
    if(!globalPage||!found.master||!readToggle(scaling.get(),gpu))return false;
    gpuScaling=gpu;
    panel=std::move(found);
    return true;
}

bool readPanel(const UiSession& ui,bool expectedGpuScaling,Panel& panel){
    bool gpu=false;
    return readPanel(ui,panel,gpu)&&gpu==expectedGpuScaling;
}

enum class Navigation { Settings, Display, Monitor };

Com<IUIAutomationInvokePattern> navigationButton(const UiSession& ui,Navigation item,int monitor){
    auto controls=findControls(ui,UIA_ButtonControlTypeId);
    if(!controls)return {};
    int count=0;
    if(FAILED(controls->get_Length(&count))||count<=0||count>512)return {};
    const auto number=std::to_wstring(monitor);
    Com<IUIAutomationInvokePattern> found;
    for(int i=0;i<count;++i){
        IUIAutomationElement* child=nullptr;
        if(FAILED(controls->GetElement(i,&child))||!child)return {};
        Com<IUIAutomationElement> control(child);
        BSTR bstr=nullptr;
        if(FAILED(control->get_CurrentName(&bstr)))continue;
        const std::wstring name=bstr?bstr:L"";
        SysFreeString(bstr);
        const bool matchingName=item==Navigation::Settings?name==L"Settings"||name==L"Einstellungen"
            :item==Navigation::Display?name==L"Display"||name==L"Anzeige"||name==L"Bildschirm"
            :name==L"Display "+number||name==L"Anzeige "+number||name==L"Bildschirm "+number;
        if(!matchingName)continue;
        bstr=nullptr;
        if(FAILED(control->get_CurrentAutomationId(&bstr)))continue;
        const std::wstring id=bstr?bstr:L"";
        SysFreeString(bstr);
        if(id.rfind(L"QApplication.MainDesktopWindow_QMLTYPE_",0)!=0)continue;
        const auto lastComponent=id.substr(id.find_last_of(L'.')+1);
        const bool matchingId=item==Navigation::Settings?lastComponent.rfind(L"IconButton_QMLTYPE_",0)==0
            :id.find(L".Settings_QMLTYPE_")!=std::wstring::npos&&lastComponent.rfind(
                item==Navigation::Display?L"NavigationButton_QMLTYPE_":L"BaseButton_QMLTYPE_",0)==0;
        BOOL enabled=FALSE,offscreen=TRUE;
        if(!matchingId||FAILED(control->get_CurrentIsEnabled(&enabled))||!enabled
           ||FAILED(control->get_CurrentIsOffscreen(&offscreen))||offscreen)continue;
        if(found)return {};
        IUIAutomationInvokePattern* invoke=nullptr;
        if(FAILED(control->GetCurrentPatternAs(UIA_InvokePatternId,IID_IUIAutomationInvokePattern,
                                               reinterpret_cast<void**>(&invoke)))||!invoke)return {};
        found.reset(invoke);
    }
    return found;
}

template<class Check> bool awaitUi(Check check,unsigned timeout=1250){
    const auto deadline=GetTickCount64()+timeout;
    do{
        if(check())return true;
        Sleep(50);
    }while(GetTickCount64()<deadline);
    return false;
}

bool openDisplay(const UiSession& ui,bool& gpu){
    Panel panel;
    const auto readDisplay=[&]{return readPanel(ui,panel,gpu);};
    if(readDisplay())return true;
    auto display=navigationButton(ui,Navigation::Display,0);
    if(!display){
        auto settings=navigationButton(ui,Navigation::Settings,0);
        if(!settings||FAILED(settings->Invoke())
           ||!awaitUi([&]{display=navigationButton(ui,Navigation::Display,0);return bool(display);}))return false;
    }
    return SUCCEEDED(display->Invoke())&&awaitUi(readDisplay);
}

bool prepare(UiSession& ui,const Target& target){
    if(!ui.acquire())return false;
    Panel panel;
    if(readPanel(ui,target.gpuScaling,panel))return true;
    if(!ui.reveal())return false;
    if(!awaitUi([&]{Panel available;bool gpu;return readPanel(ui,available,gpu)
               ||bool(navigationButton(ui,Navigation::Display,0))
               ||bool(navigationButton(ui,Navigation::Settings,0));},3500))return false;
    bool gpu=false;
    if(!openDisplay(ui,gpu))return false;
    if(gpu==target.gpuScaling)return true;
    for(int monitor=1;monitor<=target.outputs;++monitor){
        auto button=navigationButton(ui,Navigation::Monitor,monitor);
        if(button&&SUCCEEDED(button->Invoke())&&awaitUi([&]{return readPanel(ui,target.gpuScaling,panel);}))
            return true;
    }
    return false;
}

bool readValues(const Adl& adl,const Target& target,Snapshot& result,Limits& limits,Values* defaults=nullptr){
    int source=0;
    if(adl.temperatureSource(adl.context,target.adapter,target.display,&source)
       ||(source!=temperatureFromEdid&&source!=temperatureFromUser))return false;
    result.temperatureEnabled=source==temperatureFromUser;
    for(size_t i=0;i<colors.size();++i){
        int fallback;
        auto& range=limits[i];
        if(adl.get(adl.context,target.adapter,target.display,colors[i],&result.values[i],&fallback,
                   &range.min,&range.max,&range.step)||range.step<=0||range.min>range.max
            ||result.values[i]<range.min||result.values[i]>range.max)return false;
        if(defaults){
            if(fallback<range.min||fallback>range.max)return false;
            (*defaults)[i]=fallback;
        }
    }
    return true;
}

bool sameTarget(const Target& a,const Target& b){
    return a.identity==b.identity&&a.adapter==b.adapter&&a.display==b.display&&a.gpuScaling==b.gpuScaling&&a.outputs==b.outputs;
}

bool readState(const Adl& adl,const UiSession& ui,const Target& target,Snapshot& result,Limits& limits){
    Panel panel;
    Snapshot current{};
    current.identity=target.identity;
    bool master=false;
    if(!readPanel(ui,target.gpuScaling,panel)||!readToggle(panel.master.get(),master)
       ||!readValues(adl,target,current,limits))return false;
    // The disabled master hides the temperature switch. ADL's documented
    // temperature source still distinguishes EDID and manual control.
    current.legacyMaster=master;
    if(master){
        bool manual=false;
        if(!readToggle(panel.temperature.get(),manual)||manual!=current.temperatureEnabled)return false;
    }
    Target now;
    if(!resolve(adl,now,true)||!sameTarget(target,now))return false;
    result=std::move(current);
    return true;
}

bool toggleTo(const Adl& adl,const UiSession& ui,const Target& target,bool temperature,bool desired){
    Target now;
    if(!resolve(adl,now,true)||!sameTarget(target,now))return false;
    Panel panel;
    if(!readPanel(ui,target.gpuScaling,panel))return false;
    auto* toggle=temperature?panel.temperature.get():panel.master.get();
    bool current=false;
    if(!readToggle(toggle,current))return false;
    if(current==desired)return true;
    if(FAILED(toggle->Toggle()))return false;
    // Check state without retrying a write that may already be queued by Qt.
    for(unsigned attempt=0;attempt<15;++attempt){
        if(!readToggle(toggle,current))return false;
        if(current==desired){
            Panel verified;
            if(!resolve(adl,now,true)||!sameTarget(target,now)||!readPanel(ui,target.gpuScaling,verified))return false;
            return readToggle(temperature?verified.temperature.get():verified.master.get(),current) && current==desired;
        }
        Sleep(40);
    }
    return false;
}
}

Operation::Operation(){++operationDepth;}
Operation::~Operation(){if(--operationDepth==0)operationUi.reset();}

bool detect(Values& defaults,Limits& limits){
    Adl adl;
    Target target;
    Snapshot current;
    Values suggested{};
    Limits ranges{};
    if(!resolve(adl,target)||trustedAppPath().empty()||!readValues(adl,target,current,ranges,&suggested))return false;
    defaults=suggested;
    limits=ranges;
    return true;
}

bool inspect(Snapshot& current,Limits& limits){
    Adl adl;
    Target target, verified;
    Snapshot data;
    if(!resolve(adl,target)||!readValues(adl,target,data,limits)
       ||!resolve(adl,verified)||!sameTarget(target,verified))return false;
    data.identity=std::move(target.identity);
    current=std::move(data);
    return true;
}

bool apply(const Snapshot& desired){
    Adl adl;
    Target target;
    Snapshot original;
    Limits ranges;
    if(desired.legacyMaster.has_value()||!resolve(adl,target)||desired.identity!=target.identity
       ||!readValues(adl,target,original,ranges))return false;
    for(size_t i=0;i<colors.size();++i){
        const auto& range=ranges[i];
        const int value=desired.values[i];
        if(value<range.min||value>range.max
           ||(value!=original.values[i]&&(static_cast<long long>(value)-range.min)%range.step))return false;
    }

    const auto unchangedTarget=[&]{
        Target verified;
        return resolve(adl,verified)&&sameTarget(target,verified);
    };
    const auto setSource=[&](bool manual){
        if(!adl.setTemperatureSource||!unchangedTarget()
           ||adl.setTemperatureSource(adl.context,target.adapter,target.display,manual?temperatureFromUser:temperatureFromEdid))
            return false;
        int source=0;
        return !adl.temperatureSource(adl.context,target.adapter,target.display,&source)
            &&source==(manual?temperatureFromUser:temperatureFromEdid);
    };
    Snapshot current=original;
    if(desired.temperatureEnabled&&!original.temperatureEnabled){
        if(!setSource(true)||!readValues(adl,target,current,ranges))return false;
    }
    for(size_t i=0;i<colors.size();++i){
        const bool edidTemperature=i==0&&!desired.temperatureEnabled&&!current.temperatureEnabled;
        if(edidTemperature||desired.values[i]==current.values[i])continue;
        if(!unchangedTarget()||adl.set(adl.context,target.adapter,target.display,colors[i],desired.values[i]))
            return false;
    }
    if(!desired.temperatureEnabled&&current.temperatureEnabled&&!setSource(false))return false;

    Snapshot verified;
    return unchangedTarget()&&readValues(adl,target,verified,ranges)
        &&verified.temperatureEnabled==desired.temperatureEnabled&&verified.values==desired.values;
}

bool inspectLegacy(Snapshot& current,Limits& limits){
    Adl adl;
    Target target;
    if(!resolve(adl,target,true))return false;
    Operation operation;
    auto& ui=session();
    return prepare(ui,target)&&readState(adl,ui,target,current,limits);
}

bool applyLegacy(const Snapshot& target){
    Adl adl;
    Target output;
    if(!target.legacyMaster.has_value()||!resolve(adl,output,true)||output.identity!=target.identity)return false;
    Operation operation;
    auto& ui=session();
    Snapshot before;
    Limits ranges;
    if(!prepare(ui,output)||!readState(adl,ui,output,before,ranges))return false;
    for(size_t i=0;i<target.values.size();++i){
        const auto& limits=ranges[i];
        const int requested=target.values[i];
        if(requested<limits.min||requested>limits.max
           ||(requested!=before.values[i]&&(static_cast<long long>(requested)-limits.min)%limits.step))return false;
    }
    const bool valuesDiffer=before.values!=target.values;
    if(*target.legacyMaster||valuesDiffer||before.temperatureEnabled!=target.temperatureEnabled){
        if(!toggleTo(adl,ui,output,false,true))return false;
        if(before.values[0]!=target.values[0]&&!toggleTo(adl,ui,output,true,true))return false;
        Snapshot live;
        if(!readState(adl,ui,output,live,ranges))return false;
        for(size_t i=0;i<colors.size();++i){
            if(live.values[i]==target.values[i])continue;
            Target now;
            if(!resolve(adl,now,true)||!sameTarget(output,now)
               ||adl.set(adl.context,output.adapter,output.display,colors[i],target.values[i]))return false;
        }
        if(!toggleTo(adl,ui,output,true,target.temperatureEnabled))return false;
    }
    if(!toggleTo(adl,ui,output,false,*target.legacyMaster))return false;
    Snapshot after;
    return readState(adl,ui,output,after,ranges)&&after.values==target.values&&after.legacyMaster==target.legacyMaster
        &&after.temperatureEnabled==target.temperatureEnabled;
}
}
