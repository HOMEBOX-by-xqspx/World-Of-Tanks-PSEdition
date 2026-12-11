#pragma once
#include "ImageData316.hpp"
struct Minimap356 {
 static bool patch(const std::vector<unsigned char>& bytes,void* destination,unsigned width,unsigned height,unsigned imageHeight=256){
  ImageData316 info;if(!destination||width<256||height<imageHeight||(imageHeight!=160&&imageHeight!=256)||!ImageData316::inspect("minimap356_a001.hbtx",bytes,info)||info.width!=256||info.height!=imageHeight)return false;
  auto* pixels=static_cast<uint32_t*>(destination);
  for(unsigned y=0;y<imageHeight;++y)for(unsigned x=0;x<256;++x)pixels[y*width+x]=info.pixel(bytes.data(),y*256+x);
  return true;
 }
};
