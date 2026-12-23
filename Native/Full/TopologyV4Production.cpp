#include "TopologyV4Production.h"
#include "TopologyV4TransactionAdapter.h"
#include "TopologyV4Storage.h"
#include "TopologyV4FinalizeAdapter.h"
#include "DesktopIcons.h"
#include <objbase.h>
namespace topologyv4 { namespace {
SnapshotStatus fileStatus(const std::wstring& path) { DWORD a=GetFileAttributesW(path.c_str()); if(a!=INVALID_FILE_ATTRIBUTES)return SnapshotStatus::Found;DWORD e=GetLastError();return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND?SnapshotStatus::Missing:SnapshotStatus::Error; }
struct Adapter {
 const ProductionPaths& p; TransactionAdapter transaction; const ProductionEnvironment* env; DWORD error=0;
 explicit Adapter(const ProductionPaths& paths,const ProductionEnvironment* e):p(paths),transaction(paths.journal),env(e){}
 LifecycleOps ops(){LifecycleOps o; o.transaction=env?env->transaction:transaction.ops(); o.legacyExists=[](){return false;};
 o.finalMarkerStatus=[this](){FinalMarker m{};DWORD e=0;auto s=readFinalMarker(p.marker,m,e);error=e;switch(s){case MarkerRead::Missing:return SnapshotStatus::Missing;case MarkerRead::Found:return SnapshotStatus::Found;case MarkerRead::Invalid:return SnapshotStatus::Invalid;default:return SnapshotStatus::Error;}};
 o.loadSnapshot=[this](std::vector<Display>& d){auto s=readSnapshot(p.snapshot,d,error);switch(s){case LoadResult::Found:return SnapshotStatus::Found;case LoadResult::Missing:return SnapshotStatus::Missing;case LoadResult::Invalid:return SnapshotStatus::Invalid;default:return SnapshotStatus::Error;}};
 o.createSnapshot=[this](const std::vector<Display>& d){return writeSnapshotNew(p.snapshot,d,error);};
 o.iconSnapshotStatus=[this](){auto s=fileStatus(p.icons);if(s!=SnapshotStatus::Found)return s;std::vector<launcher::DesktopIconPosition> icons;unsigned long e=0;if(!launcher::loadDesktopIcons(p.icons,icons,e)){error=e;return SnapshotStatus::Invalid;}return SnapshotStatus::Found;};
 o.createIconSnapshot=[this](){std::vector<launcher::DesktopIconPosition> icons;long e=0;unsigned long f=0;if(!(env?env->readIcons(icons,e):launcher::readDesktopIcons(icons,e))){error=static_cast<DWORD>(e);return false;}bool ok=launcher::saveDesktopIcons(p.icons,icons,f);error=f;return ok;};
 o.deleteIconSnapshot=[](){return false;};o.deleteSnapshot=[](){return false;};
 o.restoreIcons=[this](){std::vector<launcher::DesktopIconPosition> expected,actual;unsigned long f=0;long e=0;if(!launcher::loadDesktopIcons(p.icons,expected,f)){error=f;return false;}if(!(env?env->restoreIcons(expected,e):launcher::restoreDesktopIcons(expected,e))||!(env?env->readIcons(actual,e):launcher::readDesktopIcons(actual,e))){error=static_cast<DWORD>(e);return false;}return launcher::desktopIconPositionsMatch(expected,actual);};return o;}
 FinalizeResult finish(bool verified){FinalizeAdapter f(p.snapshot,p.icons,p.marker,[this](){Journal j;return (env?env->transaction:transaction.ops()).loadJournal(j)==JournalStatus::Missing;},[this](HANDLE d,HANDLE i){std::vector<Display> displays;std::vector<launcher::DesktopIconPosition> icons;DWORD e=0;unsigned long f=0;bool ok=readSnapshotHandle(d,displays,e)==LoadResult::Found&&launcher::loadDesktopIconsHandle(i,icons,f);error=ok?0:(e?e:f);return ok;});return finalizeRestoredSession(f.ops(),verified);}
};
bool sameTopology(const std::vector<Display>& a,const std::vector<Display>& b){if(a.size()!=b.size()||a.empty())return false;for(const auto& x:a){const Display* y=nullptr;for(const auto& z:b)if(!_wcsicmp(x.device.c_str(),z.device.c_str()))y=&z;if(!y||_wcsicmp(x.identity.c_str(),y->identity.c_str())||x.primary!=y->primary)return false;const auto&u=x.mode;const auto&v=y->mode;if(u.dmPosition.x!=v.dmPosition.x||u.dmPosition.y!=v.dmPosition.y||u.dmPelsWidth!=v.dmPelsWidth||u.dmPelsHeight!=v.dmPelsHeight||u.dmDisplayFrequency!=v.dmDisplayFrequency||u.dmBitsPerPel!=v.dmBitsPerPel||u.dmDisplayFlags!=v.dmDisplayFlags||u.dmDisplayOrientation!=v.dmDisplayOrientation)return false;}return true;}
bool removeUnchangedOrphan(const ProductionPaths& p,LifecycleOps& o,DWORD& error){
 if(o.iconSnapshotStatus()!=SnapshotStatus::Missing)return false;Journal j;if(o.transaction.loadJournal(j)!=JournalStatus::Missing)return false;
 HANDLE h=CreateFileW(p.snapshot.c_str(),GENERIC_READ|DELETE|FILE_READ_ATTRIBUTES,0,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(h==INVALID_HANDLE_VALUE){error=GetLastError();return false;}BY_HANDLE_FILE_INFORMATION info{};std::vector<Display> saved,now;bool ok=GetFileInformationByHandle(h,&info)&&!(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&(info.nFileIndexHigh||info.nFileIndexLow)&&readSnapshotHandle(h,saved,error)==LoadResult::Found&&o.transaction.enumerate(now)&&sameTopology(saved,now);if(ok){FILE_DISPOSITION_INFO disposition{};disposition.DeleteFile=TRUE;ok=SetFileInformationByHandle(h,FileDispositionInfo,&disposition,sizeof(disposition))!=FALSE;if(!ok)error=GetLastError();}CloseHandle(h);return ok;
}enum class Action { Begin,Reset,Recover };
ProductionResult run(const ProductionPaths& p,Action action,const std::vector<Display>& target,const ProductionEnvironment* env){ProductionResult r;SessionGuard guard(p.mutex,p.legacy);r.guard=guard.status();if(r.guard!=GuardStatus::Ready)return r;if(env&&(!env->readIcons||!env->restoreIcons)){r.error=ERROR_INVALID_PARAMETER;return r;}Adapter adapter(p,env);auto o=adapter.ops();if(action==Action::Begin)r.lifecycle=beginSession(target,o);else if(action==Action::Recover){auto marker=o.finalMarkerStatus();if(marker==SnapshotStatus::Missing){r.lifecycle=recoverSession(o);if(r.lifecycle==LifecycleResult::NoPendingRecovery&&removeUnchangedOrphan(p,o,adapter.error))r.lifecycle=LifecycleResult::Success;}else if(marker==SnapshotStatus::Found){r.finalize=adapter.finish(false);r.lifecycle=r.finalize==FinalizeResult::Complete?LifecycleResult::Success:LifecycleResult::PendingFinalization;}else r.lifecycle=marker==SnapshotStatus::Invalid?LifecycleResult::FinalMarkerInvalid:LifecycleResult::FinalMarkerReadError;}else {r.lifecycle=resetSession(o);if(r.lifecycle==LifecycleResult::RestoredSnapshotsRetained)r.finalize=adapter.finish(true);}r.error=adapter.error?adapter.error:adapter.transaction.error();return r;}
}
ActiveStatus productionAlreadyActive(const ProductionPaths& p,const std::vector<Display>& target,const ProductionEnvironment* env){
 SessionGuard guard(p.mutex,p.legacy);if(guard.status()!=GuardStatus::Ready)return ActiveStatus::Conflict;
 Adapter adapter(p,env);auto o=adapter.ops();Journal j;if(!o.transaction.loadJournal||o.transaction.loadJournal(j)!=JournalStatus::Missing||o.finalMarkerStatus()!=SnapshotStatus::Missing)return ActiveStatus::Conflict;
 std::vector<Display> original,current;if(o.loadSnapshot(original)!=SnapshotStatus::Found||o.iconSnapshotStatus()!=SnapshotStatus::Found||!o.transaction.enumerate||!o.transaction.enumerate(current))return ActiveStatus::Conflict;
 if(original.size()!=current.size()||target.size()!=current.size())return ActiveStatus::NotActive;
 for(const auto& d:current){const Display* t=nullptr;const Display* b=nullptr;for(const auto& x:target)if(!_wcsicmp(x.device.c_str(),d.device.c_str()))t=&x;for(const auto& x:original)if(!_wcsicmp(x.device.c_str(),d.device.c_str()))b=&x;
 if(!t||!b||_wcsicmp(t->identity.c_str(),d.identity.c_str())||_wcsicmp(b->identity.c_str(),d.identity.c_str())||t->primary!=d.primary||b->primary!=d.primary)return ActiveStatus::NotActive;
 const auto&a=d.mode;const auto&z=t->mode;if(a.dmPosition.x!=z.dmPosition.x||a.dmPosition.y!=z.dmPosition.y||a.dmPelsWidth!=z.dmPelsWidth||a.dmPelsHeight!=z.dmPelsHeight||a.dmDisplayFrequency!=z.dmDisplayFrequency||a.dmBitsPerPel!=z.dmBitsPerPel||a.dmDisplayFlags!=z.dmDisplayFlags||a.dmDisplayOrientation!=z.dmDisplayOrientation)return ActiveStatus::NotActive;}
 return ActiveStatus::Active;
}ProductionResult productionBegin(const ProductionPaths& p,const std::vector<Display>& target,const ProductionEnvironment* env){return run(p,Action::Begin,target,env);}
ProductionResult productionReset(const ProductionPaths& p,const ProductionEnvironment* env){return run(p,Action::Reset,{},env);}
ProductionResult productionRecover(const ProductionPaths& p,const ProductionEnvironment* env){return run(p,Action::Recover,{},env);}

ArchiveStatus productionArchiveInactive(const ProductionPaths& p,std::wstring& archive,DWORD& error,
                                       const ProductionEnvironment* env){
 archive.clear();
 error=ERROR_SUCCESS;
 SessionGuard guard(p.mutex,p.legacy);
 if(guard.status()!=GuardStatus::Ready)return ArchiveStatus::Blocked;
 Adapter adapter(p,env);
 auto ops=adapter.ops();
 Journal journal;
 if(ops.finalMarkerStatus()!=SnapshotStatus::Missing||
    !ops.transaction.loadJournal||ops.transaction.loadJournal(journal)!=JournalStatus::Missing)
  return ArchiveStatus::Blocked;
 std::vector<Display> saved,current;
 std::vector<launcher::DesktopIconPosition> icons;
 unsigned long iconError=0;
 if(ops.loadSnapshot(saved)!=SnapshotStatus::Found||
    !launcher::loadDesktopIcons(p.icons,icons,iconError)||
    !ops.transaction.enumerate||!ops.transaction.enumerate(current)||
    !topologyExactlyMatches(saved,current)){
  error=adapter.error?adapter.error:iconError;
  return ArchiveStatus::Blocked;
 }
 auto separator=p.snapshot.find_last_of(L"\\/");
 if(separator==std::wstring::npos){error=ERROR_INVALID_NAME;return ArchiveStatus::Failed;}
 GUID id{};
 wchar_t token[40]{};
 if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,token,40)){error=ERROR_GEN_FAILURE;return ArchiveStatus::Failed;}
 auto destination=p.snapshot.substr(0,separator+1)+L"InactiveDisplayBackup-"+token;
 if(!CreateDirectoryW(destination.c_str(),nullptr)){error=GetLastError();return ArchiveStatus::Failed;}
 if(!writeSnapshotNew(destination+L"\\NativeDisplayV4.bin",saved,error)||
    !launcher::saveDesktopIcons(destination+L"\\NativeIconsV4.bin",icons,iconError)){
  if(!error)error=iconError;
  return ArchiveStatus::Failed;
 }
 archive=std::move(destination);
 if(!ops.transaction.enumerate(current)||!topologyExactlyMatches(saved,current))return ArchiveStatus::Blocked;
 if(adapter.finish(true)!=FinalizeResult::Complete){
  error=adapter.error;
  return ArchiveStatus::Failed;
 }
 return ArchiveStatus::Archived;
}
}
