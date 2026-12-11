#pragma once
#include "Bots25.hpp"
#include "Hud26.hpp"
#include <array>
#include <algorithm>
#include <cmath>

// Bounded camera-facing effects projected into the already-resident HUD atlas/buffer.
// This avoids extra RSX allocations during the synchronous battle-scene transition.
struct Effects295 {
 static constexpr unsigned Max=WOT_BLOCK316?64:32;
 struct Sprite {RVec p;float size;unsigned type;};
 std::array<Sprite,Max> sprites{};
 std::array<TankVertex,Max*4> vertices{};
 unsigned count=0;
 void add(RVec p,float size,unsigned type){if(count<Max&&size>0)sprites[count++]={p,size,type};}
 void wreck(const TankPhysics23& b,float age){
  if(age<.65f)add({b.x,b.y+1.5f,b.z},2.f+age*5,2);
  for(unsigned i=0;i<3;++i){float t=std::fmod(age*.45f+i/3.f,1.f);add({b.x+std::sin(t*4+i)*.7f,b.y+2.0f+t*5.f,b.z+t*.9f},1.0f+t*1.5f,0);}
  add({b.x,b.y+1.65f,b.z},.85f+.18f*std::sin(age*12.f),1);
 }
 void shot(const Combat24& gun){if(gun.flash>0)add(gun.impact,.4f+(1.f-gun.flash/.35f)*1.6f,2);if(gun.shotFlash>0)add(gun.muzzleFlash,.75f,1);}
 // One muzzle emitter per tank, fixed storage and lifetime; updated only in simulation.
 struct MuzzleSmoke {RVec p{};float age=2;unsigned shots=0;};
 std::array<MuzzleSmoke,Bots25::Count+1> smoke{};
 void tick(const Combat24& player,const Bots25& bots,float dt){
  if(!std::isfinite(dt)||dt<=0)return;
  dt=std::min(dt,.1f);
  for(unsigned i=0;i<Bots25::Count+1;++i){const auto& gun=i?bots.bots[i-1].gun:player;auto& e=smoke[i];e.age=std::min(2.f,e.age+dt);if(gun.shots!=e.shots){e.shots=gun.shots;e.p=gun.muzzleFlash;e.age=0;}}
 }
 void exhaust(const TankPhysics23& b,bool damaged){
  if(std::abs(b.speed)<.2f&&!damaged)return;
  for(unsigned i=0;i<2;++i){float t=std::fmod(b.motionAge*.8f+i*.5f,1.f),offset=i?.7f:-.7f;
   add({b.x-std::sin(b.yaw)*(2.7f+t)+std::cos(b.yaw)*offset,b.y+1.f+t*.8f,b.z-std::cos(b.yaw)*(2.7f+t)-std::sin(b.yaw)*offset},.15f+t*(damaged?.65f:.3f),0);
  }
 }
 void gather316(const RsxScene& scene,const Bots25& bots,const Combat24& gun){
  count=0;shot(gun);
  for(unsigned i=0;i<Bots25::Count+1;++i){if(i&&(!bots.bots[i-1].spawned||(bots.bots[i-1].hp>0&&!bots.bots[i-1].ally&&!bots.bots[i-1].spot.visible())))continue;const auto& e=smoke[i];if(e.age>=1.25f)continue;for(unsigned k=0;k<3;++k){float t=e.age+k*.12f;add({e.p.x+t*.35f,e.p.y+t*.9f,e.p.z+t*.15f},(.13f+t*.4f)*std::max(0.f,1-e.age/1.25f),0);}}
  auto burning=[&](const TankPhysics23& b,float age){
   if(age<.65f)add({b.x,b.y+1.5f,b.z},1.2f+age*3.f,2);
   for(unsigned i=0;i<6;++i){float t=std::fmod(age*.32f+i/6.f,1.f);add({b.x+std::sin(t*4+i)*.5f+t*1.5f,b.y+2.f+t*7.f,b.z+t},.5f+t*1.6f,0);}
   for(unsigned i=0;i<3;++i){float t=std::fmod(age*1.3f+i/3.f,1.f);add({b.x+std::sin(i*2.f)*.55f,b.y+1.4f+t*1.25f,b.z+std::cos(i*2.f)*.6f},(.45f+.2f*std::sin(age*11+i))*(1-t*.65f),1);}
  };
  if(bots.playerHP<=0)burning(scene.body,bots.playerWreckAge);else exhaust(scene.body,bots.playerModules.engine>0);
  for(const auto& b:bots.bots){if(!b.spawned)continue;if(b.hp<=0){shot(b.gun);burning(b.body,b.wreckAge);}else if(b.ally||b.spot.visible()){shot(b.gun);exhaust(b.body,b.modules.engine>0);}}
 }
 unsigned appendWorld(Hud26& hud,const RsxScene& scene,const Bots25& bots,const Combat24& gun,const RMat& world){
  gather316(scene,bots,gun);
  auto depth=[&](RVec p){return world.m[12]*p.x+world.m[13]*p.y+world.m[14]*p.z+world.m[15];};
  std::sort(sprites.begin(),sprites.begin()+count,[&](const Sprite& a,const Sprite& b){return depth(a.p)>depth(b.p);});
  auto normal=[](RVec p){float n=std::max(.001f,std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z));return RVec{p.x/n,p.y/n,p.z/n};};
  RVec right=normal({world.m[0],world.m[1],world.m[2]}),up=normal({world.m[4],world.m[5],world.m[6]});unsigned added=0;
  const float atlas=WOT_BLOCK316?1024.f:512.f,atlasWidth=WOT_BLOCK316?2048.f:512.f;
  for(unsigned i=0;i<count&&hud.count+added<Hud26::MaxQuads;++i){auto q=sprites[i];float d=depth(q.p);if(d<.3f||d>250.f)continue;
   float u0=(q.type*64+.5f)/atlasWidth,u1=(q.type*64+63.5f)/atlasWidth,v0=448.5f/atlas,v1=511.5f/atlas;
   const float u[]={u0,u1,u1,u0},v[]={v0,v0,v1,v1};
   for(unsigned j=0;j<4;++j){float x=(j==0||j==3)?-q.size:q.size,y=j<2?q.size:-q.size;vertices[added*4+j]={q.p.x+right.x*x+up.x*y,q.p.y+right.y*x+up.y*y,q.p.z+right.z*x+up.z*y,u[j],v[j]};}++added;
  }
  if(added){std::move_backward(hud.v.begin(),hud.v.begin()+hud.count*4,hud.v.begin()+(hud.count+added)*4);std::copy_n(vertices.begin(),added*4,hud.v.begin());hud.count+=added;}return added;
 }
 void appendBehind(Hud26& hud,const RsxScene& scene,const Bots25& bots,const Combat24& gun,const RMat& world){
  count=0;shot(gun);if(bots.playerHP<=0)wreck(scene.body,bots.playerWreckAge);for(const auto& b:bots.bots){if(!b.spawned)continue;shot(b.gun);if(b.hp<=0)wreck(b.body,b.wreckAge);}
  auto depth=[&](RVec p){return world.m[12]*p.x+world.m[13]*p.y+world.m[14]*p.z+world.m[15];};
  std::sort(sprites.begin(),sprites.begin()+count,[&](const Sprite& a,const Sprite& b){return depth(a.p)>depth(b.p);});
  const float heading=scene.yaw+scene.turret;
  const RVec right{std::cos(heading),0,-std::sin(heading)},up{0,1,0};
  unsigned added=0;
  for(unsigned i=0;i<count&&hud.count+added<Hud26::MaxQuads;++i){
   const auto& q=sprites[i];const float u0=(q.type*64+.5f)/512.f,u1=(q.type*64+63.5f)/512.f,v0=448.5f/512.f,v1=511.5f/512.f;
   bool visible=true;float sx[4],sy[4];
   for(unsigned j=0;j<4;++j){float a=(j==0||j==3)?-q.size:q.size,b=j<2?q.size:-q.size;RVec p{q.p.x+right.x*a+up.x*b,q.p.y+right.y*a+up.y*b,q.p.z+right.z*a+up.z*b};if(!Hud26::project(world,p,sx[j],sy[j])){visible=false;break;}}
   if(!visible)continue;
   const float uu[4]={u0,u1,u1,u0},vv[4]={v0,v0,v1,v1};
   for(unsigned j=0;j<4;++j)vertices[added*4+j]={sx[j]/640.f-1.f,1.f-sy[j]/360.f,0,uu[j]*(WOT_BLOCK316?.25f:1.f),vv[j]*(WOT_BLOCK316?.5f:1.f)};
   ++added;
  }
  if(!added)return;
  std::move_backward(hud.v.begin(),hud.v.begin()+hud.count*4,hud.v.begin()+(hud.count+added)*4);
  std::copy_n(vertices.begin(),added*4,hud.v.begin());hud.count+=added;
 }
};
