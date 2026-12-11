#pragma once
#include "Armor291.hpp"
#include <array>
#ifndef WOT_BATTLE295
#define WOT_BATTLE295 0
#endif
// Temporary module/crew impairment. Arcade values; no new vehicle asset format.
struct Modules295 {
 float track=0,engine=0,gun=0,crew=0; unsigned hits=0;
 void damage(Armor291::Result r){if(!r.damage)return;++hits;switch(r.zone){case Armor291::Side:track=4;break;case Armor291::Rear:engine=8;break;case Armor291::Front:if(hits%2)gun=7;else crew=10;break;default:crew=10;break;}}
 void tick(float dt){dt=std::clamp(dt,0.f,.1f);for(float* t:{&track,&engine,&gun,&crew})*t=std::max(0.f,*t-dt);}
 float drive()const{return track>0?0.f:engine>0?.55f:1.f;}
 float traverse()const{return track>0?0.f:1.f;}
 float aim()const{return gun>0?.65f:1.f;}
 float reload(float base)const{return base*(crew>0?1.45f:1.f)*(gun>0?1.2f:1.f);}
};
struct Aim295 {
 float spread=.012f; uint32_t rng=0x295192u;
 void tick(float speed,float turn,float aim,float dt,bool fired,bool damaged,const VehicleSpec320* spec=nullptr){float base=spec?spec->dispersion/100.f:.0025f;float target=base+.012f*std::min(1.f,std::abs(speed)/9.f)+.012f*std::min(1.f,std::abs(turn)+std::abs(aim))+(damaged?.005f:0);if(fired)spread=spec?std::max(.025f,base*4):.025f;spread=TankPhysics23::approach(spread,target,std::clamp(dt,0.f,.1f)*(target>spread?.12f:.012f));}
 float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng&65535u)/32767.5f-1.f;}
 RVec direction(RVec d){float a=random(),b=random();float len=std::sqrt(a*a+b*b);if(len>1){a/=len;b/=len;}float yaw=std::atan2(d.x,d.z)+a*spread,pitch=std::asin(std::clamp(d.y,-1.f,1.f))+b*spread;return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};}
};
struct Spot295 {
 float visibleFor=0,fireFor=0;
 void tick(float dt,bool fired){dt=std::clamp(dt,0.f,.1f);visibleFor=std::max(0.f,visibleFor-dt);fireFor=fired?5.f:std::max(0.f,fireFor-dt);}
 bool visible()const{return visibleFor>0;}
 static float range(float speed,bool firing,bool foliage){return firing?240.f:(std::abs(speed)>1.f?180.f:130.f)*(foliage?.65f:1.f);}
 static bool foliage(const CollisionWorld23& w,const TankPhysics23& b){for(int z=CollisionWorld23::cell(b.z-8);z<=CollisionWorld23::cell(b.z+8);++z)for(int x=CollisionWorld23::cell(b.x-8);x<=CollisionWorld23::cell(b.x+8);++x){auto it=w.grid.find({x,z});if(it==w.grid.end())continue;for(unsigned k:it->second)if(w.types[k]==2&&!w.destroyed[k]){auto& q=w.boxes[k];float dx=q.x-b.x,dz=q.z-b.z;if(dx*dx+dz*dz<64)return true;}}return false;}
 template<class Height> static bool detect(const CollisionWorld23& w,Height h,const TankPhysics23& observer,const TankPhysics23& target,bool firing){float dx=target.x-observer.x,dz=target.z-observer.z,d=std::sqrt(dx*dx+dz*dz);if(d<=15)return true;float distanceLimit=observer.spec?std::min(445.f,observer.spec->viewRange)*(foliage(w,target)?.4f:std::abs(target.speed)>1?.7f:.55f)+(firing?60.f:0):range(target.speed,firing,foliage(w,target));if(d>distanceLimit)return false;int steps=std::max(1,int(std::ceil(d/2.f)));for(int i=1;i<steps;i++){float t=float(i)/steps,x=observer.x+dx*t,z=observer.z+dz*t,y=observer.y+1.8f+(target.y-observer.y-.4f)*t,ground=0;if(w.point(x,y,z)>=0||(h(x,z,ground)&&ground>y))return false;}return true;}
};
