#include "TopologyV4TransactionAdapter.h"
#include "TopologyV4Windows.h"
namespace topologyv4 {
TransactionAdapter::TransactionAdapter(std::wstring path):path_(std::move(path)){}
Ops TransactionAdapter::ops(){ Ops o;
 o.enumerate=enumerateWindows; o.test=testDisplay; o.stage=stageDisplay; o.commit=commitDisplay;
 o.loadJournal=[this](Journal& j){auto s=held_?lease_.read(j,error_):lease_.open(path_,j,error_); if(s==LoadResult::Found){held_=true;return JournalStatus::Found;} if(s==LoadResult::Missing)return JournalStatus::Missing; if(s==LoadResult::Invalid)return JournalStatus::Invalid;return JournalStatus::Error;};
 o.createJournal=[this](const Journal& j){if(held_){error_=ERROR_ALREADY_EXISTS;return false;} held_=lease_.create(path_,j,error_);return held_;};
 o.deleteJournal=[this](){if(!held_){error_=ERROR_INVALID_HANDLE;return false;} if(!lease_.remove(error_))return false;held_=false;return true;};
 return o; }
}
