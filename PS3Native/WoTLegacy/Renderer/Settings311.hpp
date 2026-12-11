#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include "SaveIO316.hpp"
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

// Explicit byte layout: independent of PPU endian, struct padding and bool ABI.
struct Settings311 {
 bool shadows=true,treeDetail=true,showFPS=false,invertX=false,invertY=false;
 int music=100,effects=100,voice=100,sensitivityX=100,sensitivityY=100;
 using Bytes=std::array<unsigned char,20>;
 enum Load {Defaults,Primary,Backup};
 bool valid()const{return music>=0&&music<=100&&effects>=0&&effects<=100&&voice>=0&&voice<=100&&sensitivityX>=25&&sensitivityX<=200&&sensitivityY>=25&&sensitivityY<=200;}
 static uint32_t checksum(const Bytes& b){uint32_t h=2166136261u;for(unsigned i=0;i<16;++i)h=(h^b[i])*16777619u;return h;}
 Bytes encode()const{Bytes b{{'W','O','T','S',1,(unsigned char)shadows,(unsigned char)treeDetail,(unsigned char)showFPS,(unsigned char)music,(unsigned char)effects,(unsigned char)voice,(unsigned char)sensitivityX,(unsigned char)sensitivityY,(unsigned char)invertX,(unsigned char)invertY,0,0,0,0,0}};auto h=checksum(b);for(int i=0;i<4;++i)b[16+i]=(h>>(24-i*8))&255;return b;}
 static bool decode(const Bytes& b,Settings311& s){
  if(b[0]!='W'||b[1]!='O'||b[2]!='T'||b[3]!='S'||b[4]!=1||b[15]||b[5]>1||b[6]>1||b[7]>1||b[13]>1||b[14]>1)return false;
  uint32_t h=0;for(unsigned i=16;i<20;++i)h=(h<<8)|b[i];if(h!=checksum(b))return false;
  Settings311 t;t.shadows=b[5];t.treeDetail=b[6];t.showFPS=b[7];t.music=b[8];t.effects=b[9];t.voice=b[10];t.sensitivityX=b[11];t.sensitivityY=b[12];t.invertX=b[13];t.invertY=b[14];if(!t.valid())return false;s=t;return true;
 }
 static bool readFile(const std::string& path,Settings311& s){FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;Bytes b{};bool ok=std::fread(b.data(),1,b.size(),f)==b.size()&&std::fgetc(f)==EOF&&!std::ferror(f);if(std::fclose(f))ok=false;return ok&&decode(b,s);}
 Load load(const std::string& path){Settings311 s;if(readFile(path,s)){*this=s;return Primary;}if(readFile(path+".bak",s)){*this=s;return Backup;}*this=Settings311{};return Defaults;}
 static bool writeFile(const std::string& path,const Settings311& s){FILE* f=std::fopen(path.c_str(),"wb");if(!f)return SaveIO316::fail("settings-open",path);auto b=s.encode();bool ok=std::fwrite(b.data(),1,b.size(),f)==b.size()&&std::fflush(f)==0;
#ifdef _WIN32
  if(ok)ok=_commit(_fileno(f))==0;
#else
  if(ok)ok=fsync(fileno(f))==0;
#endif
  if(std::fclose(f))ok=false;
  Settings311 check;if(!ok)return SaveIO316::fail("settings-write-sync-close",path);if(!readFile(path,check)||check.encode()!=b)return SaveIO316::fail("settings-verify",path);return true;
 }
 static bool replace(const std::string& from,const std::string& to){
  return SaveIO316::replace(from,to);
 }
 bool save(const std::string& path)const{
  if(!valid())return false;
  const auto tmp=path+".tmp",bak=path+".bak";
  if(!writeFile(tmp,*this))return false;
  Settings311 old;
  // Never replace a valid recovery slot with a damaged primary.
  if(readFile(path,old)||!readFile(bak,old)){
   if(!readFile(path,old))old=Settings311{};
   if(!writeFile(bak+".tmp",old)||!replace(bak+".tmp",bak))return false;
  }
  return replace(tmp,path);
 }
 float aimX(float input)const{return input*(sensitivityX/100.f)*(invertX?-1.f:1.f);}
 float aimY(float input)const{return input*(sensitivityY/100.f)*(invertY?-1.f:1.f);}
 int treeLod(int original)const{return treeDetail?original:std::min(2,original+1);}
};
