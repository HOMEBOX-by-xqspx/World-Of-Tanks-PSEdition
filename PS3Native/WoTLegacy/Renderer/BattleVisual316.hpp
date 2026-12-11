#pragma once
#include "Bots25.hpp"
#include <limits>

// Four bounded cosmetic rigid bodies reuse the existing turret and gun meshes/materials.
// Wreck hit/collision geometry remains owned by Bots25, independent of debris.
struct TurretDebris316 {
 bool active=false,sleeping=false;const VehicleSpec320* tankSpec=nullptr;
 RMat orientation{},gunRelative{};
 RVec center{},half{},position{},velocity{};
 std::array<RVec,26> contacts{};unsigned contactCount=0;
 float age=0,spinYaw=0,spinRoll=0,yawRate=1.7f,rollRate=2.8f;
 static RMat multiply(const RMat& a,const RMat& b){RMat c{};for(int i=0;i<4;++i)for(int j=0;j<4;++j)for(int k=0;k<4;++k)c.m[i*4+j]+=a.m[i*4+k]*b.m[k*4+j];return c;}
 RMat matrix()const{
  float c=std::cos(spinYaw),s=std::sin(spinYaw),cr=std::cos(spinRoll),sr=std::sin(spinRoll);
  RMat yaw{{c,0,s,0,0,1,0,0,-s,0,c,0,0,0,0,1}},roll{{cr,-sr,0,0,sr,cr,0,0,0,0,1,0,0,0,0,1}};
  auto m=multiply(multiply(yaw,roll),orientation);
  m.m[3]=position.x-m.m[0]*center.x-m.m[1]*center.y-m.m[2]*center.z;
  m.m[7]=position.y-m.m[4]*center.x-m.m[5]*center.y-m.m[6]*center.z;
  m.m[11]=position.z-m.m[8]*center.x-m.m[9]*center.y-m.m[10]*center.z;
  return m;
 }
 RMat model(unsigned kind)const{return kind==3?multiply(matrix(),gunRelative):matrix();}
 void begin(const RsxScene& scene,const TankPhysics23& body,float aim,float elevation){
  if(active)return;
  tankSpec=body.spec;
  const RBatch* turret=nullptr;const RBatch* gun=nullptr;for(const auto& b:scene.batches){if(b.tankSpec!=tankSpec)continue;if(b.kind==2&&!b.vertices.empty()&&!turret)turret=&b;if(b.kind==3&&!b.vertices.empty()&&!gun)gun=&b;}
  if(!turret||!gun)return;
  orientation=scene.tankModel(*turret,body,aim,elevation);
  RMat inverse{{orientation.m[0],orientation.m[4],orientation.m[8],0,orientation.m[1],orientation.m[5],orientation.m[9],0,orientation.m[2],orientation.m[6],orientation.m[10],0,0,0,0,1}};
  for(unsigned r=0;r<3;++r)inverse.m[r*4+3]=-(inverse.m[r*4]*orientation.m[3]+inverse.m[r*4+1]*orientation.m[7]+inverse.m[r*4+2]*orientation.m[11]);
  gunRelative=multiply(inverse,scene.tankModel(*gun,body,aim,elevation));
  float bound=std::numeric_limits<float>::max();RVec lo{bound,bound,bound},hi{-bound,-bound,-bound};
  std::array<RVec,26> directions{};std::array<float,26> extreme;extreme.fill(-bound);unsigned count=0;
  for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z)if(x||y||z)directions[count++]={float(x),float(y),float(z)};
  contactCount=count;

