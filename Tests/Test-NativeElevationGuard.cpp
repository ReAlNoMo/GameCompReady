#include "ElevationGuard.h"
#include <cassert>
int main(){using namespace elevationguard; assert(classify(true,false)==Result::Allowed); assert(classify(true,true)==Result::Elevated); assert(classify(false,false)==Result::Unknown); assert(message(Result::Elevated,false).find(L"Administratorrechte")!=std::wstring::npos); assert(message(Result::Elevated,true).find(L"administrator")!=std::wstring::npos); assert(message(Result::Unknown,true).find(L"could not")!=std::wstring::npos); assert(current()!=Result::Unknown);}
