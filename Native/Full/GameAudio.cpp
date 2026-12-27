#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "GameAudio.h"
#include <windows.h>
#include <mmdeviceapi.h>
#include <propsys.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <utility>

namespace gameaudio {
namespace {
constexpr CLSID enumeratorClass{0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
constexpr IID enumeratorId{0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
constexpr IID endpointInterfaceId{0x1be09788,0x6894,0x4089,{0x85,0x86,0x9a,0x2a,0x6c,0x26,0x5a,0xc5}};
constexpr CLSID policyClass{0x870af99c,0x171d,0x4f9e,{0xaf,0x0d,0xe6,0x3d,0xf4,0x0c,0x2b,0xc9}};
constexpr IID policyId{0xf8679f50,0x850a,0x41cf,{0x9c,0x72,0x43,0x0f,0x29,0x02,0x90,0xc8}};
constexpr PROPERTYKEY friendlyNameKey{{0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0}},14};
constexpr HRESULT endpointNotFound=HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
constexpr std::array<ERole,3> roles{eConsole,eMultimedia,eCommunications};
using Defaults=std::array<std::wstring,roles.size()>;

// Windows 10/11 PolicyConfig vtable used by Set-BehringerAudioDefaults.ps1.
// The preceding slots are present only to reach the documented-in-project setter ABI.
struct PolicyConfig : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat()=0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat()=0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat()=0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat()=0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod()=0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod()=0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode()=0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode()=0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue()=0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue()=0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(LPCWSTR endpoint, ERole role)=0;
};

class Apartment {
public:
    Apartment():status(CoInitializeEx(nullptr,COINIT_MULTITHREADED)){}
    ~Apartment(){if(SUCCEEDED(status))CoUninitialize();}
    bool available()const{return SUCCEEDED(status)||status==RPC_E_CHANGED_MODE;}
    const HRESULT status;
};

template<typename Interface> class Com {
public:
    Com()=default;
    ~Com(){if(object_)object_->Release();}
    Com(const Com&)=delete;
    Com& operator=(const Com&)=delete;
    Interface* operator->()const{return object_;}
    Interface** out(){return &object_;}
    void** opaqueOut(){return reinterpret_cast<void**>(&object_);}
private:
    Interface* object_=nullptr;
};

HRESULT deviceEnumerator(Com<IMMDeviceEnumerator>& enumerator){
    return CoCreateInstance(enumeratorClass,nullptr,CLSCTX_INPROC_SERVER,enumeratorId,enumerator.opaqueOut());
}

HRESULT deviceId(const Com<IMMDevice>& device,std::wstring& id){
    struct TaskString { LPWSTR value=nullptr; ~TaskString(){CoTaskMemFree(value);} };
    TaskString raw;
    const auto status=device->GetId(&raw.value);
    if(FAILED(status))return status;
    if(!raw.value||!*raw.value)return E_UNEXPECTED;
    id=raw.value;
    return S_OK;
}

void friendlyName(const Com<IMMDevice>& device,Endpoint& endpoint){
    Com<IPropertyStore> properties;
    if(FAILED(device->OpenPropertyStore(STGM_READ,properties.out())))return;
    struct PropertyValue { PROPVARIANT value{}; ~PropertyValue(){PropVariantClear(&value);} };
    PropertyValue name;
    if(SUCCEEDED(properties->GetValue(friendlyNameKey,&name.value))
       &&name.value.vt==VT_LPWSTR&&name.value.pwszVal&&*name.value.pwszVal)
        endpoint.name=name.value.pwszVal;
}

HRESULT getDefault(const Com<IMMDeviceEnumerator>& enumerator,ERole role,std::wstring& id){
    Com<IMMDevice> device;
    const auto status=enumerator->GetDefaultAudioEndpoint(eRender,role,device.out());
    return FAILED(status)?status:deviceId(device,id);
}

HRESULT getDefaults(const Com<IMMDeviceEnumerator>& enumerator,Defaults& defaults,bool allowMissing=false){
    for(std::size_t index=0;index<roles.size();++index){
        const auto status=getDefault(enumerator,roles[index],defaults[index]);
        if(status==endpointNotFound&&allowMissing)defaults[index].clear();
        else if(FAILED(status))return status;
    }
    return S_OK;
}

HRESULT activeRenderId(const Com<IMMDeviceEnumerator>& enumerator,const std::wstring& requested,std::wstring& canonical){
    Com<IMMDevice> device;
    auto status=enumerator->GetDevice(requested.c_str(),device.out());
    if(FAILED(status))return status;
    DWORD state=0;
    status=device->GetState(&state);
    if(FAILED(status))return status;
    if(state!=DEVICE_STATE_ACTIVE)return endpointNotFound;

    // GetDevice can also locate a capture device. Validate its direction before using PolicyConfig.
    Com<IMMEndpoint> endpoint;
    status=device->QueryInterface(endpointInterfaceId,endpoint.opaqueOut());
    if(FAILED(status))return status;
    EDataFlow flow=eAll;
    status=endpoint->GetDataFlow(&flow);
    if(FAILED(status))return status;
    return flow==eRender?deviceId(device,canonical):endpointNotFound;
}

constexpr int verificationAttempts=8, verificationDelayMs=35;

HRESULT waitForDefault(const Com<IMMDeviceEnumerator>& enumerator,ERole role,const std::wstring& expected){
    HRESULT result=E_FAIL;
    for(int attempt=0;attempt<verificationAttempts;++attempt){
        std::wstring actual;
        const auto status=getDefault(enumerator,role,actual);
        if(SUCCEEDED(status)&&actual==expected)return S_OK;
        result=FAILED(status)?status:E_FAIL;
        if(attempt+1<verificationAttempts)Sleep(verificationDelayMs);
    }
    return result;
}

HRESULT waitForDefaults(const Com<IMMDeviceEnumerator>& enumerator,const Defaults& expected){
    HRESULT result=E_FAIL;
    for(int attempt=0;attempt<verificationAttempts;++attempt){
        Defaults actual;
        const auto status=getDefaults(enumerator,actual,true);
        if(SUCCEEDED(status)&&actual==expected)return S_OK;
        result=FAILED(status)?status:E_FAIL;
        if(attempt+1<verificationAttempts)Sleep(verificationDelayMs);
    }
    return result;
}

HRESULT validateOutputs(const Com<IMMDeviceEnumerator>& enumerator,const Defaults& outputs){
    for(const auto& id:outputs){
        std::wstring canonical;
        const auto status=activeRenderId(enumerator,id,canonical);
        if(FAILED(status))return status;
        if(canonical!=id)return endpointNotFound;
    }
    return S_OK;
}

bool restoreChangedRoles(const Com<IMMDeviceEnumerator>& enumerator,const Com<PolicyConfig>& policy,
                         const Defaults& original,const Defaults& selected){
    for(std::size_t index=0;index<roles.size();++index){
        if(original[index].empty()||original[index]==selected[index])continue;
        std::wstring actual;
        const auto status=getDefault(enumerator,roles[index],actual);
        std::wstring canonical;
        // Preserve concurrent changes to a third endpoint.
        if((status==endpointNotFound||(SUCCEEDED(status)&&actual==selected[index]))
           && SUCCEEDED(activeRenderId(enumerator,original[index],canonical))&&canonical==original[index])
            policy->SetDefaultEndpoint(original[index].c_str(),roles[index]);
    }
    return SUCCEEDED(waitForDefaults(enumerator,original));
}

HRESULT switchDefaults(const Com<IMMDeviceEnumerator>& enumerator,const Defaults& original,
                       const Defaults& selected,bool& rollbackFailed){
    if(original==selected)return S_OK;
    Com<PolicyConfig> policy;
    auto status=CoCreateInstance(policyClass,nullptr,CLSCTX_INPROC_SERVER,policyId,policy.opaqueOut());
    if(FAILED(status))return status;

    bool attempted=false;
    for(std::size_t index=0;index<roles.size();++index){
        std::wstring current;
        status=getDefault(enumerator,roles[index],current);
        if(status==endpointNotFound&&original[index].empty())status=S_OK;
        if(FAILED(status))break;
        if(current==selected[index])continue;
        if(current!=original[index]){status=HRESULT_FROM_WIN32(ERROR_RETRY);break;}

        std::wstring canonical;
        status=activeRenderId(enumerator,selected[index],canonical);
        if(FAILED(status))break;
        if(canonical!=selected[index]){status=endpointNotFound;break;}

        attempted=true;
        status=policy->SetDefaultEndpoint(selected[index].c_str(),roles[index]);
        if(FAILED(status))break;
        status=waitForDefault(enumerator,roles[index],selected[index]);
        if(FAILED(status))break;
    }
    if(SUCCEEDED(status))status=waitForDefaults(enumerator,selected);
    if(FAILED(status)&&attempted)rollbackFailed=!restoreChangedRoles(enumerator,policy,original,selected);
    return status;
}

constexpr char backupMagic[]="GCRAUDI";
constexpr std::size_t endpointCapacity=512;
struct DiskBackup {
    char magic[sizeof(backupMagic)];
    std::uint32_t version;
    wchar_t endpoints[roles.size()][endpointCapacity];
};
struct File {
    explicit File(HANDLE handle):value(handle){}
    ~File(){if(valid())CloseHandle(value);}
    File(const File&)=delete;
    File& operator=(const File&)=delete;
    bool valid()const{return value!=INVALID_HANDLE_VALUE;}
    void reset(HANDLE handle){if(valid())CloseHandle(value);value=handle;}
    HANDLE value;
};

bool regularFile(const File& file){
    BY_HANDLE_FILE_INFORMATION info{};
    return file.valid()&&GetFileInformationByHandle(file.value,&info)
        &&!(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY));
}
bool validBackupPath(const std::wstring& path){
    return path.find(L'\0')==std::wstring::npos&&std::filesystem::path(path).is_absolute();
}
HANDLE lockBackup(const std::wstring& path){
    return CreateFileW((path+L".lock").c_str(),GENERIC_READ|GENERIC_WRITE|DELETE,0,nullptr,OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
}
HANDLE openBackup(const std::wstring& path){
    return CreateFileW(path.c_str(),GENERIC_READ|DELETE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
}
HRESULT discardBackup(const File& file){
    FILE_DISPOSITION_INFO removal{TRUE};
    return SetFileInformationByHandle(file.value,FileDispositionInfo,&removal,sizeof(removal))
        ? S_OK : HRESULT_FROM_WIN32(GetLastError());
}
HRESULT readBackup(const File& file,Defaults& endpoints){
    if(!regularFile(file))return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
    LARGE_INTEGER size{};
    DiskBackup disk{};
    DWORD count=0;
    if(!GetFileSizeEx(file.value,&size)||size.QuadPart!=sizeof(disk)||
       !ReadFile(file.value,&disk,sizeof(disk),&count,nullptr)||count!=sizeof(disk)||
       std::memcmp(disk.magic,backupMagic,sizeof(backupMagic))||disk.version!=1)
        return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
    for(std::size_t index=0;index<endpoints.size();++index){
        const wchar_t* start=disk.endpoints[index];
        const auto end=std::find(start,start+endpointCapacity,L'\0');
        if(end==start||end==start+endpointCapacity||
           std::any_of(end,start+endpointCapacity,[](wchar_t ch){return ch!=0;}))
            return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
        endpoints[index].assign(start,end);
    }
    return S_OK;
}
HRESULT publishBackup(const std::wstring& path,const Defaults& endpoints){
    DiskBackup disk{};
    std::memcpy(disk.magic,backupMagic,sizeof(backupMagic));
    disk.version=1;
    for(std::size_t index=0;index<endpoints.size();++index){
        const auto& id=endpoints[index];
        if(id.empty()||id.size()>=endpointCapacity||id.find(L'\0')!=std::wstring::npos)
            return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
        std::copy(id.begin(),id.end(),disk.endpoints[index]);
    }

    GUID guid{};
    auto status=CoCreateGuid(&guid);
    if(FAILED(status))return status;
    wchar_t suffix[40]{};
    if(!StringFromGUID2(guid,suffix,40))return E_FAIL;
    const auto temporary=path+suffix+L".tmp";
    {
        const File file(CreateFileW(temporary.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
                                    FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        if(!file.valid())return HRESULT_FROM_WIN32(GetLastError());
        DWORD count=0;
        if(!WriteFile(file.value,&disk,sizeof(disk),&count,nullptr)||count!=sizeof(disk)||!FlushFileBuffers(file.value)){
            discardBackup(file);
            return HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
        }
    }
    if(MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH))return S_OK;
    status=HRESULT_FROM_WIN32(GetLastError());
    DeleteFileW(temporary.c_str());
    return status;
}
bool missingBackup(DWORD code){
    return code==ERROR_FILE_NOT_FOUND||code==ERROR_PATH_NOT_FOUND;
}

SwitchResult failure(HRESULT status,long& error){
    error=status;
    return status==endpointNotFound?SwitchResult::Unavailable:SwitchResult::Failed;
}

}

bool enumerate(Inventory& inventory,long& error){
    Apartment apartment;
    if(!apartment.available()){error=apartment.status;return false;}
    Com<IMMDeviceEnumerator> enumerator;
    auto status=deviceEnumerator(enumerator);
    if(FAILED(status)){error=status;return false;}

    Com<IMMDeviceCollection> devices;
    status=enumerator->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,devices.out());
    if(FAILED(status)){error=status;return false;}
    UINT count=0;
    status=devices->GetCount(&count);
    if(FAILED(status)){error=status;return false;}

    Inventory result;
    result.endpoints.reserve(count);
    for(UINT index=0;index<count;++index){
        Com<IMMDevice> device;
        status=devices->Item(index,device.out());
        if(status==endpointNotFound)continue;
        if(FAILED(status)){error=status;return false;}
        Endpoint endpoint;
        status=deviceId(device,endpoint.id);
        if(status==endpointNotFound)continue;
        if(FAILED(status)){error=status;return false;}
        endpoint.name=endpoint.id;
        friendlyName(device,endpoint);
        result.endpoints.push_back(std::move(endpoint));
    }

    status=getDefault(enumerator,eMultimedia,result.defaultId);
    if(FAILED(status)&&status!=endpointNotFound){error=status;return false;}
    inventory=std::move(result);
    error=S_OK;
    return true;
}

OriginalOutput originalOutput(const Inventory& inventory,const std::wstring& backupPath){
    if(!validBackupPath(backupPath))return {};
    const File backup(CreateFileW(backupPath.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
                                nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    auto nameInInventory=[&](const std::wstring& id){
        const auto device=std::find_if(inventory.endpoints.begin(),inventory.endpoints.end(),
                                      [&](const Endpoint& endpoint){return endpoint.id==id;});
        return device!=inventory.endpoints.end()&&device->name!=id?device->name:std::wstring{};
    };
    if(!backup.valid()){
        if(!missingBackup(GetLastError()))return {};
        return {nameInInventory(inventory.defaultId),OutputSource::Current};
    }

    Defaults baseline;
    if(FAILED(readBackup(backup,baseline)))return {};
    const auto& id=baseline[1]; // eMultimedia, matching Inventory::defaultId.
    auto name=nameInInventory(id);
    if(!name.empty())return {std::move(name),OutputSource::Saved};

    // Inactive endpoints can still have a friendly name in Windows.
    Apartment apartment;
    if(apartment.available()){
        Com<IMMDeviceEnumerator> enumerator;
        Com<IMMDevice> device;
        if(SUCCEEDED(deviceEnumerator(enumerator))&&SUCCEEDED(enumerator->GetDevice(id.c_str(),device.out()))){
            Endpoint endpoint;
            friendlyName(device,endpoint);
            name=std::move(endpoint.name);
            DWORD state=0;
            if(SUCCEEDED(device->GetState(&state))&&state==DEVICE_STATE_ACTIVE)
                return {std::move(name),OutputSource::Saved};
        }
    }
    return {std::move(name),OutputSource::SavedDisconnected};
}

SwitchResult selectOutput(const std::wstring& endpointId,const std::wstring& backupPath,long& error){
    if(endpointId.empty()||endpointId.find(L'\0')!=std::wstring::npos)return failure(endpointNotFound,error);
    if(!validBackupPath(backupPath))return failure(E_INVALIDARG,error);
    const File lock(lockBackup(backupPath));
    if(!lock.valid())return failure(HRESULT_FROM_WIN32(GetLastError()),error);
    if(!regularFile(lock))return failure(HRESULT_FROM_WIN32(ERROR_INVALID_DATA),error);

    Apartment apartment;
    if(!apartment.available())return failure(apartment.status,error);
    Com<IMMDeviceEnumerator> enumerator;
    auto status=deviceEnumerator(enumerator);
    if(FAILED(status))return failure(status,error);

    std::wstring selected;
    status=activeRenderId(enumerator,endpointId,selected);
    if(FAILED(status))return failure(status,error);
    Defaults original,expected;
    expected.fill(selected);
    status=getDefaults(enumerator,original);
    if(FAILED(status))return failure(status,error);

    if(original!=expected){
        status=validateOutputs(enumerator,original);
        if(FAILED(status))return failure(status,error);
    }
    File backup(openBackup(backupPath));
    if(backup.valid()){
        Defaults baseline;
        status=readBackup(backup,baseline);
        if(FAILED(status))return failure(status,error);
    }else{
        const DWORD openError=GetLastError();
        if(!missingBackup(openError))return failure(HRESULT_FROM_WIN32(openError),error);
        if(original!=expected){
            status=publishBackup(backupPath,original);
            if(FAILED(status))return failure(status,error);
            backup.reset(openBackup(backupPath));
            if(!backup.valid())return failure(HRESULT_FROM_WIN32(GetLastError()),error);
            Defaults baseline;
            status=readBackup(backup,baseline);
            if(FAILED(status)||baseline!=original)
                return failure(FAILED(status)?status:HRESULT_FROM_WIN32(ERROR_INVALID_DATA),error);
        }
    }

    bool rollbackFailed=false;
    status=switchDefaults(enumerator,original,expected,rollbackFailed);
    if(SUCCEEDED(status)){error=S_OK;return SwitchResult::Applied;}
    if(rollbackFailed){error=status;return SwitchResult::RollbackFailed;}
    return failure(status,error);
}

RestoreResult restoreOutput(const std::wstring& backupPath,long& error){
    const auto failed=[&](HRESULT status){error=status;return RestoreResult::Failed;};
    if(!validBackupPath(backupPath))return failed(E_INVALIDARG);
    const File lock(lockBackup(backupPath));
    if(!lock.valid()){
        const DWORD openError=GetLastError();
        if(!missingBackup(openError))return failed(HRESULT_FROM_WIN32(openError));
        error=S_OK;
        return RestoreResult::None;
    }
    if(!regularFile(lock))return failed(HRESULT_FROM_WIN32(ERROR_INVALID_DATA));
    const File backup(openBackup(backupPath));
    if(!backup.valid()){
        const DWORD openError=GetLastError();
        if(!missingBackup(openError))return failed(HRESULT_FROM_WIN32(openError));
        error=S_OK;
        return RestoreResult::None;
    }
    Defaults baseline;
    auto status=readBackup(backup,baseline);
    if(FAILED(status))return failed(status);

    Apartment apartment;
    if(!apartment.available())return failed(apartment.status);
    Com<IMMDeviceEnumerator> enumerator;
    status=deviceEnumerator(enumerator);
    if(FAILED(status))return failed(status);
    status=validateOutputs(enumerator,baseline);
    if(FAILED(status))return failed(status);

    Defaults current;
    status=getDefaults(enumerator,current,true);
    if(FAILED(status))return failed(status);
    bool rollbackFailed=false;
    status=switchDefaults(enumerator,current,baseline,rollbackFailed);
    if(FAILED(status))return failed(status);
    status=discardBackup(backup);
    if(FAILED(status))return failed(status);
    error=S_OK;
    return RestoreResult::Restored;
}
}