  for(const auto& b:scene.batches)if(b.tankSpec==tankSpec&&(b.kind==2||b.kind==3))for(const auto& v:b.vertices){RVec q{v.x,v.y,v.z};if(b.kind==3)q={gunRelative.m[0]*v.x+gunRelative.m[1]*v.y+gunRelative.m[2]*v.z+gunRelative.m[3],gunRelative.m[4]*v.x+gunRelative.m[5]*v.y+gunRelative.m[6]*v.z+gunRelative.m[7],gunRelative.m[8]*v.x+gunRelative.m[9]*v.y+gunRelative.m[10]*v.z+gunRelative.m[11]};
   for(unsigned i=0;i<count;++i){const auto& d=directions[i];float dot=q.x*d.x+q.y*d.y+q.z*d.z;if(dot>extreme[i]){extreme[i]=dot;contacts[i]=q;}}
   lo.x=std::min(lo.x,q.x);lo.y=std::min(lo.y,q.y);lo.z=std::min(lo.z,q.z);hi.x=std::max(hi.x,q.x);hi.y=std::max(hi.y,q.y);hi.z=std::max(hi.z,q.z);
  }
  center={(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f};half={(hi.x-lo.x)*.5f,(hi.y-lo.y)*.5f,(hi.z-lo.z)*.5f};
  position={orientation.m[0]*center.x+orientation.m[1]*center.y+orientation.m[2]*center.z+orientation.m[3],orientation.m[4]*center.x+orientation.m[5]*center.y+orientation.m[6]*center.z+orientation.m[7],orientation.m[8]*center.x+orientation.m[9]*center.y+orientation.m[10]*center.z+orientation.m[11]};
  orientation.m[3]=orientation.m[7]=orientation.m[11]=0;
  velocity={std::sin(body.yaw+aim)*3.f,6.f,std::cos(body.yaw+aim)*3.f};active=true;
 }
 // Exact final support uses actual vertices, never empty bounding-box corners.
 void settle(const RsxScene& scene){
  float correction=-std::numeric_limits<float>::max();bool groundFound=false;
  for(const auto& b:scene.batches)if(b.tankSpec==tankSpec&&(b.kind==2||b.kind==3)){auto m=model(unsigned(b.kind));for(const auto& v:b.vertices){float x=m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z+m.m[3],y=m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z+m.m[7],z=m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z+m.m[11],ground=0;if(scene.renderHeight(x,z,ground)){correction=std::max(correction,ground+.03f-y);groundFound=true;}}}
  if(groundFound){position.y+=correction;velocity={};yawRate=rollRate=0;}else sleeping=false;
 }
 void step(const RsxScene& scene,float dt){
  if(!active||sleeping||!std::isfinite(dt)||dt<=0)return;
  dt=std::min(dt,.1f);unsigned steps=unsigned(std::ceil(dt*120));float d=dt/steps;
  for(unsigned i=0;i<steps;++i){
   age+=d;RVec old=position;velocity.y-=9.81f*d;position.x+=velocity.x*d;position.y+=velocity.y*d;position.z+=velocity.z*d;spinYaw+=yawRate*d;spinRoll+=rollRate*d;
   if(scene.collision.point(position.x,position.y,position.z)>=0){position.x=old.x;position.z=old.z;velocity.x*=-.18f;velocity.z*=-.18f;}
   auto m=matrix();float penetration=0;
   bool supported=false;
   for(unsigned k=0;k<contactCount;++k){RVec local=contacts[k];
    float x=m.m[0]*local.x+m.m[1]*local.y+m.m[2]*local.z+m.m[3],y=m.m[4]*local.x+m.m[5]*local.y+m.m[6]*local.z+m.m[7],z=m.m[8]*local.x+m.m[9]*local.y+m.m[10]*local.z+m.m[11],ground=0;
    if(scene.renderHeight(x,z,ground)){float correction=ground+.03f-y;penetration=std::max(penetration,correction);supported|=correction>=-.005f;}
   }
   if(penetration>0){position.y+=penetration;if(velocity.y<0)velocity.y=std::abs(velocity.y)>.7f?-velocity.y*.2f:0;velocity.x*=.92f;velocity.z*=.92f;yawRate*=.85f;rollRate*=.85f;if(age>1.5f&&std::abs(velocity.y)+std::abs(velocity.x)+std::abs(velocity.z)<.15f)sleeping=true;}
   // Always finish at a terrain-corrected pose before sleeping.
   if(age>8.f&&supported&&std::abs(velocity.y)<.1f)sleeping=true;
   if(sleeping){settle(scene);break;}
  }
 }
};

struct BattleVisual316 {
 TurretDebris316 player;
 std::array<TurretDebris316,Bots25::Count> opponents{};
 void update(RsxScene& scene,Bots25& bots,float dt){
  if(bots.playerHP<=0){player.begin(scene,scene.body,scene.turret,scene.pitch);scene.body.speed=0;}player.step(scene,dt);
  for(unsigned i=0;i<Bots25::Count;++i){auto& b=bots.bots[i];if(!b.spawned)continue;if(b.hp<=0){opponents[i].begin(scene,b.body,b.aim,b.elevation);b.body.speed=0;}opponents[i].step(scene,dt);}
 }
};
