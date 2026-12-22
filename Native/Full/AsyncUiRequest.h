#pragma once
#include <windows.h>
#include <functional>
#include <memory>
#include <new>
namespace asyncui {
struct Request { HANDLE done=CreateEventW(nullptr,TRUE,FALSE,nullptr); bool argument=false; bool result=false; ~Request(){if(done)CloseHandle(done);} };
// The message owns a shared reference until the GUI processes it. If the
// window disappears with a message still queued, its allocation is retained
// until process exit, avoiding a dangling pointer across threads.
inline bool request(HWND window,UINT message,bool argument){ try {
 auto state=std::make_shared<Request>();if(!state->done)return false;state->argument=argument;
 auto holder=new(std::nothrow) std::shared_ptr<Request>(state);if(!holder)return false;
 if(!PostMessageW(window,message,0,reinterpret_cast<LPARAM>(holder))){delete holder;return false;}
 for(;;){DWORD wait=WaitForSingleObject(state->done,250);if(wait==WAIT_OBJECT_0)return state->result;if(wait!=WAIT_TIMEOUT || !IsWindow(window))return false;}
 }catch(...){return false;}
}
inline void complete(LPARAM parameter,const std::function<bool(bool)>& callback){
 std::unique_ptr<std::shared_ptr<Request>> holder(reinterpret_cast<std::shared_ptr<Request>*>(parameter));if(!holder || !*holder)return;auto state=*holder;
 try{state->result=callback && callback(state->argument);}catch(...){state->result=false;}SetEvent(state->done);
}
}
