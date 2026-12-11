#pragma once
#include <cerrno>
#include <cstdio>
#include <string>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif
struct SaveIO316 {
 inline static void(*diagnostic)(const char*)=nullptr;
 static bool fail(const char* operation,const std::string& path){int code=errno;char message[512];std::snprintf(message,sizeof message,"save316 %s failed errno=%d path=%s",operation,code,path.c_str());if(diagnostic)diagnostic(message);errno=code;return false;}
 static bool directory(const std::string& path){
#ifdef _WIN32
  int rc=_mkdir(path.c_str());
#else
  int rc=mkdir(path.c_str(),0777);
#endif
  if(!rc)return true;
  struct stat st{};if(errno==EEXIST&&!stat(path.c_str(),&st)&&(st.st_mode&S_IFDIR))return true;
  return fail("mkdir",path);
 }
 static bool replace(const std::string& from,const std::string& to,int(*renameFile)(const char*,const char*)=std::rename){
  if(renameFile(from.c_str(),to.c_str())==0)return true;
  // LV2 and Windows may refuse rename over an existing destination. The store
  // guarantees a verified second slot before this non-atomic replacement.
  int reason=errno;struct stat st{};
  if(reason!=EEXIST&&reason!=ENOTEMPTY&&!(reason==EACCES&&!stat(to.c_str(),&st)&&(st.st_mode&S_IFREG))){errno=reason;return fail("rename",to);}
  if(std::remove(to.c_str()))return fail("unlink-existing",to);
  if(renameFile(from.c_str(),to.c_str()))return fail("rename-after-unlink",to);
  return true;
 }
};
