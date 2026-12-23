#include "FaceitReady.h"
#include <cassert>
int main(){using faceit::classify;using faceit::Readiness;
 assert(classify({L"Connected"})==Readiness::Unknown);
 assert(classify({L"LOGOUT"})==Readiness::Unknown);
 assert(classify({L"Connected",L"LOGOUT"})==Readiness::Connected);
 assert(classify({L"LOGIN WITH FACEIT"})==Readiness::LoginRequired);
 assert(classify({L"connected",L"logout",L"LOGIN WITH FACEIT"})==Readiness::LoginRequired);
 assert(classify({L"connected",L"logout",L"disconnected"})==Readiness::Disconnected);
 assert(classify({L"  VERBUNDEN ",L"Abmelden"})==Readiness::Connected);
 assert(classify({L"Connected",L"Log in"})==Readiness::LoginRequired);
 assert(classify({L"Connected",L"Disconnected"})==Readiness::Disconnected);
 assert(classify({L"Not connected"})==Readiness::Disconnected);
 assert(classify({L"Waiting for game to launch"})==Readiness::Unknown);
 assert(classify({})==Readiness::Unknown);
 assert(faceit::classifyWindows({{L"Connected"},{L"LOGOUT"}})==Readiness::Unknown);
 assert(faceit::classifyWindows({{L"Connected",L"LOGOUT"},{L"Disconnected"}})==Readiness::Disconnected);
 assert(faceit::classifyWindows({{L"Disconnected"},{L"LOGIN WITH FACEIT"}})==Readiness::LoginRequired);
 int scans=0,pauses=0;bool cancel=false,alive=true;
 auto cancelled=[&](){return cancel;};auto running=[&](){return alive;};auto pause=[&](){++pauses;};
 assert(faceit::waitUntilReady(cancelled,running,[&](){return ++scans==3;},pause));assert(scans==3&&pauses==2);
 scans=0;cancel=false;assert(!faceit::waitUntilReady(cancelled,running,[&](){++scans;cancel=true;return true;},pause));assert(scans==1);
 cancel=false;alive=true;assert(!faceit::waitUntilReady(cancelled,running,[&](){alive=false;return false;},pause));
 cancel=true;scans=0;assert(!faceit::waitUntilReady(cancelled,running,[&](){++scans;return true;},pause));assert(scans==0);
}
