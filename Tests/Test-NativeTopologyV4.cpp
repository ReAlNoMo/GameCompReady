#include "../Native/Full/DisplayTopologyV4.h"
#include <cassert>
using namespace topologyv4;
static Display make(const wchar_t* id,bool primary,int x,int width){Display d;d.device=id;d.identity=std::wstring(id)+L"-id";d.primary=primary;d.mode.dmSize=sizeof(DEVMODEW);d.mode.dmPosition.x=x;d.mode.dmPelsWidth=width;d.mode.dmPelsHeight=1440;d.mode.dmDisplayFrequency=200;d.mode.dmBitsPerPel=32;return d;}
int main(){
 std::vector<Display> current{make(L"one",true,0,2560),make(L"two",false,2560,2560)}, target=current; target[0].mode.dmPelsWidth=1920;target[1].mode.dmPosition.x=1920;
 std::vector<Display> staged=current; Journal journal;bool exists=false;int stages=0,failStage=0;bool failCommit=false,failTest=false;
 Ops o; o.enumerate=[&](auto& x){x=current;return true;};o.test=[&](const auto&){return failTest?DISP_CHANGE_BADMODE:DISP_CHANGE_SUCCESSFUL;};
 o.stage=[&](const auto& d){++stages;if(stages==failStage)return static_cast<LONG>(DISP_CHANGE_FAILED);for(auto& x:staged)if(x.device==d.device)x=d;return static_cast<LONG>(DISP_CHANGE_SUCCESSFUL);};
 o.commit=[&](){if(failCommit){failCommit=false;return static_cast<LONG>(DISP_CHANGE_FAILED);}current=staged;return static_cast<LONG>(DISP_CHANGE_SUCCESSFUL);};
 JournalStatus forced=JournalStatus::Missing;
 o.createJournal=[&](const auto& j){if(exists)return false;journal=j;exists=true;return true;};o.loadJournal=[&](auto& j){if(forced==JournalStatus::Invalid||forced==JournalStatus::Error)return forced;if(!exists)return JournalStatus::Missing;j=journal;return JournalStatus::Found;};o.deleteJournal=[&](){exists=false;return true;};
 forced=JournalStatus::Invalid;assert(topologyv4::apply(target,o)==Result::InvalidJournal);assert(recover(o)==Result::InvalidJournal);assert(stages==0&&!exists);
 forced=JournalStatus::Error;assert(topologyv4::apply(target,o)==Result::JournalReadFailed);assert(recover(o)==Result::JournalReadFailed);assert(stages==0&&!exists);forced=JournalStatus::Missing;
 failTest=true;assert(topologyv4::apply(target,o)==Result::TestFailed&&!exists);failTest=false;
 failStage=2;assert(topologyv4::apply(target,o)==Result::StageFailedRolledBack&&!exists);assert(current[0].mode.dmPelsWidth==2560&&current[1].mode.dmPosition.x==2560);
 stages=0;failStage=0;failCommit=true;assert(topologyv4::apply(target,o)==Result::CommitFailedRolledBack&&!exists);assert(current[0].mode.dmPelsWidth==2560);
 stages=0;assert(topologyv4::apply(target,o)==Result::Success&&!exists);assert(current[0].mode.dmPelsWidth==1920&&current[1].mode.dmPosition.x==1920);
 journal={target,{make(L"one",true,0,2560),make(L"two",false,2560,2560)}};exists=true;staged=journal.target; // crash after staged changes
 assert(recover(o)==Result::RecoverySucceeded&&!exists);assert(current[0].mode.dmPelsWidth==1920);
 journal={target,journal.target};exists=true;current[1].identity=L"different";assert(recover(o)==Result::RecoveryFailed&&exists);
 // A driver can report a different mode after a successful commit. The saved
 // topology must be restored and the journal removed only after verification.
 current={make(L"one",true,0,2560),make(L"two",false,2560,2560)};staged=current;exists=false;stages=0;failStage=0;
 int commits=0;o.commit=[&](){current=staged;if(++commits==1)current[0].mode.dmPelsWidth=1600;return static_cast<LONG>(DISP_CHANGE_SUCCESSFUL);};
 assert(topologyv4::apply(target,o)==Result::VerifyFailedRolledBack);assert(!exists&&current[0].mode.dmPelsWidth==2560&&current[1].mode.dmPosition.x==2560);
 // A failed rollback must retain its journal so a later recovery can retry.
 current={make(L"one",true,0,2560),make(L"two",false,2560,2560)};staged=current;exists=false;stages=0;commits=0;bool blockRollback=true;
 o.stage=[&](const auto& d){++stages;if(stages==2|| (blockRollback&&stages>2))return static_cast<LONG>(DISP_CHANGE_FAILED);for(auto& x:staged)if(x.device==d.device)x=d;return static_cast<LONG>(DISP_CHANGE_SUCCESSFUL);};
 o.commit=[&](){current=staged;return static_cast<LONG>(DISP_CHANGE_SUCCESSFUL);};
 assert(topologyv4::apply(target,o)==Result::RollbackFailed&&exists);blockRollback=false;stages=2;
 assert(recover(o)==Result::RecoverySucceeded&&!exists&&current[0].mode.dmPelsWidth==2560);
 // Failure to remove the journal must not silently report success; after the
 // file becomes removable the same recorded transaction remains recoverable.
 current={make(L"one",true,0,2560),make(L"two",false,2560,2560)};staged=current;exists=false;stages=0;bool canDelete=false;
 o.stage=[&](const auto& d){for(auto& x:staged)if(x.device==d.device)x=d;return static_cast<LONG>(DISP_CHANGE_SUCCESSFUL);};
 o.deleteJournal=[&](){if(!canDelete)return false;exists=false;return true;};
 assert(topologyv4::apply(target,o)==Result::CleanupFailed&&exists&&current[0].mode.dmPelsWidth==1920);
 canDelete=true;assert(recover(o)==Result::RecoverySucceeded&&!exists&&current[0].mode.dmPelsWidth==2560);
}
