#include "Frontend340.hpp"
#include "Bots25.hpp"
#include "Tree224.hpp"
#include "Loading30.hpp"
#include "Minimap356.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

static std::vector<unsigned char> readMap(const std::string& path){std::ifstream f(assetFile316(path),std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
int main(int argc,char** argv){
 assert(argc==2);auto tmp=std::filesystem::path(argv[1]),root=tmp.parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 std::set<unsigned> randomMaps;for(unsigned seed=1;seed<=600;++seed){BattlePlan350 p;p.prepare(13,3,false,seed,0);randomMaps.insert(p.map);assert(p.map<MapData356::Count);p.prepare(13,10,true,seed,1);assert(p.map<MapData356::Count&&p.teamSize>=3&&p.teamSize<=10);}assert(randomMaps.size()==6);
 Economy340 economy;Frontend340 menu;menu.window=Frontend340::BattleSetup;menu.setupRow=1;StickInput pad;
 for(unsigned choice=1;choice<=7;++choice){pad.clear();menu.update(pad,false,economy,"",.033f);pad.right=true;menu.update(pad,false,economy,"",.033f);assert(menu.mapChoice==choice%7&&!menu.randomBattle);}
 pad.clear();menu.update(pad,false,economy,"",.033f);pad.left=true;menu.update(pad,false,economy,"",.033f);assert(menu.mapChoice==6);
 std::vector<uint32_t> atlas(2048*1024,0xabcdef01);size_t peakGPU=0,peakNav=0;unsigned scenarios=0;
 for(unsigned map:{0u,1u,2u,3u,4u,5u,0u}){
  MapSpace356::active=map;const auto& bounds=MapSpace356::current();
  auto shared=assetFile316(dir+"/hud26_a128.hbtx");assert(shared.find(bounds.id)==std::string::npos);
  auto image=readMap(dir+"/minimap356_a001.hbtx");assert(Minimap356::patch(image,atlas.data(),2048,1024));assert(atlas[256]==0xabcdef01&&atlas[256*2048]==0xabcdef01&&atlas.back()==0xabcdef01);
  float x=0,z=0;assert(Hud26::mapPoint(bounds.x0,bounds.z1,x,z)&&std::abs(x-Hud26::MapLeft)<.01f&&std::abs(z-Hud26::MapTop)<.01f);assert(Hud26::mapPoint(bounds.x1,bounds.z0,x,z)&&std::abs(x-Hud26::MapLeft-Hud26::MapPixels)<.01f&&std::abs(z-Hud26::MapTop-Hud26::MapPixels)<.01f);assert(!Hud26::mapPoint(bounds.x1+1,0,x,z));
  for(unsigned team:{3u,10u}){
   BattlePlan350 plan;plan.prepare(13,team,false,3560+team,map+1);assert(plan.map==map);
   RsxScene scene;assert(scene.load(dir,{},&plan.spec(0)));Trees224 trees;assert(trees.load(dir+"/trees224.htr",scene.batches));assert(scene.enablePhysics(dir));
   unsigned envBase=0;while(envBase<scene.batches.size()&&scene.batches[envBase].kind<4)++envBase;Combat24 gun;assert(gun.load(dir+"/damage24.hds",scene,envBase,scene.batches.size(),trees.instances.size()));
   auto height=[&](float x,float z,float& h){return scene.renderHeight(x,z,h);};
   // Every battle-eligible hull must have at least one valid original spawn.
   for(unsigned v=0;v<VehicleCatalog320::Count;++v)if(VehicleCatalog320::battleEligible(v)){TankPhysics23 body;body.spec=&VehicleCatalog320::get(v);if(!body.spawn(height,scene.collision)){std::cerr<<"spawn failed "<<bounds.id<<" vehicle="<<v<<"\n";assert(false);}}
   Bots25 bots;bots.configure(plan);auto spawned=bots.spawn(height,scene.collision,scene.body,true);if(spawned!=plan.count()-1){std::cerr<<"roster failed "<<bounds.id<<" team="<<team<<" spawned="<<spawned<<"\n";assert(false);}assert(bots.prepareNavigation(height,scene.collision));assert(bots.navigation.bytes()<1024*1024);peakNav=std::max(peakNav,bots.navigation.bytes());
   std::vector<const VehicleSpec320*> models;for(unsigned i=1;i<plan.count();++i)models.push_back(&plan.spec(i));assert(scene.addTankModels(dir,models));
   std::set<std::string> textures;
   size_t gpu=8*1024*1024+(9*512*512+16*256*256+24*128*128)*4+1280*720*4*3+768*432*4+Hud26::MaxQuads*(4*sizeof(TankVertex)+6*sizeof(uint16_t))+2*1024*1024;
   for(const auto& b:scene.batches){gpu+=b.vertices.size()*(sizeof(TankVertex)+(b.kind>=1&&b.kind<=3?sizeof(RVec):0))+b.indices.size()*2;if(b.kind==0)gpu+=64*64*4;else textures.insert(b.texture);}
   for(const auto& name:textures){auto bytes=readMap(dir+"/"+name);ImageData316 info;assert(ImageData316::inspect(name,bytes,info));gpu+=info.width*info.height*4;}
   assert(gpu<220*1024*1024);peakGPU=std::max(peakGPU,gpu);
   for(unsigned frame=0;frame<900;++frame){bots.step(height,scene.collision,scene.body,1.f/30,[&](const Bot25& b,RVec& p,RVec& d){return scene.tankMuzzle(b.body,b.aim,b.elevation,p,d);});bots.tickBattle(height,scene.collision,scene.body,1.f/30,0);assert(bots.navigation.lastExpanded<=96&&bots.maxVisionChecks<=8);for(const auto& b:bots.bots)if(b.spawned)assert(std::isfinite(b.body.x+b.body.y+b.body.z)&&MapSpace356::contains(b.body.x,b.body.z));}
   Loading30 loading;loading.roster=&plan;loading.begin(false);Hud26 hud;loading.compose(hud,false);assert(hud.count<Hud26::MaxQuads);++scenarios;
   std::cout<<"PASS maps356 arena="<<bounds.id<<" team="<<team<<" tiles="<<scene.terrain.data().size()<<" nav="<<bots.navigation.bytes()<<" gpu_estimate="<<gpu<<"\n"<<std::flush;
  }
 }
 MapSpace356::active=0;
 std::cout<<"PASS maps356: six arenas, selection/random, return to Murovanka, minimap offsets, 252 hulls per arena, 14 battles, bounded AI; peak_nav="<<peakNav<<" peak_gpu_estimate="<<peakGPU<<" (host, not PS3)\n";
}
