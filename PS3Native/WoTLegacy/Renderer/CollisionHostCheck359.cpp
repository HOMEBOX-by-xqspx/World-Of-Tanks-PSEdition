#include "Bots25.hpp"
#include "Tree224.hpp"
#include "Session27.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <fstream>

static bool flat(float,float,float& h){h=0;return true;}
int main(int argc,char** argv){assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();MapSpace356::active=0;
 unsigned hulls=0;
 for(unsigned v=0;v<VehicleCatalog320::Count;++v)if(VehicleCatalog320::battleEligible(v)){
  auto spec=VehicleCatalog320::get(v);spec.acceleration=.1f;
  for(unsigned type:{1u,2u})for(float direction:{-1.f,1.f}){TankPhysics23 body;body.spec=&spec;body.y=.08f;CollisionWorld23 world;world.add({0,direction*(body.hz()+.1f),-1,4,.2f,.2f,1,0});world.types[0]=type;body.step(flat,world,direction,0,1.f/30);assert(world.destroyed[0]&&std::abs(body.speed)>0);}
  ++hulls;
 }
 assert(hulls==252);
 TankPhysics23 rotating;rotating.y=.08f;CollisionWorld23 spin;spin.add({rotating.hx()+.01f,rotating.hz()-.05f,-1,4,.005f,.005f,1,0});spin.types[0]=1;for(unsigned i=0;i<20&&!spin.destroyed[0];++i)rotating.step(flat,spin,0,1,1.f/30);assert(spin.destroyed[0]);
 CollisionWorld23 fixed;fixed.add({0,2.9f,-1,5,3,1,1,0});fixed.types[0]=0;TankPhysics23 wall;wall.y=.08f;wall.step(flat,fixed,1,0,.1f);assert(!fixed.destroyed[0]&&wall.speed==0);
 CollisionWorld23 buried;buried.add({0,0,-2,-.15f,20,20,1,0});assert(!buried.blocked(0,0,.08f,0)&&Navigation351::free(buried,0,0,.08f,4.25f));
 for(unsigned map:{1u,2u,4u,5u}){MapSpace356::active=map;TankPhysics23 body;body.x=390;body.y=.08f;body.yaw=1.5707963f;CollisionWorld23 empty;for(unsigned i=0;i<150;++i)body.step(flat,empty,1,0,1.f/30);assert(body.x>410&&MapSpace356::contains(body.x,body.z,std::hypot(body.hx(),body.hz())));}
 MapSpace356::active=3;TankPhysics23 edge;edge.x=-295;edge.y=.08f;edge.yaw=-1.5707963f;CollisionWorld23 empty;for(unsigned i=0;i<200;++i)edge.step(flat,empty,1,0,1.f/30);assert(edge.x>=-300&&edge.speed==0);MapSpace356::active=0;
 auto hull=VehicleCatalog320::get(0);hull.halfX=1;hull.halfZ=4;TankPhysics23 player;player.spec=&hull;player.y=.08f;Bots25 contact;contact.vehicle=&hull;auto& neighbour=contact.bots[0];neighbour.spawned=true;neighbour.body.spec=&hull;neighbour.body.y=.08f;neighbour.body.x=2.5f;assert(contact.blocksPlayer(player.x,player.z));assert(!contact.blocksPlayer(player));neighbour.body.x=1.8f;assert(contact.blocksPlayer(player));neighbour.body.x=3;neighbour.body.yaw=1.5707963f;assert(contact.blocksPlayer(player));neighbour.body.y=6;assert(!contact.blocksPlayer(player));
 std::cout<<"PASS collision359 fixtures: 252 hulls, slow forward/reverse crushing, turning, solid walls, buried boxes, 1000m map edges, shifted Himmelsdorf bounds, oriented vehicle contacts and vertical separation\n"<<std::flush;
 auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();unsigned realFences=0,realTrees=0;
 for(unsigned map=0;map<MapData356::Count;++map){MapSpace356::active=map;RsxScene scene;assert(scene.load(dir,{},&VehicleCatalog320::get(0)));unsigned begin=0;while(begin<scene.batches.size()&&scene.batches[begin].kind<4)++begin;auto end=scene.batches.size();Trees224 trees;assert(trees.load(dir+"/trees224.htr",scene.batches));assert(scene.enablePhysics(dir));Combat24 gun;assert(gun.load(dir+"/damage24.hds",scene,begin,end,trees.instances.size()));
  bool fence=false,tree=false;unsigned callbacks=0;
  for(const auto& span:gun.spans)if(scene.collision.types[span.owner]==1&&span.variant==0){const auto& b=scene.collision.boxes[span.owner];scene.collision.crush(b.x,b.z,b.y0+.08f,0,.01f,1,1,5);assert(scene.collision.destroyed[span.owner]);gun.apply(scene,[&](const DamageSpan24& s,bool show){if(s.owner==span.owner&&!show)++callbacks;});assert(callbacks);fence=true;++realFences;break;}
  for(unsigned i=0;i<gun.treeOwners.size();++i)if(gun.treeOwners[i]>=0){unsigned owner=unsigned(gun.treeOwners[i]);const auto& b=scene.collision.boxes[owner];scene.collision.crush(b.x,b.z,b.y0+.2f,0,.01f,1,1,5);assert(scene.collision.destroyed[owner]);gun.tickFalls(scene.collision,.1f);assert(gun.treeFall(i,scene.collision)>0);for(unsigned n=0;n<25;++n)gun.tickFalls(scene.collision,.1f);assert(gun.treeFall(i,scene.collision)>=2);tree=true;++realTrees;break;}
  assert(fence&&tree);
  std::cout<<"PASS collision359 real "<<MapData356::get(map).id<<" fence_hide_callbacks="<<callbacks<<" tree_fall=2s\n"<<std::flush;
 }
 MapSpace356::active=0;std::cout<<"PASS collision359: six original maps, real fence hiding and tree fall, correct hull contacts; no map rebake or PKG\n";
}
