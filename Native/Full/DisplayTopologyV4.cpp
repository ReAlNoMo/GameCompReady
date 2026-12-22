#include "DisplayTopologyV4.h"
#include <algorithm>
namespace topologyv4 { namespace {
bool eq(const std::wstring& a,const std::wstring& b){return _wcsicmp(a.c_str(),b.c_str())==0;}
bool valid(const std::vector<Display>& v){if(v.empty()||v.size()>16)return false;unsigned primaries=0;for(size_t i=0;i<v.size();++i){const auto& a=v[i];if(a.device.empty()||a.identity.empty()||a.mode.dmPelsWidth<320||a.mode.dmPelsWidth>16384||a.mode.dmPelsHeight<200||a.mode.dmPelsHeight>16384||a.mode.dmDisplayFrequency<2||a.mode.dmDisplayFrequency>10000||!a.mode.dmBitsPerPel||a.mode.dmBitsPerPel>64||a.mode.dmDisplayOrientation>3)return false;if(a.primary)++primaries;for(size_t j=0;j<i;++j)if(eq(a.device,v[j].device)||eq(a.identity,v[j].identity))return false;}return primaries==1;}
bool compatible(const std::vector<Display>& a,const std::vector<Display>& b){if(!valid(a)||!valid(b)||a.size()!=b.size())return false;for(const auto& x:a){auto it=std::find_if(b.begin(),b.end(),[&](const Display& y){return eq(x.device,y.device)&&eq(x.identity,y.identity)&&x.primary==y.primary;});if(it==b.end())return false;}return true;}
bool same(const DEVMODEW& a,const DEVMODEW& b){return a.dmPosition.x==b.dmPosition.x&&a.dmPosition.y==b.dmPosition.y&&a.dmPelsWidth==b.dmPelsWidth&&a.dmPelsHeight==b.dmPelsHeight&&a.dmDisplayFrequency==b.dmDisplayFrequency&&a.dmBitsPerPel==b.dmBitsPerPel&&a.dmDisplayFlags==b.dmDisplayFlags&&a.dmDisplayOrientation==b.dmDisplayOrientation;}
bool matches(const std::vector<Display>& a,const std::vector<Display>& b){if(!compatible(a,b))return false;for(const auto& x:a){auto it=std::find_if(b.begin(),b.end(),[&](const Display& y){return eq(x.device,y.device);});if(it==b.end()||!same(x.mode,it->mode))return false;}return true;}
bool testAll(const std::vector<Display>& displays,const Ops& ops){for(const auto& d:displays)if(ops.test(d)!=DISP_CHANGE_SUCCESSFUL)return false;return true;}
bool setAll(const std::vector<Display>& displays,const Ops& ops){for(const auto& d:displays)if(ops.stage(d)!=DISP_CHANGE_SUCCESSFUL)return false;return ops.commit()==DISP_CHANGE_SUCCESSFUL;}
bool rollback(const Journal& j,const Ops& ops){std::vector<Display> now;if(!ops.enumerate(now)||!compatible(now,j.before)||!testAll(j.before,ops)||!setAll(j.before,ops)||!ops.enumerate(now))return false;return matches(now,j.before);}
bool complete(const Ops& o){return o.enumerate&&o.test&&o.stage&&o.commit&&o.createJournal&&o.loadJournal&&o.deleteJournal;}
}
bool topologyExactlyMatches(const std::vector<Display>& a,const std::vector<Display>& b){return matches(a,b);}
Result apply(const std::vector<Display>& target,const Ops& ops){
 if(!complete(ops))return Result::InvalidTopology;Journal old;auto status=ops.loadJournal(old);if(status==JournalStatus::Found)return Result::ExistingJournal;if(status==JournalStatus::Invalid)return Result::InvalidJournal;if(status!=JournalStatus::Missing)return Result::JournalReadFailed;
 std::vector<Display> before;if(!ops.enumerate(before))return Result::EnumerationFailed;if(!compatible(before,target))return Result::InvalidTopology;
 if(!testAll(target,ops)||!testAll(before,ops))return Result::TestFailed;
 Journal j{before,target};if(!ops.createJournal(j))return Result::JournalFailed;
 for(const auto& d:target)if(ops.stage(d)!=DISP_CHANGE_SUCCESSFUL){if(!rollback(j,ops))return Result::RollbackFailed;if(!ops.deleteJournal())return Result::CleanupFailed;return Result::StageFailedRolledBack;}
 if(ops.commit()!=DISP_CHANGE_SUCCESSFUL){if(!rollback(j,ops))return Result::RollbackFailed;if(!ops.deleteJournal())return Result::CleanupFailed;return Result::CommitFailedRolledBack;}
 std::vector<Display> now;if(!ops.enumerate(now)||!matches(now,target)){if(!rollback(j,ops))return Result::RollbackFailed;if(!ops.deleteJournal())return Result::CleanupFailed;return Result::VerifyFailedRolledBack;}
 if(!ops.deleteJournal())return Result::CleanupFailed;return Result::Success;
}
Result recover(const Ops& ops){if(!complete(ops))return Result::RecoveryFailed;Journal j;auto status=ops.loadJournal(j);if(status==JournalStatus::Invalid)return Result::InvalidJournal;if(status==JournalStatus::Error)return Result::JournalReadFailed;if(status!=JournalStatus::Found||!compatible(j.before,j.target))return Result::RecoveryFailed;if(!rollback(j,ops))return Result::RecoveryFailed;if(!ops.deleteJournal())return Result::CleanupFailed;return Result::RecoverySucceeded;}
}
