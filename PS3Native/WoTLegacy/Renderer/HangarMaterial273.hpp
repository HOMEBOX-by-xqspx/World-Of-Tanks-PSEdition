#pragma once
#include "AssetPaths316.hpp"
#include <vector>
#include <string>
#include <fstream>
#include <cmath>
#include <cstdint>
#include <cstring>
struct HangarLightVertex273 {float u,v,r,g,b;};
static_assert(sizeof(HangarLightVertex273)==20,"Unexpected garage vertex layout");
inline bool loadHangarLight273(const std::string& path,size_t expected,std::vector<HangarLightVertex273>& out){
 std::ifstream f(assetFile316(path),std::ios::binary);char magic[4];if(!f.read(magic,4)||std::memcmp(magic,"HGL1",4))return false;
 auto word=[&](){unsigned char p[4]={};f.read(reinterpret_cast<char*>(p),4);return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];};
 auto fl=[&](){uint32_t n=word();float v;std::memcpy(&v,&n,4);return v;};
 auto count=word();if(!f||!count||count!=expected||count>65535)return false;
 std::vector<HangarLightVertex273> tmp;tmp.reserve(count);
 for(uint32_t i=0;i<count;++i){HangarLightVertex273 a{fl(),fl(),fl(),fl(),fl()};if(!f||!std::isfinite(a.u)||!std::isfinite(a.v)||!std::isfinite(a.r)||!std::isfinite(a.g)||!std::isfinite(a.b)||std::abs(a.u)>64||std::abs(a.v)>64||a.r<0||a.g<0||a.b<0||a.r>2||a.g>2||a.b>2)return false;tmp.push_back(a);}
 if(f.peek()!=EOF)return false;out.swap(tmp);return true;
}
