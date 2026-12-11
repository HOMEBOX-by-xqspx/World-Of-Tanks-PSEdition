#pragma once
#include "AssetPaths316.hpp"
#include "RsxScene.hpp"
#include <fstream>
#include <cstring>
#include <cmath>
#include <array>
#include <limits>
struct TreeSpecies224 { std::array<std::vector<size_t>,3> lod; };
struct TreeInstance224 { unsigned species; int tx,tz; RMat model; };
struct Trees224 {
 std::vector<TreeSpecies224> species;
 std::vector<TreeInstance224> instances;
 static bool nearTile(int tx,int tz,float x,float z){float dx=tx*100+50-x,dz=tz*100+50-z;return dx*dx+dz*dz<=155.f*155.f;}
 static int level(float d2){return d2<45.f*45.f?0:d2<80.f*80.f?1:2;}
 bool load(const std::string& path,std::vector<RBatch>& batches){
  std::ifstream f(assetFile316(path),std::ios::binary);char magic[4];if(!f.read(magic,4)||std::memcmp(magic,"HTR1",4))return false;
  auto u32=[&](){unsigned char b[4]={};f.read(reinterpret_cast<char*>(b),4);return (uint32_t(b[0])<<24)|(uint32_t(b[1])<<16)|(uint32_t(b[2])<<8)|b[3];};
  auto fl=[&](){uint32_t i=u32();float v;std::memcpy(&v,&i,4);return v;};
  uint32_t n=u32();if(!f||n>128)return false;size_t bytes=0;species.resize(n);
  for(auto& s:species)for(auto& level:s.lod){uint32_t parts=u32();if(!f||!parts||parts>32)return false;
   for(uint32_t j=0;j<parts;j++){RBatch b;b.kind=9;uint32_t len=u32(),nv=u32(),ni=u32();if(!f||!len||len>80||!nv||nv>65535||!ni||ni%3||ni>1000000)return false;
    bytes+=size_t(nv)*20+size_t(ni)*2;if(bytes>4*1024*1024)return false;b.texture.resize(len);if(!f.read(&b.texture[0],len)||b.texture.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")!=std::string::npos)return false;
    b.vertices.reserve(nv);for(uint32_t k=0;k<nv;k++){TankVertex v{fl(),fl(),fl(),fl(),fl()};if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.u)||!std::isfinite(v.v))return false;b.vertices.push_back(v);}
    b.indices.resize(ni);for(auto& ix:b.indices){unsigned char p[2]={};f.read(reinterpret_cast<char*>(p),2);ix=uint16_t(p[0]*256+p[1]);if(ix>=nv)return false;}if(!f)return false;level.push_back(batches.size());batches.push_back(std::move(b));
   }
  }
  n=u32();if(!f||n>20000)return false;instances.reserve(n);
  for(uint32_t j=0;j<n;j++){TreeInstance224 t{};t.species=u32();t.tx=int32_t(u32());t.tz=int32_t(u32());if(t.species>=species.size()||t.tx<-100||t.tx>100||t.tz<-100||t.tz>100)return false;float m[12];for(float& v:m){v=fl();if(!std::isfinite(v))return false;}t.model={{m[0],m[3],m[6],m[9],m[1],m[4],m[7],m[10],m[2],m[5],m[8],m[11],0,0,0,1}};instances.push_back(t);}
  return bool(f)&&f.peek()==EOF;
 }
};
inline RMat treeMatrix224(const RMat& a,const RMat& b){RMat c{};for(int i=0;i<4;i++)for(int j=0;j<4;j++)for(int k=0;k<4;k++)c.m[i*4+j]+=a.m[i*4+k]*b.m[k*4+j];return c;}
