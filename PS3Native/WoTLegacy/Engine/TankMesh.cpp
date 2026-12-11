#include "AssetPaths316.hpp"
#include "TankMesh.hpp"
#include <fstream>
#include <cstring>
#include <cmath>
#include <set>
static bool u32(std::istream& f,uint32_t& v){unsigned char b[4];if(!f.read((char*)b,4))return false;v=(uint32_t(b[0])<<24)|(uint32_t(b[1])<<16)|(uint32_t(b[2])<<8)|b[3];return true;}
static bool fl(std::istream& f,float& v){uint32_t b;if(!u32(f,b))return false;std::memcpy(&v,&b,4);return std::isfinite(v);}
bool TankMesh::load(const std::string& path){return loadInternal(path,true);}
bool TankMesh::loadInternal(const std::string& path,bool references){std::ifstream f(assetFile316(path),std::ios::binary|std::ios::ate);auto fileSize=f.tellg();if(fileSize<8||fileSize>16*1024*1024)return false;f.seekg(0);size_t totalBytes=0;char magic[4];uint32_t n;if(!f.read(magic,4)||(std::memcmp(magic,"HBM1",4)&&std::memcmp(magic,"HBM2",4)&&std::memcmp(magic,"HBM3",4))||!u32(f,n)||!n||n>64)return false;std::vector<TankPart> tmp;std::set<std::string> names;
if(!std::memcmp(magic,"HBM3",4)){
 if(!references||n>4)return false;
 auto slash=path.find_last_of("/\\");auto dir=slash==std::string::npos?std::string{}:path.substr(0,slash+1);
 for(uint32_t j=0;j<n;++j){char file[64];float pivot[3];if(!f.read(file,64)||!std::memchr(file,0,64))return false;std::string name=file;
  if(name.empty()||name.find_first_of("/\\:")!=std::string::npos||name.find("..")!=std::string::npos||name.size()<5||name.substr(name.size()-4)!=".hbm")return false;
  for(auto& p:pivot)if(!fl(f,p)||std::abs(p)>100)return false;
  TankMesh component;if(!component.loadInternal(dir+name,false))return false;
  for(auto& part:component.parts){totalBytes+=part.vertices.size()*sizeof(TankVertex)+part.indices.size()*2;if(totalBytes>16*1024*1024)return false;if(!names.insert(part.name).second||tmp.size()>=64)return false;for(unsigned k=0;k<3;++k)part.pivot[k]+=pivot[k];tmp.push_back(std::move(part));}
 }
 if(tmp.empty()||f.peek()!=EOF)return false;
 parts.swap(tmp);return true;
}
for(uint32_t j=0;j<n;++j){TankPart p;char name[64];uint32_t nv,ni;if(!f.read(name,64)||!std::memchr(name,0,64)||!u32(f,p.material)||p.material>1||!u32(f,nv)||!nv||nv>65535||!u32(f,ni)||!ni||ni>1000000||ni%3)return false;p.name=name;if(p.name.empty()||!names.insert(p.name).second)return false;for(float& v:p.pivot)if(!fl(f,v))return false;if(!std::memcmp(magic,"HBM2",4)){char texture[64];if(!f.read(texture,64)||!std::memchr(texture,0,64))return false;p.texture=texture;if(p.texture.empty()||p.texture.find_first_of("/\\:")!=std::string::npos||p.texture.size()<6||p.texture.substr(p.texture.size()-5)!=".hbtx")return false;}auto remaining=fileSize-f.tellg();if(!f||remaining<std::streamoff(size_t(nv)*sizeof(TankVertex)+size_t(ni)*2))return false;p.vertices.resize(nv);for(auto& v:p.vertices)if(!fl(f,v.x)||!fl(f,v.y)||!fl(f,v.z)||!fl(f,v.u)||!fl(f,v.v))return false;p.indices.resize(ni);for(auto& i:p.indices){unsigned char b[2];if(!f.read((char*)b,2))return false;i=(uint16_t(b[0])<<8)|b[1];if(i>=nv)return false;}tmp.push_back(std::move(p));}if(f.peek()!=EOF)return false;parts.swap(tmp);return true;}
