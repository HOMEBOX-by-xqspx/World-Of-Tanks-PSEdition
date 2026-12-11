#pragma once
#include "RsxScene.hpp"
#include <fstream>
#include <cstring>
inline bool appendWater361(const std::string& dir,std::vector<RBatch>& batches){
 std::ifstream f(assetFile316(dir+"/water361.hwt"),std::ios::binary);
 if(!f)return true; // Earlier resource sets remain readable by host fixtures.
 char magic[4];if(!f.read(magic,4)||std::memcmp(magic,"HWT1",4))return false;
 auto u32=[&](){unsigned char b[4]={};f.read(reinterpret_cast<char*>(b),4);return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];};
 unsigned count=u32();if(!f||count>1024)return false;size_t bytes=0;std::vector<RBatch> result;
 for(unsigned k=0;k<count;++k){RBatch b;b.kind=11;b.tx=int32_t(u32());b.tz=int32_t(u32());unsigned n=u32();bytes+=size_t(n)*sizeof(TankVertex);
  if(!f||!n||n>65535||n%3||bytes>4*1024*1024)return false;
  b.texture="water361_a001.hbtx";b.vertices.reserve(n);b.indices.reserve(n);
  for(unsigned i=0;i<n;++i){float a[5];for(float& v:a){uint32_t raw=u32();std::memcpy(&v,&raw,4);if(!std::isfinite(v))return false;}b.vertices.push_back({a[0],a[1],a[2],a[3],a[4]});b.indices.push_back(uint16_t(i));}
  if(!f)return false;
  result.push_back(std::move(b));
 }
 if(f.peek()!=EOF)return false;
 for(auto& b:result)batches.push_back(std::move(b));
 return true;
}
