#pragma once
#include "RsxScene.hpp"
#include <cmath>
#include <algorithm>
#include <limits>
#ifndef WOT_ARMOR291
#define WOT_ARMOR291 0
#endif
// Arcade training values, not original vehicle data. Existing oriented hitbox.
struct Armor291 {
 enum Outcome {None,Penetration,Blocked,Ricochet};
 enum Zone {Front,Side,Rear,Roof,Bottom};
 struct Result {Outcome outcome=None;Zone zone=Front;int damage=0;float incidence=0;};
 static const char* name(Outcome o){switch(o){case Penetration:return "PENETRATION";case Blocked:return "NO PENETRATION";case Ricochet:return "RICOCHET";default:return "";}}
 static Result resolve(RVec p,RVec v,const TankPhysics23& b,int damage,bool enemy,float penetration=120,bool highExplosive=false){
  float c=std::cos(b.yaw),s=std::sin(b.yaw);
  float q[3]={ (p.x-b.x)*c-(p.z-b.z)*s,p.y-b.y,(p.x-b.x)*s+(p.z-b.z)*c};
  float d[3]={v.x*c-v.z*s,v.y,v.x*s+v.z*c};
  float lo[3]={-b.hx(),-.1f,-b.hz()},hi[3]={b.hx(),b.bodyHeight(),b.hz()};
  float speed=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
  if(!std::isfinite(speed)||speed<.001f)return {Blocked,Front,0,0};
  // Recover entry face by tracing backwards from the sampled contact.
  int axis=-1;float best=std::numeric_limits<float>::infinity();
  for(int i=0;i<3;i++){if(std::abs(d[i])<.0001f)continue;float t=(q[i]-(d[i]>0?lo[i]:hi[i]))/d[i];if(t>=-1.e-5f&&t<best){best=t;axis=i;}}
  if(axis<0)return {Blocked,Front,0,0};
  Zone z=axis==0?Side:axis==1?(d[1]<0?Roof:Bottom):(d[2]<0?Front:Rear);
  float incidence=std::clamp(std::abs(d[axis])/speed,0.f,1.f);
  if(WOT_TEAMS350&&b.spec){
   // Explicit offline arcade balance. Original catalog armor/shells stay intact.
   float thickness=std::max(1.f,b.spec->armor[z==Front?0:z==Side?1:z==Rear?2:3]);
   const float zoneScale=z==Front?.90f:z==Side?.75f:z==Rear?.65f:.50f;
   float resistance=thickness*zoneScale;
   // A reachable rear weak zone prevents stock light tanks facing an invulnerable opponent.
   if(z==Rear)resistance=std::min(resistance,std::max(10.f,b.spec->tier*5.f));
   float effectivePen=std::max(0.f,penetration)*1.30f*std::sqrt(incidence);
   if(highExplosive&&effectivePen<resistance){int splash=damage>0?std::max(1,int(damage*.35f*std::clamp(effectivePen/resistance,.25f,1.f))):0;return {Blocked,z,splash,incidence};}
   if(!highExplosive&&incidence<.20f)return {Ricochet,z,0,incidence};
   if(effectivePen<resistance)return {Blocked,z,0,incidence};
   return {Penetration,z,damage,incidence};
  }
  // Forgiving training tuning: straight front shots always penetrate; side/rear easier.
  const float resistance[]={.56f,.36f,.27f,.32f,.32f};
  float power=enemy?.90f:penetration/120.f;
  if(!highExplosive&&incidence<.30f)return {Ricochet,z,0,incidence};
  if(b.spec){float thickness=b.spec->armor[z==Front?0:z==Side?1:z==Rear?2:3];if(thickness>penetration*incidence)return {Blocked,z,0,incidence};}
  else if(resistance[z]>power*incidence)return {Blocked,z,0,incidence};
  return {Penetration,z,damage,incidence};
 }
 struct Stats {unsigned contacts=0,penetrations=0,blocked=0,ricochets=0;Result last{};float timer=0;
  void add(Result r){++contacts;last=r;timer=2.2f;if(r.outcome==Penetration)++penetrations;else if(r.outcome==Ricochet)++ricochets;else ++blocked;}
  void tick(float dt){timer=std::max(0.f,timer-std::clamp(dt,0.f,.1f));}
 };
};
