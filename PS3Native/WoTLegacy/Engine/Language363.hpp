#pragma once
#include "LanguageData363.hpp"
#include <array>
#include <cstring>
#include <string>

struct Language363 {
 enum Code {Russian=0,English=1};
 inline static Code current=Russian;
 inline static std::string savePath;
 // UI-thread scratch only. Exact translations return permanent catalog strings.
 inline static std::array<std::string,8> scratch;
 inline static unsigned cursor=0;
 static bool cyrillic(const char* s){for(const unsigned char* p=reinterpret_cast<const unsigned char*>(s);*p;++p)if(*p==0xd0||*p==0xd1)return true;return false;}
 static bool word(unsigned char c){return c>=128||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_';}
 static const char* lookup(const char* text){
  unsigned lo=0,hi=LanguageData363::Count;
  while(lo<hi){unsigned mid=(lo+hi)/2;int c=std::strcmp(text,LanguageData363::entries[mid].ru);if(!c)return LanguageData363::entries[mid].en;if(c<0)hi=mid;else lo=mid+1;}
  return text;
 }
 static const char* tr(const char* text){return current==Russian||!cyrillic(text)?text:lookup(text);}
 static const char* render(const char* text){
  if(current==Russian||!cyrillic(text))return text;
  const char* exact=lookup(text);if(exact!=text)return exact;
  auto& out=scratch[cursor++%scratch.size()];out.clear();size_t length=std::strlen(text);
  for(size_t i=0;i<length;){int entry=-1;size_t end=i;
   if(i==0||!word(static_cast<unsigned char>(text[i-1]))||!word(static_cast<unsigned char>(text[i]))){unsigned node=0;
    for(size_t j=i;j<length;++j){const auto& n=LanguageData363::nodes[node];unsigned lo=n.first,hi=n.first+n.count;unsigned char byte=static_cast<unsigned char>(text[j]);while(lo<hi){unsigned mid=(lo+hi)/2;if(LanguageData363::edges[mid].byte<byte)lo=mid+1;else hi=mid;}
     if(lo>=unsigned(n.first)+unsigned(n.count)||LanguageData363::edges[lo].byte!=byte)break;
     node=LanguageData363::edges[lo].target;int candidate=LanguageData363::nodes[node].entry;
     if(candidate>=0&&(j+1==length||!word(static_cast<unsigned char>(text[j+1]))||!word(static_cast<unsigned char>(text[j])))){entry=candidate;end=j+1;}
    }
   }
   if(entry>=0){out+=LanguageData363::entries[unsigned(entry)].en;i=end;}else out+=text[i++];
  }
  return out.c_str();
 }
};
