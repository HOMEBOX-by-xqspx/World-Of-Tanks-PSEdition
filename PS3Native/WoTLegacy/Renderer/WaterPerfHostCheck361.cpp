#include "Bots25.hpp"
#include "Tree224.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv){
 assert(argc==2);auto tmp=std::filesystem::path(argv[1]),root=tmp.parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 double uncachedMs=0,cachedMs=0;volatile float sink=0;size_t waterPeak=0;unsigned comparisons=0,bindsBefore=0,bindsAfter=0;
 for(unsigned map=0;map<MapData356::Count;++map){MapSpace356::active=map;BattlePlan350 plan;plan.prepare(13,10,false,3610+map,map+1);RsxScene scene;assert(scene.load(dir,{},&plan.spec(0))&&scene.enablePhysics(dir));std::vector<const VehicleSpec320*> models;for(unsigned i=1;i<plan.count();++i)models.push_back(&plan.spec(i));assert(scene.addTankModels(dir,models));
  unsigned envBase=0;while(envBase<scene.batches.size()&&scene.batches[envBase].kind<4)++envBase;auto envEnd=scene.batches.size();Trees224 trees;assert(trees.load(dir+"/trees224.htr",scene.batches));Combat24 gun;assert(gun.load(dir+"/damage24.hds",scene,envBase,envEnd,trees.instances.size()));
  size_t water=0;for(const auto& b:scene.batches)if(b.kind==11){assert(b.bounds.valid);water+=b.vertices.size()*sizeof(TankVertex)+b.indices.size()*2;for(auto i:b.indices)assert(i<b.vertices.size());for(const auto& v:b.vertices){float ground=0;bool onTerrain=scene.renderHeight(v.x,v.z,ground);if(!onTerrain||v.y<ground-.03f)std::cerr<<"shore error map="<<map<<" xyz="<<v.x<<","<<v.y<<","<<v.z<<" ground="<<ground<<" sample="<<onTerrain<<"\n";assert(onTerrain&&v.y>=ground-.03f);}}
  assert(bool(water)==(map!=3&&map!=5));if(water)water+=65536;assert(water<1024*1024);waterPeak=std::max(waterPeak,water);
  for(const auto& model:scene.modelCache){assert(!model.parts.empty());for(size_t j:model.parts)assert(scene.batches[j].tankSpec==model.spec&&scene.batches[j].kind>=1&&scene.batches[j].kind<=3);}
  std::vector<bool> visited(scene.batches.size(),false);for(size_t j:scene.worldOrder){assert(j<visited.size()&&!visited[j]);visited[j]=true;}
  RBatch world;world.kind=8;auto matrix=scene.matrix(world,16.f/9);
  auto swaps=[&](const std::vector<size_t>& order){unsigned n=0;std::string previous;for(size_t j:order){const auto& b=scene.batches[j];if(b.kind<4||b.kind==6||b.kind==9||b.kind==11||!scene.visible(b))continue;if(b.kind==10&&Trees224::nearTile(b.tx,b.tz,scene.x,scene.z))continue;if(b.bounds.outside(matrix.m))continue;if(previous!=b.texture){previous=b.texture;++n;}}return n;};
  std::vector<size_t> original;for(size_t j=0;j<scene.worldOrder.size();++j)original.push_back(j);unsigned before=swaps(original),after=swaps(scene.worldOrder);assert(after<=before);bindsBefore+=before;bindsAfter+=after;
  std::cout<<"PASS perf361 static texture switches arena="<<map<<" previous="<<before<<" sorted="<<after<<" identical batch identities\n";
  const auto cache=scene.modelCache;
  for(const auto& model:cache){TankPhysics23 tank=scene.body;tank.spec=model.spec;tank.yaw=.7f;tank.swingPitch=.03f;tank.swingRoll=-.02f;tank.recoil=.1f;
   for(float aim:{-.7f,0.f,.8f}){RVec p{},d{},oldP{},oldD{};assert(scene.tankMuzzle(tank,aim,.1f,p,d));scene.modelCache.clear();assert(scene.tankMuzzle(tank,aim,.1f,oldP,oldD));scene.modelCache=cache;assert(std::hypot(p.x-oldP.x,p.z-oldP.z)<.00001f&&std::abs(p.y-oldP.y)<.00001f&&std::abs(d.x-oldD.x)+std::abs(d.y-oldD.y)+std::abs(d.z-oldD.z)<.00001f);++comparisons;}
  }
  if(map==0){TankPhysics23 tank=scene.body;RVec p{},d{};auto start=std::chrono::steady_clock::now();for(unsigned i=0;i<2000;++i){scene.tankMuzzle(tank,.01f*i,.1f,p,d);sink+=p.x;}cachedMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/2000;
   scene.modelCache.clear();start=std::chrono::steady_clock::now();for(unsigned i=0;i<200;++i){scene.tankMuzzle(tank,.01f*i,.1f,p,d);sink+=p.x;}uncachedMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/200;scene.modelCache=cache;
  }
  std::cout<<"PASS water361 arena="<<map<<" water_gpu_bytes="<<water<<" cached_models="<<cache.size()<<" HDS/tree indices preserved\n";
 }
 RsxScene cull;cull.x=cull.z=0;RBatch landmark;landmark.kind=4;landmark.tx=9;landmark.tz=9;landmark.vertices={{590,0,-20,0,0},{610,40,20,0,0}};landmark.bounds=Bounds241::from(landmark.vertices);assert(cull.visible(landmark));landmark.vertices={{990,0,-20,0,0},{1010,40,20,0,0}};landmark.bounds=Bounds241::from(landmark.vertices);assert(!cull.visible(landmark));
 std::ofstream metrics(tmp/"water361_metrics.json");metrics<<"{\"cached_muzzle_ms_per_call\":"<<cachedMs<<",\"uncached_muzzle_ms_per_call\":"<<uncachedMs<<",\"host_speedup\":"<<uncachedMs/cachedMs<<",\"static_texture_switches_before\":"<<bindsBefore<<",\"static_texture_switches_after\":"<<bindsAfter<<",\"socket_comparisons\":"<<comparisons<<",\"water_peak_gpu_bytes\":"<<waterPeak<<"}";
 std::cout<<"PASS perf361 original muzzle equivalence="<<comparisons<<" host_ms_per_call cached="<<cachedMs<<" previous="<<uncachedMs<<" speedup="<<uncachedMs/cachedMs<<" (host, not PS3 FPS) sink="<<sink<<"\n";
 std::cout<<"PASS models361 actual geometry bounds and distant tall landmarks, no model deletion\n";
 MapSpace356::active=0;
}
