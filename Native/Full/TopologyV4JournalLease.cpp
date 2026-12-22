#include "TopologyV4JournalLease.h"
#include <atomic>
#include <cstddef>
#include <cstring>
#include <vector>
namespace topologyv4 {
JournalLease::~JournalLease(){if(file_!=INVALID_HANDLE_VALUE)CloseHandle(file_);}
bool JournalLease::create(const std::wstring& path,const Journal& journal,DWORD& error){
 if(file_!=INVALID_HANDLE_VALUE){error=ERROR_INVALID_HANDLE;return false;}
 static std::atomic<unsigned long> sequence{0};
 HANDLE h=INVALID_HANDLE_VALUE;
 for(unsigned i=0;i<32;++i){auto temp=path+L".tmp-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(++sequence);h=CreateFileW(temp.c_str(),GENERIC_READ|GENERIC_WRITE|DELETE|FILE_READ_ATTRIBUTES,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(h!=INVALID_HANDLE_VALUE||GetLastError()!=ERROR_FILE_EXISTS)break;}
 if(h==INVALID_HANDLE_VALUE){error=GetLastError();return false;}
 BY_HANDLE_FILE_INFORMATION info{};bool valid=GetFileInformationByHandle(h,&info)!=FALSE;
 if(!valid) error=GetLastError();
 else if((info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||(!info.nFileIndexHigh&&!info.nFileIndexLow)){valid=false;error=ERROR_INVALID_DATA;}
 if(valid && writeJournalHandle(h,journal,error)){
  const size_t bytes=path.size()*sizeof(wchar_t), total=offsetof(FILE_RENAME_INFO,FileName)+bytes+sizeof(wchar_t);
  if(bytes<=MAXDWORD && total<=MAXDWORD){std::vector<unsigned char> data(total);auto info=reinterpret_cast<FILE_RENAME_INFO*>(data.data());info->ReplaceIfExists=FALSE;info->RootDirectory=nullptr;info->FileNameLength=static_cast<DWORD>(bytes);std::memcpy(info->FileName,path.data(),bytes);if(SetFileInformationByHandle(h,FileRenameInfo,info,static_cast<DWORD>(total))){file_=h;error=ERROR_SUCCESS;return true;}error=GetLastError();}else error=ERROR_FILENAME_EXCED_RANGE;
 }
 DWORD original=error;FILE_DISPOSITION_INFO disposition{};disposition.DeleteFile=TRUE;
 if(!SetFileInformationByHandle(h,FileDispositionInfo,&disposition,sizeof(disposition))) original=GetLastError();
 CloseHandle(h);error=original;return false;
}
LoadResult JournalLease::read(Journal& journal,DWORD& error){if(file_==INVALID_HANDLE_VALUE){error=ERROR_INVALID_HANDLE;return LoadResult::Error;}return readJournalHandle(file_,journal,error);}
LoadResult JournalLease::open(const std::wstring& path,Journal& journal,DWORD& error){
 if(file_!=INVALID_HANDLE_VALUE){error=ERROR_INVALID_HANDLE;return LoadResult::Error;}
 HANDLE h=CreateFileW(path.c_str(),GENERIC_READ|DELETE|FILE_READ_ATTRIBUTES,0,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
 if(h==INVALID_HANDLE_VALUE){error=GetLastError();return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND?LoadResult::Missing:LoadResult::Error;}
 BY_HANDLE_FILE_INFORMATION info{};if(!GetFileInformationByHandle(h,&info)){error=GetLastError();CloseHandle(h);return LoadResult::Error;}
 if((info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||(!info.nFileIndexHigh&&!info.nFileIndexLow)){error=ERROR_INVALID_DATA;CloseHandle(h);return LoadResult::Invalid;}
 auto result=readJournalHandle(h,journal,error);if(result!=LoadResult::Found){CloseHandle(h);return result;}
 file_=h;return LoadResult::Found;
}
bool JournalLease::remove(DWORD& error){if(file_==INVALID_HANDLE_VALUE){error=ERROR_INVALID_HANDLE;return false;}FILE_DISPOSITION_INFO info{};info.DeleteFile=TRUE;if(!SetFileInformationByHandle(file_,FileDispositionInfo,&info,sizeof(info))){error=GetLastError();return false;}CloseHandle(file_);file_=INVALID_HANDLE_VALUE;error=ERROR_SUCCESS;return true;}
}
