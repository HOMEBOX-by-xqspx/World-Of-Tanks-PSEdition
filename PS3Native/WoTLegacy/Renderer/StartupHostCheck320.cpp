#include "ImageData316.hpp"
#include "VehicleCatalog320.hpp"
#include "Hangar27.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>

int main(int argc,char** argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 std::map<std::string,ImageData316> descriptors;size_t largest=0;unsigned models=0;
 for(unsigned i=0;i<VehicleCatalog320::Count;++i){
  const auto& selected=VehicleCatalog320::get(i);RsxScene scene;Hangar27 hangar;assert(hangar.load(dir,scene,{},&selected));assert(scene.vehicle==&selected&&scene.body.spec==&selected);assert(!scene.terrain.count()&&scene.collision.boxes.empty());
  TankMesh mesh;assert(mesh.load(dir+"/"+selected.mesh));size_t tankParts=0,gpuBytes=0;std::set<std::string> sceneTextures;
  for(const auto& batch:scene.batches){
   if(batch.kind>=1&&batch.kind<=3)++tankParts;
   gpuBytes+=batch.vertices.size()*sizeof(TankVertex)+batch.indices.size()*sizeof(uint16_t);
   if(!sceneTextures.insert(batch.texture).second)continue;
   auto it=descriptors.find(batch.texture);
   if(it==descriptors.end()){
    auto file=assetFile316(dir+"/"+batch.texture);std::ifstream stream(file,std::ios::binary);assert(stream);std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};ImageData316 info;assert(ImageData316::inspect(file,bytes,info));it=descriptors.emplace(batch.texture,info).first;
   }
   gpuBytes+=size_t(it->second.width)*it->second.height*4;
  }
  assert(tankParts==mesh.parts.size());assert(gpuBytes<128*1024*1024);largest=std::max(largest,gpuBytes);++models;
 }
 assert(models==253);std::cout<<"PASS startup hangars: 253 selected-only models, native texture acceptance, no battle map/colliders, maximum geometry+texture GPU estimate="<<largest<<" bytes (not measured RSX peak)\n";
}
