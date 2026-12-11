#pragma once
#include "AssetPaths316.hpp"
#include "RsxScene.hpp"
#include <fstream>
#include <array>
#include <cstring>
#include <cmath>
struct DamageSpan24 { unsigned owner,batch,first,count,variant; };
struct Combat24 {
 std::vector<DamageSpan24> spans;std::vector<int> treeOwners;std::vector<unsigned char> applied;std::vector<float> fallAge;
 unsigned finishedShots=0;
 unsigned clipSize=1,clipSpent=0;float clipInterval=.1f;unsigned shotDamage=250,contactDamage=250;float shotPenetration=120,contactPenetration=120,shotRange=2000;bool shotHE=false,contactHE=false;
 struct Flying {RVec p{},v{};float gravity=9.81f,life=0;unsigned damage=0;float penetration=0;bool he=false,active=false;};std::array<Flying,32> flying{};
 float shotSpeed=160,shotGravity=9.8f,flightGravity=9.8f;bool active=false,previous=false;float reloadSeconds=3.f;bool repeatTrigger=false;float reload=0,life=0,flash=0,shotFlash=0;RVec p{},v{},impact{},muzzleFlash{};unsigned shots=0,impacts=0,objectHits=0;
 bool load(const std::string& path,RsxScene& scene,size_t envBase,size_t envEnd,size_t trees){
  std::ifstream f(assetFile316(path),std::ios::binary);char magic[4];if(!f.read(magic,4)||std::memcmp(magic,"HDS1",4))return false;
  auto u32=[&](){unsigned char b[4]={};f.read(reinterpret_cast<char*>(b),4);return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];};
  unsigned n=u32(),ns=u32(),nt=u32();if(!f||n!=scene.collision.boxes.size()||ns>100000||nt!=trees||nt>20000)return false;
  for(auto& type:scene.collision.types){char c=0;if(!f.get(c)||c<0||c>3)return false;type=static_cast<unsigned char>(c);}
  for(unsigned i=0;i<ns;++i){DamageSpan24 s{u32(),u32(),u32(),u32(),u32()};if(!f||s.owner>=n||!scene.collision.types[s.owner]||s.batch>=envEnd-envBase||s.variant>1)return false;s.batch+=unsigned(envBase);auto& ix=scene.batches[s.batch].indices;if(s.first>ix.size()||s.count>ix.size()-s.first||s.first%3||!s.count||s.count%3)return false;spans.push_back(s);}
  for(unsigned i=0;i<nt;++i){int id=int32_t(u32());if(!f||id<-1||(id>=0&&(unsigned(id)>=n||scene.collision.types[id]!=2)))return false;treeOwners.push_back(id);}
  applied.assign(n,0);fallAge.assign(n,0.f);return f.peek()==EOF;
 }
 bool changed(const CollisionWorld23& w)const{return applied!=w.destroyed;}
 template<class Write> void apply(const RsxScene& scene,Write write,bool initial=false){for(const auto& s:spans){bool dead=scene.collision.destroyed[s.owner]!=0;if(initial||applied[s.owner]!=dead)write(s,dead==(s.variant!=0));}applied=scene.collision.destroyed;}
 float treeFall(size_t i,const CollisionWorld23& w)const{if(i>=treeOwners.size()||treeOwners[i]<0||!w.destroyed[treeOwners[i]])return -1.f;return fallAge[treeOwners[i]];}
 void tickFalls(const CollisionWorld23& w,float dt){for(size_t i=0;i<fallAge.size();i++)if(w.destroyed[i]&&w.types[i]==2)fallAge[i]=std::min(2.f,fallAge[i]+std::max(0.f,std::min(dt,.1f)));}
 template<class Height,class Target> void stepTarget(CollisionWorld23& w,Height height,bool trigger,RVec start,RVec dir,bool muzzleValid,float dt,Target target){
#if WOT_FRONTEND340
  if(!std::isfinite(dt))return;
  dt=std::clamp(dt,0.f,.1f);float overdue=reload>0?std::min(0.f,reload-dt):0.f;reload=std::max(0.f,reload-dt);flash=std::max(0.f,flash-dt);shotFlash=std::max(0.f,shotFlash-dt);
  if(trigger&&(!previous||repeatTrigger)&&reload<=0&&muzzleValid){auto slot=std::find_if(flying.begin(),flying.end(),[](const Flying& f){return !f.active;});if(slot!=flying.end()){if(clipSpent>=clipSize)clipSpent=0;slot->p=start;slot->v={dir.x*shotSpeed,dir.y*shotSpeed,dir.z*shotSpeed};slot->gravity=shotGravity;slot->life=std::min(15.f,shotRange/std::max(1.f,shotSpeed));slot->damage=shotDamage;slot->penetration=shotPenetration;slot->he=shotHE;slot->active=true;muzzleFlash=start;shotFlash=.10f;reload=std::max(0.f,(++clipSpent>=clipSize?reloadSeconds:clipInterval)+overdue);++shots;}}
  previous=trigger;active=false;
  for(auto& f:flying){if(!f.active)continue;unsigned steps=std::max(1u,unsigned(std::ceil(dt*std::sqrt(f.v.x*f.v.x+f.v.y*f.v.y+f.v.z*f.v.z)/.25f)));float d=dt/steps;
   for(unsigned i=0;i<steps&&f.active;++i){f.v.y-=f.gravity*d;f.p.x+=f.v.x*d;f.p.y+=f.v.y*d;f.p.z+=f.v.z*d;p=f.p;v=f.v;contactDamage=f.damage;contactPenetration=f.penetration;contactHE=f.he;float ground=0;int id=w.point(p.x,p.y,p.z);if(id>=0||(height(p.x,p.z,ground)&&p.y<=ground)||target(p)){if(id>=0){++objectHits;if(w.types[id])w.destroyed[id]=1;}impact=p;flash=.35f;f.active=false;++impacts;++finishedShots;}}
   f.life-=dt;if(f.active&&f.life<=0){f.active=false;++finishedShots;}if(f.active){active=true;p=f.p;v=f.v;life=f.life;flightGravity=f.gravity;}
  }
  return;
#endif
  dt=std::max(0.f,std::min(.1f,dt));reload=std::max(0.f,reload-dt);flash=std::max(0.f,flash-dt);shotFlash=std::max(0.f,shotFlash-dt);
  if(trigger&&(!previous||repeatTrigger)&&reload<=0&&muzzleValid){p=start;v={dir.x*shotSpeed,dir.y*shotSpeed,dir.z*shotSpeed};flightGravity=shotGravity;muzzleFlash=start;reload=reloadSeconds;life=shotSpeed==160?3.f:15.f;shotFlash=.10f;active=true;++shots;}previous=trigger;
  if(!active)return;
  // Swept arcade projectile sampled every 0.10m; fixed bounded work.
  int steps=std::max(1,int(std::ceil(dt*std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z)/(shotSpeed==160?.10f:.25f))));float d=dt/steps;
  for(int i=0;i<steps;i++){v.y-=flightGravity*d;p.x+=v.x*d;p.y+=v.y*d;p.z+=v.z*d;float h=0;int id=w.point(p.x,p.y,p.z);if(id>=0||(height(p.x,p.z,h)&&p.y<=h)||target(p)){if(id>=0){++objectHits;if(w.types[id])w.destroyed[id]=1;}impact=p;flash=.35f;active=false;++impacts;break;}}
  life-=dt;if(life<=0)active=false;
 }
 template<class Height> void step(CollisionWorld23& w,Height height,bool trigger,RVec start,RVec dir,bool muzzleValid,float dt){stepTarget(w,height,trigger,start,dir,muzzleValid,dt,[](RVec){return false;});}

};
