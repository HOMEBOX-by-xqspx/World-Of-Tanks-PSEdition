#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Shared by native RSX upload and host checks. HBA4 stores RGBA bytes;
// the old _aNNN suffix overrides the cutout threshold. HBM2 vehicle textures
// use content hashes as names and retain the original track cutout at 128.
struct ImageData316 {
 unsigned width=0,height=0,alphaRef=0;bool rgba=false;
 static bool vehicleName(const std::string& path){
  auto slash=path.find_last_of("/\\");auto name=path.substr(slash==std::string::npos?0:slash+1);
  if(name.size()!=25||name.compare(0,4,"v32_")||name.compare(20,5,".hbtx"))return false;
  for(unsigned i=4;i<20;++i)if(!((name[i]>='0'&&name[i]<='9')||(name[i]>='a'&&name[i]<='f')))return false;
  return true;
 }
 static bool hudName(const std::string& p){auto i=p.find_last_of("/\\");return p.substr(i==std::string::npos?0:i+1)=="hud26_a128.hbtx";}
 static size_t readLimit(const std::string& p){return 8*1024*1024+(hudName(p)?8:0);}
 static bool allocationAllowed(unsigned w,unsigned h){return w&&h&&((w<=1024&&h<=1024)||(w==2048&&h==1024));}
 static bool inspect(const std::string& path,const std::vector<unsigned char>& bytes,ImageData316& out){
  return inspectHeader(path,bytes.data(),bytes.size(),bytes.size(),out);
 }
 // Validate a streamed file without holding its payload in CPU memory.
 static bool inspectHeader(const std::string& path,const unsigned char* bytes,size_t headerBytes,size_t fileBytes,ImageData316& out){
  if(headerBytes<8||fileBytes>readLimit(path))return false;
  ImageData316 info;info.width=unsigned(bytes[4])*256+bytes[5];info.height=unsigned(bytes[6])*256+bytes[7];
  if(!allocationAllowed(info.width,info.height)||(info.width>1024&&!hudName(path)))return false;
  info.rgba=!std::memcmp(bytes,"HBA4",4);
  if(!info.rgba&&std::memcmp(bytes,"HBTX",4))return false;
  if(fileBytes!=8+size_t(info.width)*info.height*(info.rgba?4:3))return false;
  if(info.rgba){
   if(vehicleName(path))info.alphaRef=128;
   else {
    if(path.size()<10)return false;
    const auto k=path.size()-10;
    if(path.compare(k,2,"_a")||path.compare(k+5,5,".hbtx"))return false;
    for(unsigned i=2;i<5;++i){unsigned char c=path[k+i];if(c<'0'||c>'9')return false;info.alphaRef=info.alphaRef*10+c-'0';}
    if(info.alphaRef<1||info.alphaRef>255)return false;
   }
  }
  out=info;return true;
 }
 uint32_t pixel(const unsigned char* bytes,size_t i)const{
  const auto* p=bytes+8+i*(rgba?4:3);
  return (rgba?uint32_t(p[3])<<24:0xff000000u)|(uint32_t(p[0])<<16)|(uint32_t(p[1])<<8)|p[2];
 }
};
