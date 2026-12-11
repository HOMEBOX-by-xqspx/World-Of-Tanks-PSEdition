#pragma once
#include "Language363.hpp"
#include "LocalStore316.hpp"

struct LanguageSave363 {
 unsigned code=Language363::Russian;
 using Bytes=std::array<unsigned char,12>;
 bool valid()const{return code<=Language363::English;}
 static uint32_t checksum(const Bytes& b){uint32_t h=2166136261u;for(unsigned i=0;i<8;++i)h=(h^b[i])*16777619u;return h;}
 Bytes encode()const{Bytes b{{'W','L','N','G',1,static_cast<unsigned char>(code),0,0,0,0,0,0}};uint32_t h=checksum(b);for(unsigned i=0;i<4;++i)b[8+i]=(h>>(24-i*8))&255;return b;}
 static bool decode(const Bytes& b,LanguageSave363& out){if(b[0]!='W'||b[1]!='L'||b[2]!='N'||b[3]!='G'||b[4]!=1||b[5]>1||b[6]||b[7])return false;uint32_t h=0;for(unsigned i=8;i<12;++i)h=(h<<8)|b[i];if(h!=checksum(b))return false;out.code=b[5];return true;}
 bool load(const std::string& path){if(LocalStore316::read(path,*this)||LocalStore316::read(path+".bak",*this)){Language363::current=static_cast<Language363::Code>(code);return true;}code=Language363::Russian;Language363::current=Language363::Russian;return false;}
 bool save(const std::string& path)const{
  LanguageSave363 prior;
  if(!LocalStore316::read(path,prior)&&!LocalStore316::read(path+".bak",prior)){
   // The first recovery copy must contain the actual selected language.
   if(!LocalStore316::write(path+".bak.tmp",*this)||!Settings311::replace(path+".bak.tmp",path+".bak"))return false;
  }
  return LocalStore316::save(path,*this);
 }
};
