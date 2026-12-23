#pragma once
#include <string>
namespace gameresolution {
enum class Status { Found, NotFound, Unsupported, Ambiguous, Invalid };
struct Result { Status status=Status::NotFound; unsigned width=0,height=0; double hertz=0; bool safeForDisplaySwitch=false; };
Result parse(const std::wstring& game,const std::string& content);
Result detect(const std::wstring& game);
}
