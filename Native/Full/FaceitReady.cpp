#include "FaceitReady.h"
#include <windows.h>
#include <uiautomation.h>
#include <algorithm>
#include <atomic>
#include <cwctype>
#include <memory>
#include <thread>
#include <utility>
namespace faceit {
Readiness classify(const std::vector<std::wstring>& labels){
 bool connected=false,loggedIn=false,login=false,disconnected=false;
 for(auto text:labels){
  std::transform(text.begin(),text.end(),text.begin(),[](wchar_t c){return static_cast<wchar_t>(towlower(c));});
  while(!text.empty()&&iswspace(text.front()))text.erase(text.begin());
  while(!text.empty()&&iswspace(text.back()))text.pop_back();
  if(text==L"connected"||text==L"verbunden")connected=true;
  else if(text==L"logout"||text==L"log out"||text==L"abmelden"||text==L"ausloggen")loggedIn=true;
  else if(text==L"disconnected"||text==L"not connected"||text==L"nicht verbunden"||text==L"connection lost")disconnected=true;
  else if(text==L"login"||text==L"log in"||text==L"login with faceit"||text==L"log in with faceit"||text==L"sign in"||text==L"sign in with faceit"||text==L"anmelden"||text==L"einloggen")login=true;
 }
 return login?Readiness::LoginRequired:disconnected?Readiness::Disconnected:connected&&loggedIn?Readiness::Connected:Readiness::Unknown;
}
Readiness classifyWindows(const std::vector<std::vector<std::wstring>>& windows){
 Readiness result=Readiness::Unknown;
 for(const auto& labels:windows){
  auto state=classify(labels);
  if(state==Readiness::LoginRequired)return state;
  if(state==Readiness::Disconnected || (state==Readiness::Connected && result==Readiness::Unknown))result=state;
 }
 return result;
}
namespace {
struct Context{IUIAutomation* automation;DWORD session;std::vector<std::vector<std::wstring>> windows;};
void add(std::vector<std::wstring>& labels,BSTR s){if(s&&SysStringLen(s)&&SysStringLen(s)<256)labels.emplace_back(s,SysStringLen(s));if(s)SysFreeString(s);}
BOOL CALLBACK inspect(HWND window,LPARAM value){auto& c=*reinterpret_cast<Context*>(value);DWORD pid=0,session=0;GetWindowThreadProcessId(window,&pid);if(!pid||!ProcessIdToSessionId(pid,&session)||session!=c.session)return TRUE;HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!process)return TRUE;wchar_t path[32768]{};DWORD len=32768;bool ok=QueryFullProcessImageNameW(process,0,path,&len)!=FALSE;CloseHandle(process);if(!ok)return TRUE;std::wstring name(path);auto pos=name.find_last_of(L"\\/");if(pos!=std::wstring::npos)name=name.substr(pos+1);if(_wcsicmp(name.c_str(),L"faceitclient.exe"))return TRUE;
 std::vector<std::wstring> labels;
 IUIAutomationElement* root=nullptr;if(FAILED(c.automation->ElementFromHandle(window,&root))||!root)return TRUE;IUIAutomationCondition* condition=nullptr;IUIAutomationElementArray* matches=nullptr;if(SUCCEEDED(c.automation->CreateTrueCondition(&condition))&&condition&&SUCCEEDED(root->FindAll(TreeScope_Descendants,condition,&matches))&&matches){int count=0;if(SUCCEEDED(matches->get_Length(&count)))for(int i=0;i<std::min(count,512);++i){IUIAutomationElement* e=nullptr;BOOL off=TRUE;if(FAILED(matches->GetElement(i,&e))||!e)continue;if(SUCCEEDED(e->get_CurrentIsOffscreen(&off))&&!off){BSTR nameValue=nullptr;if(SUCCEEDED(e->get_CurrentName(&nameValue)))add(labels,nameValue);else if(nameValue)SysFreeString(nameValue);CONTROLTYPEID type=0;BOOL password=TRUE;if(SUCCEEDED(e->get_CurrentControlType(&type))&&type==UIA_TextControlTypeId&&SUCCEEDED(e->get_CurrentIsPassword(&password))&&!password){VARIANT v;VariantInit(&v);if(SUCCEEDED(e->GetCurrentPropertyValue(UIA_ValueValuePropertyId,&v))&&v.vt==VT_BSTR&&v.bstrVal&&SysStringLen(v.bstrVal)<256)labels.emplace_back(v.bstrVal,SysStringLen(v.bstrVal));VariantClear(&v);}}e->Release();}}if(matches)matches->Release();if(condition)condition->Release();root->Release();
 DWORD finalPid=0;
 GetWindowThreadProcessId(window,&finalPid);
 if(finalPid==pid && !labels.empty())c.windows.push_back(std::move(labels));
 return TRUE;
}
std::atomic<bool> workerBusy{false};
}
bool waitUntilReady(const std::function<bool()>& cancelled,const std::function<bool()>& running,const std::function<bool()>& probe,const std::function<void()>& pause){while(!cancelled()&&running()){if(probe())return !cancelled()&&running();if(!cancelled()&&running())pause();}return false;}
bool connected(){HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);bool uninit=SUCCEEDED(init);if(FAILED(init)&&init!=RPC_E_CHANGED_MODE)return false;IUIAutomation* a=nullptr;HRESULT hr=CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_IUIAutomation,reinterpret_cast<void**>(&a));Context c{a,0,{}};if(SUCCEEDED(hr)&&a&&ProcessIdToSessionId(GetCurrentProcessId(),&c.session))EnumWindows(inspect,reinterpret_cast<LPARAM>(&c));if(a)a->Release();if(uninit)CoUninitialize();return classifyWindows(c.windows)==Readiness::Connected;}
bool waitForConnected(unsigned timeoutMs){bool expected=false;if(!workerBusy.compare_exchange_strong(expected,true))return false;struct State{std::atomic<bool> stop{false},found{false};HANDLE done=CreateEventW(nullptr,TRUE,FALSE,nullptr);~State(){if(done)CloseHandle(done);}};auto state=std::make_shared<State>();if(!state->done){workerBusy=false;return false;}try{std::thread([state](){while(!state->stop.load()){if(connected()){state->found=true;break;}for(int i=0;i<10&&!state->stop.load();++i)Sleep(100);}workerBusy=false;SetEvent(state->done);}).detach();}catch(...){workerBusy=false;return false;}DWORD result=WaitForSingleObject(state->done,timeoutMs);state->stop=true;return result==WAIT_OBJECT_0&&state->found.load();}
}
