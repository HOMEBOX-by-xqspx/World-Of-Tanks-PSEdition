#include "Spectator360.hpp"
#include "Tree224.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <set>

static bool flat(float,float,float& h){h=0;return true;}
static void actor(Bots25& bots,unsigned i,float x,float z,bool ally){auto& b=bots.bots[i];b=Bot25{};b.spawned=true;b.ally=ally;b.hp=b.maxHP=1000;b.body.spec=&VehicleCatalog320::get(0);b.body.x=x;b.body.z=z;b.body.y=.08f;b.ai.lastX=x;b.ai.lastZ=z;}
int main(int argc,char** argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();
 MapSpace356::active=0;RsxScene scene;scene.physics=true;scene.body.y=.08f;scene.controls.enabled=true;scene.controls.yawRate=1;scene.controls.pitchRate=1;
 Bots25 bots;bots.playerHP=0;actor(bots,1,150,80,true);actor(bots,4,-170,90,false);actor(bots,18,70,-80,true);
 StickInput pad;Spectator360 view;
 for(unsigned i=0;i<30;++i)view.update(scene,bots,pad,1,0,1.f/30);
 assert(view.heading>.85f&&scene.observing&&scene.body.x==0&&scene.turret==0);
 float before=view.heading;view.update(scene,bots,pad,1,0,1.f/30);assert(view.heading-before>.032f);
 pad.r1=true;view.update(scene,bots,pad,0,0,.033f);assert(view.selected==1&&scene.cameraX()==150);
 view.update(scene,bots,pad,0,0,.033f);assert(view.selected==1);
 pad.r1=false;view.update(scene,bots,pad,0,0,.033f);pad.r1=true;view.update(scene,bots,pad,0,0,.033f);assert(view.selected==4&&scene.cameraX()==-170);
 bots.bots[4].hp=0;view.update(scene,bots,pad,0,0,.033f);assert(view.selected==18);
 bots.bots[18].hp=bots.bots[1].hp=0;view.update(scene,bots,pad,0,0,.033f);assert(view.selected==-1&&scene.cameraX()==scene.body.x);
 bots.playerHP=100;view.update(scene,bots,pad,0,0,.033f);assert(!scene.observing&&!view.active);
 view=Spectator360{};bots.playerHP=0;bots.bots[18].hp=100;pad.r1=false;pad.l1=true;view.update(scene,bots,pad,0,0,.033f);assert(view.selected==18);
 std::cout<<"PASS feedback360 spectator: sustained stick rate, live selection/hold/wrap/death, enemy observation, wreck unchanged, reset\n";

 CollisionWorld23 empty;Bots25 support;
 for(unsigned i=0;i<7;++i)actor(support,i,float(i)*30,0,false);
 actor(support,7,5,0,true);support.bots[6].hp=100;
 support.callSupport(0);unsigned responding=0;
 for(unsigned i=1;i<7;++i){responding+=support.bots[i].ai.supportUntil>0;for(const auto& m:support.bots[i].ai.memory)assert(!m.known);}
 assert(responding==3&&support.bots[7].ai.supportUntil==0&&support.bots[6].ai.supportUntil==0);
 assert(support.prepareNavigation(flat,empty));std::set<std::pair<int,int>> goals;
 for(unsigned i=1;i<=3;++i){support.thinkAI(flat,empty,i);auto& a=support.bots[i].ai;assert(a.state==TankAI351::Advance&&a.hasGoal);goals.insert({int(a.goalX),int(a.goalZ)});}
 assert(goals.size()==3);
 for(unsigned i=0;i<7;++i)support.bots[i].ai.supportUntil=0;
 support.hitBot({support.bots[0].body.x,support.bots[0].body.y+1,support.bots[0].body.z},{0,0,100},1,1,false);
 assert(support.bots[1].ai.supportUntil>support.aiClock);
 std::cout<<"PASS feedback360 support: real projectile contact alerts nearest three, distinct approach, low HP excluded, no hidden shooter coordinates\n";

 for(unsigned map=0;map<MapData356::Count;++map){MapSpace356::active=map;Bots25 patrol;
  for(unsigned i=0;i<9;++i)actor(patrol,i,-150+float(i)*35,-250,false);
  assert(patrol.prepareNavigation(flat,empty));goals.clear();float minX=1e9f,maxX=-1e9f,minZ=1e9f,maxZ=-1e9f;
  for(unsigned i=0;i<9;++i){patrol.thinkAI(flat,empty,i);auto& a=patrol.bots[i].ai;assert(a.hasGoal&&a.state==TankAI351::Patrol);goals.insert({int(a.goalX),int(a.goalZ)});minX=std::min(minX,a.goalX);maxX=std::max(maxX,a.goalX);minZ=std::min(minZ,a.goalZ);maxZ=std::max(maxZ,a.goalZ);}
  assert(goals.size()>=7&&std::hypot(maxX-minX,maxZ-minZ)>250);
 }
 std::cout<<"PASS feedback360 patrol: distinct map-sized lanes on all six arenas\n";
 auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 for(unsigned map=0;map<MapData356::Count;++map){MapSpace356::active=map;RsxScene real;assert(real.load(dir,{},&VehicleCatalog320::get(13))&&real.enablePhysics(dir));unsigned begin=0;while(begin<real.batches.size()&&real.batches[begin].kind<4)++begin;auto end=real.batches.size();Trees224 trees;assert(trees.load(dir+"/trees224.htr",real.batches));Combat24 gun;assert(gun.load(dir+"/damage24.hds",real,begin,end,trees.instances.size()));auto height=[&](float x,float z,float& y){return real.renderHeight(x,z,y);};auto spawn=real.body;float moved=0;
  for(float turn:{0.f,1.f,-1.f}){real.body=spawn;for(unsigned frame=0;frame<150;++frame)real.body.step(height,real.collision,1,turn,1.f/30);moved=std::max(moved,std::hypot(real.body.x-spawn.x,real.body.z-spawn.z));}
  if(moved<=1)std::cerr<<"spawn movement failed map="<<map<<" position="<<spawn.x<<","<<spawn.z<<"\n";
  assert(moved>1);std::cout<<"PASS feedback360 original spawn movement map="<<map<<" metres="<<moved<<"\n";
 }
 MapSpace356::active=0;
}
