#include "TopologyV4Guard.h"
namespace topologyv4 {
SessionGuard::SessionGuard(const std::wstring& name,const std::vector<std::wstring>& paths){
 if(name.empty())return;
 mutex_=CreateMutexW(nullptr,FALSE,name.c_str()); if(!mutex_)return;
 DWORD wait=WaitForSingleObject(mutex_,0);
 if(wait==WAIT_TIMEOUT){status_=GuardStatus::Busy;return;}
 if(wait==WAIT_ABANDONED){held_=true;status_=GuardStatus::Abandoned;return;}
 if(wait!=WAIT_OBJECT_0)return;
 held_=true;
 for(const auto& path:paths){if(path.empty()){status_=GuardStatus::FileAccessError;return;}if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES){status_=GuardStatus::LegacyPresent;return;}DWORD error=GetLastError();if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND){status_=GuardStatus::FileAccessError;return;}}
 status_=GuardStatus::Ready;
}
SessionGuard::~SessionGuard(){if(held_)ReleaseMutex(mutex_);if(mutex_)CloseHandle(mutex_);}
}
