#pragma once
#include "ImageData316.hpp"
#include <array>
#include <algorithm>
#include <cstdio>

// One main-thread workspace for startup, garage and battle images. Terrain's
// async reader keeps its independent packed buffer and never uses this storage.
struct ImageStream364 {
 struct Workspace {std::array<unsigned char,48*1024> bytes;}; // divisible by RGB and RGBA
 FILE* file=nullptr;ImageData316 info;size_t fileBytes=0;bool valid=false;
 ImageStream364()=default;
 ImageStream364(const ImageStream364&)=delete;
 ImageStream364& operator=(const ImageStream364&)=delete;
 ~ImageStream364(){if(file)std::fclose(file);}
 bool open(const std::string& path,const std::string& logicalName){
  valid=false;fileBytes=0;info=ImageData316{};
  if(file){std::fclose(file);file=nullptr;}
  file=std::fopen(path.c_str(),"rb");if(!file)return false;
  if(std::fseek(file,0,SEEK_END))return false;
  const long length=std::ftell(file);if(length<8||size_t(length)>ImageData316::readLimit(logicalName))return false;
  fileBytes=size_t(length);if(std::fseek(file,0,SEEK_SET))return false;
  unsigned char header[8];if(std::fread(header,1,8,file)!=8)return false;
  valid=ImageData316::inspectHeader(logicalName,header,sizeof header,fileBytes,info);return valid;
 }
 bool decode(uint32_t* destination,size_t pixels,Workspace& workspace){
  if(!valid||!file||!destination||pixels!=size_t(info.width)*info.height)return false;
  const size_t stride=info.rgba?4:3;size_t done=0;
  while(done<pixels){
   const size_t count=std::min(pixels-done,workspace.bytes.size()/stride),bytes=count*stride;
   if(std::fread(workspace.bytes.data(),1,bytes,file)!=bytes)return false;
   for(size_t i=0;i<count;++i){const auto* p=workspace.bytes.data()+i*stride;
    destination[done+i]=(info.rgba?uint32_t(p[3])<<24:0xff000000u)|(uint32_t(p[0])<<16)|(uint32_t(p[1])<<8)|p[2];}
   done+=count;
  }
  return std::fgetc(file)==EOF&&!std::ferror(file);
 }
};
