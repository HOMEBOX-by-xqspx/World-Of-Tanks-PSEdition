#pragma once
#include "Settings311.hpp"

// Fixed records, verified writes, independent recovery slot. No writes in a frame
// except explicit start/settlement/retry actions. Settings311 retains its schema.
struct LocalStore316 {
 template<class R> static bool read(const std::string& path,R& result){
  FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;typename R::Bytes b{};
  bool ok=std::fread(b.data(),1,b.size(),f)==b.size()&&std::fgetc(f)==EOF&&!std::ferror(f);
  if(std::fclose(f))ok=false;
  return ok&&R::decode(b,result);
 }
 template<class R> static bool write(const std::string& path,const R& record){
  if(!record.valid())return false;
  FILE* f=std::fopen(path.c_str(),"wb");if(!f)return SaveIO316::fail("progress-open",path);auto b=record.encode();
  bool ok=std::fwrite(b.data(),1,b.size(),f)==b.size()&&std::fflush(f)==0;
#ifdef _WIN32
  if(ok)ok=_commit(_fileno(f))==0;
#else
  if(ok)ok=fsync(fileno(f))==0;
#endif
  if(std::fclose(f))ok=false;
  R check;if(!ok)return SaveIO316::fail("progress-write-sync-close",path);if(!read(path,check)||check.encode()!=b)return SaveIO316::fail("progress-verify",path);return true;
 }
 template<class R> static bool save(const std::string& path,const R& record){
  const auto tmp=path+".tmp",bak=path+".bak";if(!write(tmp,record))return false;R old;
  if(read(path,old)||!read(bak,old)){
   if(!read(path,old))old=R{};
   if(!write(bak+".tmp",old)||!Settings311::replace(bak+".tmp",bak))return false;
  }
  return Settings311::replace(tmp,path);
 }
};
