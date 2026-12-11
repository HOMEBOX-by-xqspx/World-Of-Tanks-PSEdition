#pragma once
#include "AssetPaths316.hpp"
#include "RsxScene.hpp"
#include <fstream>
#include <cmath>
#include <cstring>
#include <iterator>
inline bool loadEnvironment22(const std::string& path,std::vector<RBatch>& out,const LoadProgress30& progress={},const UploadBatch364& upload={}){
 std::ifstream f(assetFile316(path),std::ios::binary);char magic[4];if(!f.read(magic,4)||std::memcmp(magic,"HBE1",4))return false;
 auto u32=[&](){unsigned char b[4]={};f.read(reinterpret_cast<char*>(b),4);return (uint32_t(b[0])<<24)|(uint32_t(b[1])<<16)|(uint32_t(b[2])<<8)|b[3];};
 auto fl=[&](){uint32_t i=u32();float v;std::memcpy(&v,&i,4);return v;};
 uint32_t n=u32();if(!f||n>20000)return false;std::vector<RBatch> list;size_t bytes=0;
 for(uint32_t i=0;i<n;i++){RBatch b;b.kind=u32();b.tx=int32_t(u32());b.tz=int32_t(u32());uint32_t len=u32(),nv=u32(),ni=u32();if(!f||b.kind<4||(b.kind>7&&b.kind!=10)||len<1||len>80||!nv||nv>65535||!ni||ni%3||ni>1000000)return false;
  bytes+=size_t(nv)*20+size_t(ni)*2;const size_t budget=WOT_BLOCK316&&MapSpace356::active==3?64*1024*1024:WOT_BLOCK316&&MapSpace356::active==5?32*1024*1024:24*1024*1024;if(bytes>budget)return false;b.texture.resize(len);if(!f.read(&b.texture[0],len)||b.texture.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")!=std::string::npos)return false;
  b.vertices.reserve(nv);for(uint32_t j=0;j<nv;j++){TankVertex v{fl(),fl(),fl(),fl(),fl()};if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.u)||!std::isfinite(v.v))return false;b.vertices.push_back(v);}
  b.indices.resize(ni);for(auto& ix:b.indices){unsigned char p[2]={};f.read(reinterpret_cast<char*>(p),2);ix=uint16_t(p[0]*256+p[1]);if(ix>=nv)return false;}if(!f)return false;
  // The optional native uploader consumes one validated batch at a time.
  // CPU indices remain available until the damage descriptor has been validated.
  b.bounds=Bounds241::from(b.vertices);if(upload&&!upload(b,out.size()+i))return false;
  list.push_back(std::move(b));if(progress)progress(i+1,n);}
 if(f.peek()!=EOF)return false;
 out.insert(out.end(),std::make_move_iterator(list.begin()),std::make_move_iterator(list.end()));return true;
}
