#include "ImageData316.hpp"
#include "VehicleCatalog320.hpp"
#include "AssetPaths316.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

static std::vector<unsigned char> read(const std::filesystem::path& path){std::ifstream f(path,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
int main(int argc,char** argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();auto assets=root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR";unsigned textures=0,hashedRgba=0;std::set<std::string> loaded;
 for(const auto& entry:std::filesystem::directory_iterator(assets/"Texture")){
  if(entry.path().extension()!=".hbtx")continue;auto bytes=read(entry.path());ImageData316 info;assert(ImageData316::inspect(entry.path().generic_string(),bytes,info));++textures;
  if(info.rgba&&ImageData316::vehicleName(entry.path().generic_string())){++hashedRgba;assert(info.alphaRef==128);}
  for(size_t i:{size_t(0),size_t(info.width)*info.height-1}){auto pixel=info.pixel(bytes.data(),i);auto off=8+i*(info.rgba?4:3);assert((pixel>>24)==(info.rgba?bytes[off+3]:255));assert(((pixel>>16)&255)==bytes[off]);assert(((pixel>>8)&255)==bytes[off+1]);assert((pixel&255)==bytes[off+2]);}
  loaded.insert(entry.path().filename().string());
 }
 assert(textures>=283&&hashedRgba>=24);
 // The default IS already needs a hash-named RGBA track texture before its first frame.
 assert(loaded.count("v32_5004e8dd64223000.hbtx"));auto track=read(assets/"Texture/v32_5004e8dd64223000.hbtx");ImageData316 info;assert(ImageData316::inspect("v32_5004e8dd64223000.hbtx",track,info)&&info.rgba&&info.alphaRef==128);
 auto broken=track;broken.pop_back();assert(!ImageData316::inspect("v32_5004e8dd64223000.hbtx",broken,info));broken=track;broken[0]='?';assert(!ImageData316::inspect("v32_5004e8dd64223000.hbtx",broken,info));broken=track;broken[4]=255;assert(!ImageData316::inspect("v32_5004e8dd64223000.hbtx",broken,info));
 assert(ImageData316::inspect("legacy_a001.hbtx",track,info)&&info.alphaRef==1);assert(ImageData316::inspect("legacy_a255.hbtx",track,info)&&info.alphaRef==255);assert(!ImageData316::inspect("legacy_a256.hbtx",track,info));assert(!ImageData316::inspect("legacy_a12x.hbtx",track,info));assert(!ImageData316::inspect("legacy.hbtx",track,info));assert(!ImageData316::inspect("v32_5004e8dd6422300x.hbtx",track,info));
 // A content hash starting in 'a' must not be misread as a legacy _aNNN suffix.
 assert(ImageData316::inspect("v32_a004e8dd64223000.hbtx",track,info)&&info.alphaRef==128);
 std::vector<unsigned char> hud(8+2048*1024*4,0);std::memcpy(hud.data(),"HBA4",4);hud[4]=8;hud[6]=4;
 assert(ImageData316::inspect("Texture/hud26_a128.hbtx",hud,info)&&info.width==2048&&info.height==1024);
 assert(hud.size()==ImageData316::readLimit("Texture/hud26_a128.hbtx"));assert(!ImageData316::inspect("other_a128.hbtx",hud,info));assert(!ImageData316::allocationAllowed(2048,2048));hud.pop_back();assert(!ImageData316::inspect("hud26_a128.hbtx",hud,info));
 std::cout<<"PASS native texture upload contract: "<<textures<<" actual textures, hashed RGBA (including original 24), default IS tracks, legacy alpha, ARGB packing and malformed rejection\n";
}
