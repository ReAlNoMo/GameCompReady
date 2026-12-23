#pragma once
#include <windows.h>
#include <climits>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace json {
struct J {
 wchar_t type=L'n';
 std::wstring s;
 bool b=false;
 std::vector<J> a;
 std::map<std::wstring,J> o;
};
struct Parser {
 const std::wstring& s;
 size_t p=0;

 void ws(){
  while(p<s.size()&&(s[p]==L' '||s[p]==L'\t'||s[p]==L'\r'||s[p]==L'\n'))++p;
 }
 wchar_t peek()const{return p<s.size()?s[p]:L'\0';}
 wchar_t take(){
  if(p>=s.size())throw std::runtime_error("unexpected end");
  return s[p++];
 }
 bool consume(wchar_t c){
  if(peek()!=c)return false;
  ++p;
  return true;
 }
 static bool digit(wchar_t c){return c>=L'0'&&c<=L'9';}

 std::wstring str(){
  if(take()!=L'"')throw std::runtime_error("expected JSON string");
  std::wstring result;
  for(;;){
   wchar_t c=take();
   if(c==L'"')return result;
   if(c<32)throw std::runtime_error("invalid JSON character");
   if(c==L'\\'){
    c=take();
    switch(c){
     case L'"':case L'\\':case L'/':break;
     case L'n':c=L'\n';break;
     case L'r':c=L'\r';break;
     case L't':c=L'\t';break;
     case L'b':c=L'\b';break;
     case L'f':c=L'\f';break;
     case L'u':{
      unsigned unit=0;
      for(int i=0;i<4;++i){
       const wchar_t h=take();
       unit*=16;
       if(digit(h))unit+=h-L'0';
       else if(h>=L'a'&&h<=L'f')unit+=h-L'a'+10;
       else if(h>=L'A'&&h<=L'F')unit+=h-L'A'+10;
       else throw std::runtime_error("invalid Unicode escape");
      }
      c=static_cast<wchar_t>(unit);
      break;
     }
     default:throw std::runtime_error("invalid JSON escape");
    }
   }
   result+=c;
  }
 }

 std::wstring number(){
  const auto start=p;
  consume(L'-');
  auto digits=[&](){
   if(!digit(peek()))throw std::runtime_error("expected JSON digit");
   do {++p;}while(digit(peek()));
  };
  if(!consume(L'0'))digits();
  if(consume(L'.'))digits();
  if(consume(L'e')||consume(L'E')){
   if(!consume(L'+'))consume(L'-');
   digits();
  }
  return s.substr(start,p-start);
 }

 J value(unsigned depth=0){
  if(depth>64)throw std::runtime_error("JSON nesting exceeds limit");
  ws();
  J item;
  if(peek()==L'"'){item.type=L's';item.s=str();return item;}
  if(consume(L'{')){
   item.type=L'o';
   ws();
   if(consume(L'}'))return item;
   do {
    ws();
    auto key=str();
    ws();
    if(!consume(L':'))throw std::runtime_error("expected JSON colon");
    if(!item.o.emplace(std::move(key),value(depth+1)).second)throw std::runtime_error("duplicate JSON key");
    ws();
   }while(consume(L','));
   if(!consume(L'}'))throw std::runtime_error("expected end of JSON object");
  }else if(consume(L'[')){
   item.type=L'a';
   ws();
   if(consume(L']'))return item;
   do{
    item.a.push_back(value(depth+1));
    ws();
   }while(consume(L','));
   if(!consume(L']'))throw std::runtime_error("expected end of JSON array");
  }else if(s.compare(p,4,L"true")==0){item.type=L'b';item.b=true;p+=4;}
  else if(s.compare(p,5,L"false")==0){item.type=L'b';p+=5;}
  else if(s.compare(p,4,L"null")==0)p+=4;
  else {item.type=L'd';item.s=number();}
  return item;
 }
};

inline const J& get(const J& object,const wchar_t* key){
 static const J empty;
 auto it=object.o.find(key);
 return it==object.o.end()?empty:it->second;
}
inline std::wstring text(const J& object,const wchar_t* key,const std::wstring& fallback=L""){
 const auto& member=get(object,key);
 return member.type==L's'?member.s:fallback;
}
inline std::wstring convert(const std::string& data){
 if(data.empty())return L"";
 if(data.size()>static_cast<size_t>(INT_MAX))throw std::runtime_error("UTF-8 input exceeds limit");
 const auto size=static_cast<int>(data.size());
 const int length=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,data.data(),size,nullptr,0);
 if(!length)throw std::runtime_error("invalid UTF-8");
 std::wstring result(length,L'\0');
 if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,data.data(),size,result.data(),length))
  throw std::runtime_error("UTF-8 conversion failed");
 if(result.front()==0xfeff)result.erase(0,1);
 return result;
}
}
