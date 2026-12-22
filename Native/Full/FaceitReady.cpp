#include "FaceitReady.h"
#include <windows.h>
#include <uiautomation.h>
#include <string>
#include <atomic>
#include <memory>
#include <thread>

namespace faceit {
namespace {
struct Context { IUIAutomation* automation; DWORD session; bool connected=false; };
BOOL CALLBACK inspect(HWND window, LPARAM value) {
 auto& c=*reinterpret_cast<Context*>(value);
 DWORD pid=0, session=0; GetWindowThreadProcessId(window,&pid);
 if(!pid || !ProcessIdToSessionId(pid,&session) || session!=c.session) return TRUE;
 HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid); if(!process)return TRUE;
 wchar_t path[32768]{}; DWORD len=32768; bool ok=QueryFullProcessImageNameW(process,0,path,&len)!=FALSE; CloseHandle(process);
 if(!ok)return TRUE; std::wstring name(path); auto pos=name.find_last_of(L"\\/"); if(pos!=std::wstring::npos) name=name.substr(pos+1);
 if(_wcsicmp(name.c_str(),L"faceitclient.exe")!=0)return TRUE;
 IUIAutomationElement* root=nullptr; if(FAILED(c.automation->ElementFromHandle(window,&root)) || !root)return TRUE;
 IUIAutomationCondition* condition=nullptr; IUIAutomationElementArray* matches=nullptr; VARIANT query; VariantInit(&query); query.vt=VT_BSTR; query.bstrVal=SysAllocString(L"Connected");
 if(query.bstrVal && SUCCEEDED(c.automation->CreatePropertyCondition(UIA_NamePropertyId,query,&condition)) && condition && SUCCEEDED(root->FindAll(TreeScope_Descendants,condition,&matches)) && matches) {int count=0;if(SUCCEEDED(matches->get_Length(&count)))for(int i=0;i<count && !c.connected;++i){IUIAutomationElement* element=nullptr;BOOL offscreen=TRUE;if(SUCCEEDED(matches->GetElement(i,&element)) && element){if(SUCCEEDED(element->get_CurrentIsOffscreen(&offscreen)) && !offscreen)c.connected=true;element->Release();}}}
 if(matches)matches->Release(); if(condition)condition->Release(); VariantClear(&query); root->Release();
 return c.connected?FALSE:TRUE;
}
}
bool connected() {
 HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED); bool uninit=SUCCEEDED(init); if(FAILED(init) && init!=RPC_E_CHANGED_MODE)return false;
 IUIAutomation* automation=nullptr; HRESULT hr=CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_IUIAutomation,reinterpret_cast<void**>(&automation));
 Context c{automation,0,false}; if(SUCCEEDED(hr) && automation && ProcessIdToSessionId(GetCurrentProcessId(),&c.session))EnumWindows(inspect,reinterpret_cast<LPARAM>(&c));
 if(automation)automation->Release(); if(uninit)CoUninitialize(); return c.connected;
}
bool waitForConnected(unsigned timeoutMs) {
 struct State { std::atomic<bool> stop{false}; std::atomic<bool> found{false}; HANDLE done=CreateEventW(nullptr,TRUE,FALSE,nullptr); ~State(){if(done)CloseHandle(done);} };
 auto state=std::make_shared<State>(); if(!state->done)return false;
 try { std::thread([state](){
  while(!state->stop.load()) { if(connected()){state->found.store(true);break;} for(int i=0;i<10 && !state->stop.load();++i)Sleep(100); }
  SetEvent(state->done);
 }).detach(); } catch(...) {return false;}
 DWORD wait=WaitForSingleObject(state->done,timeoutMs); state->stop.store(true);
 return wait==WAIT_OBJECT_0 && state->found.load();
}
}
