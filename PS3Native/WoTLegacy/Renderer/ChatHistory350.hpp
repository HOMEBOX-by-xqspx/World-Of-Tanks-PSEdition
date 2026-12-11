#pragma once
#include "LocalStore316.hpp"
#include <array>
#include <cstdint>
struct ChatHistory350 {
 static constexpr unsigned Size=30;
 std::array<uint32_t,Size> ids{};
 unsigned count=0;
 using Bytes=std::array<unsigned char,136>;
 static uint32_t checksum(const Bytes& b){uint32_t h=2166136261u;for(unsigned i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;return h;}
 bool valid()const{if(count>Size)return false;for(unsigned i=0;i<Size;++i){if(i<count){if(!ids[i]||ids[i]>200)return false;}else if(ids[i])return false;}return true;}
 bool contains(unsigned id)const{for(unsigned i=0;i<count;++i)if(ids[i]==id)return true;return false;}
 void add(unsigned id){for(unsigned i=Size-1;i>0;--i)ids[i]=ids[i-1];ids[0]=id;count=std::min(Size,count+1);}
 Bytes encode()const{Bytes b{};b[0]='W';b[1]='C';b[2]='H';b[3]='T';b[7]=1;b[11]=static_cast<unsigned char>(count);for(unsigned i=0;i<Size;++i)for(unsigned k=0;k<4;++k)b[12+i*4+k]=static_cast<unsigned char>(ids[i]>>(24-k*8));auto h=checksum(b);for(unsigned k=0;k<4;++k)b[132+k]=static_cast<unsigned char>(h>>(24-k*8));return b;}
 static bool decode(const Bytes& b,ChatHistory350& out){if(b[0]!='W'||b[1]!='C'||b[2]!='H'||b[3]!='T'||b[4]||b[5]||b[6]||b[7]!=1||b[8]||b[9]||b[10])return false;ChatHistory350 h;h.count=b[11];for(unsigned i=0;i<Size;++i)for(unsigned k=0;k<4;++k)h.ids[i]=(h.ids[i]<<8)|b[12+i*4+k];uint32_t sum=0;for(unsigned k=0;k<4;++k)sum=(sum<<8)|b[132+k];if(!h.valid()||checksum(b)!=sum)return false;out=h;return true;}
 void load(const std::string& path){ChatHistory350 h;if(LocalStore316::read(path,h)||LocalStore316::read(path+".bak",h))*this=h;else *this=ChatHistory350{};}
};
