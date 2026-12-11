#pragma once
#include "AssetPaths316.hpp"
#include "VehicleSpec320.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <vector>
#include <string>
#ifndef WOT_BLOCK316
#define WOT_BLOCK316 0
#endif
#if WOT_BLOCK316
#include "BattleData316.hpp"
#endif
struct CollisionBox23 {float x,z,y0,y1,hx,hz,ax,az;};
struct CollisionWorld23 {
 std::vector<CollisionBox23> boxes;
 std::vector<unsigned char> types, destroyed;
 std::map<std::pair<int,int>,std::vector<unsigned>> grid;
 static int cell(float x){return int(std::floor(x/16.f));}
 void add(CollisionBox23 b){unsigned id=boxes.size();boxes.push_back(b);types.push_back(0);destroyed.push_back(0);float ex=std::abs(b.ax)*b.hx+std::abs(b.az)*b.hz,ez=std::abs(b.az)*b.hx+std::abs(b.ax)*b.hz;for(int z=cell(b.z-ez);z<=cell(b.z+ez);++z)for(int x=cell(b.x-ex);x<=cell(b.x+ex);++x)grid[{x,z}].push_back(id);}
 bool load(const std::string& path){std::ifstream f(assetFile316(path),std::ios::binary);char m[4];if(!f.read(m,4)||std::memcmp(m,"HCL1",4))return false;
 auto u32=[&](){unsigned char b[4]={};f.read(reinterpret_cast<char*>(b),4);return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|uint32_t(b[3]);};
 unsigned n=u32();if(!f||n>20000)return false;CollisionWorld23 temp;
 for(unsigned i=0;i<n;i++){float a[8];for(float& v:a){auto q=u32();std::memcpy(&v,&q,4);if(!std::isfinite(v))return false;}if(!f||std::abs(a[0])>2000||std::abs(a[1])>2000||a[2]>a[3]||a[4]<=0||a[5]<=0||a[4]>100||a[5]>100||std::abs(a[6]*a[6]+a[7]*a[7]-1)>.01f)return false;temp.add({a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]});}
 if(f.peek()!=EOF)return false;
 *this=std::move(temp);return true;}
 static bool overlap(const CollisionBox23& b,float x,float z,float y,float yaw,float hx=1.65f,float hz=3.f,float height=2.35f){if(y+height<b.y0||y-(WOT_BLOCK316?.08f:.35f)>b.y1)return false;float c=std::cos(yaw),s=std::sin(yaw),dx=b.x-x,dz=b.z-z;const float ax[4]={c,s,b.ax,-b.az},az[4]={-s,c,b.az,b.ax};for(int i=0;i<4;i++){float u=ax[i],v=az[i];float d=std::abs(dx*u+dz*v);float r=hx*std::abs(c*u-s*v)+hz*std::abs(s*u+c*v)+b.hx*std::abs(b.ax*u+b.az*v)+b.hz*std::abs(-b.az*u+b.ax*v);if(d>=r)return false;}return true;}
 bool blocked(float x,float z,float y,float yaw,float hx=1.65f,float hz=3.f,float height=2.35f)const{float radius=std::hypot(hx,hz);for(int j=cell(z-radius);j<=cell(z+radius);++j)for(int i=cell(x-radius);i<=cell(x+radius);++i){auto it=grid.find({i,j});if(it==grid.end())continue;for(unsigned k:it->second)if((!destroyed[k]||types[k]==3)&&overlap(boxes[k],x,z,y,yaw,hx,hz,height))return true;}return false;}
 void crush(float x,float z,float y,float yaw,float speed,float hx=1.65f,float hz=3.f,float height=2.35f){float radius=std::hypot(hx,hz)+.2f;if(std::abs(speed)<(WOT_BLOCK316?.0001f:1.0f))return;for(int j=cell(z-radius);j<=cell(z+radius);++j)for(int i=cell(x-radius);i<=cell(x+radius);++i){auto it=grid.find({i,j});if(it==grid.end())continue;for(unsigned k:it->second)if(!destroyed[k]&&(types[k]==1||types[k]==2)&&overlap(boxes[k],x,z,y,yaw,hx,hz,height))destroyed[k]=1;}}
 int point(float x,float y,float z)const{auto it=grid.find({cell(x),cell(z)});if(it==grid.end())return -1;for(unsigned k:it->second){if(destroyed[k]&&types[k]!=3)continue;const auto& b=boxes[k];float dx=x-b.x,dz=z-b.z;if(y>=b.y0&&y<=b.y1&&std::abs(dx*b.ax+dz*b.az)<=b.hx&&std::abs(-dx*b.az+dz*b.ax)<=b.hz)return int(k);}return -1;}
 float cameraFraction(float x,float y,float z,float ex,float ey,float ez)const{
  float closest=1,dx=ex-x,dy=ey-y,dz=ez-z;
  // Query only grid cells crossed by this nine-metre camera segment.
  for(int iz=cell(std::min(z,ez)-.3f);iz<=cell(std::max(z,ez)+.3f);++iz)for(int ix=cell(std::min(x,ex)-.3f);ix<=cell(std::max(x,ex)+.3f);++ix){
   auto it=grid.find({ix,iz});if(it==grid.end())continue;
   for(unsigned id:it->second){if(types[id]==1||types[id]==2||(destroyed[id]&&types[id]!=3))continue;const auto& b=boxes[id];float px=x-b.x,pz=z-b.z;
    const float origin[]={px*b.ax+pz*b.az,y,-px*b.az+pz*b.ax},delta[]={dx*b.ax+dz*b.az,dy,-dx*b.az+dz*b.ax};
    const float low[]={-b.hx-.3f,b.y0-.3f,-b.hz-.3f},high[]={b.hx+.3f,b.y1+.3f,b.hz+.3f};float enter=0,leave=1;bool hit=true;
    for(unsigned a=0;a<3;++a){if(std::abs(delta[a])<1e-6f){if(origin[a]<low[a]||origin[a]>high[a]){hit=false;break;}}else{float p=(low[a]-origin[a])/delta[a],q=(high[a]-origin[a])/delta[a];if(p>q)std::swap(p,q);enter=std::max(enter,p);leave=std::min(leave,q);if(enter>leave){hit=false;break;}}}
    if(hit&&leave>0)closest=std::min(closest,std::max(0.f,enter-.04f));
   }
  }
  return closest;
 }
};
struct TankPhysics23 {
 const VehicleSpec320* spec=nullptr;
 float hx()const{return spec?spec->halfX:1.65f;}float hz()const{return spec?spec->halfZ:3.f;}float bodyHeight()const{return spec?spec->height:2.8f;}
 bool blocked(const CollisionWorld23& w,float px,float pz,float py,float a)const{return (WOT_BLOCK316&&!MapSpace356::contains(px,pz,std::hypot(hx(),hz())))||w.blocked(px,pz,py,a,hx(),hz(),bodyHeight());}

 float x=0,z=0,y=0,yaw=0,speed=0,tilt=0,roll=0;unsigned hits=0;
 // Presentation suspension is separate from terrain contact/collision pose.
 float swingPitch=0,swingRoll=0,pitchVelocity=0,rollVelocity=0,recoil=0;
 float leftTrack=0,rightTrack=0,motionAge=0;
 void shotImpulse(float aim){
#if WOT_BLOCK316
  pitchVelocity-=BattleData316::Impulse*std::cos(aim);rollVelocity+=BattleData316::Impulse*std::sin(aim);recoil=.32f;
#else
  (void)aim;
#endif
 }
 void motion(float dt,float acceleration,float yawRate){
#if WOT_BLOCK316
  if(!std::isfinite(dt)||dt<=0)return;
  dt=std::min(dt,.1f);int steps=std::max(1,int(std::ceil(dt*120)));float d=dt/steps;
  for(int i=0;i<steps;++i){
   pitchVelocity+=(-BattleData316::Spring*swingPitch-BattleData316::Damping*pitchVelocity-.35f*acceleration)*d;
   rollVelocity+=(-BattleData316::Spring*swingRoll-BattleData316::Damping*rollVelocity+.32f*speed*yawRate)*d;
   swingPitch=std::clamp(swingPitch+pitchVelocity*d,-.12f,.12f);swingRoll=std::clamp(swingRoll+rollVelocity*d,-.10f,.10f);
   recoil=std::max(0.f,recoil-d*.9f);
  }
  motionAge=std::fmod(motionAge+dt,120.f);
#else
  (void)dt;(void)acceleration;(void)yawRate;
#endif
 }
 static float approach(float a,float b,float d){return a<b?std::min(a+d,b):std::max(a-d,b);}
 template<class Height> bool pose(Height height,float px,float pz,float a,float& h,float& p,float& r)const{
  float c=std::cos(a),s=std::sin(a),v[4],center;
  if(!height(px,pz,center))return false;
  for(int i=0;i<4;i++){float dx=((i&1)?1.f:-1.f)*(spec?hx()*.9f:1.45f),dz=((i&2)?1.f:-1.f)*(spec?hz()*.9f:2.7f);if(!height(px+c*dx+s*dz,pz-s*dx+c*dz,v[i]))return false;}
  float forward=(v[2]+v[3]-v[0]-v[1])/(spec?hz()*3.6f:10.8f),right=(v[1]+v[3]-v[0]-v[2])/(spec?hx()*3.6f:5.8f);
  p=std::max(-.48f,std::min(.48f,-std::atan(forward)));r=std::max(-.4f,std::min(.4f,std::atan(right)));
  h=std::max(center,(v[0]+v[1]+v[2]+v[3])*.25f)+.08f;return true;
 }
 template<class Height> bool spawn(Height height,const CollisionWorld23& w){
#if WOT_BLOCK316
  const auto* points=MapSpace356::team1();for(unsigned i=0;i<MapSpace356::points();++i){auto p=points[(i+MapSpace356::points()/2)%MapSpace356::points()];float h,t,r;if(pose(height,p.x,p.z,p.yaw,h,t,r)&&std::abs(t)<.3f&&std::abs(r)<.3f&&!blocked(w,p.x,p.z,h,p.yaw)){auto selected=spec;*this=TankPhysics23{};spec=selected;x=p.x;z=p.z;y=h;yaw=p.yaw;tilt=t;roll=r;return true;}}return false;
#else
 for(int ring=0;ring<=20;ring++)for(int j=-ring;j<=ring;j++)for(int i=-ring;i<=ring;i++){if(std::max(std::abs(i),std::abs(j))!=ring)continue;float px=i*4.f,pz=j*4.f,h,p,r;if(pose(height,px,pz,0,h,p,r)&&!w.blocked(px,pz,h,0)){x=px;z=pz;y=h;tilt=p;roll=r;return true;}}
 return false;
#endif
 }
 template<class Height> void step(Height height,CollisionWorld23& w,float move,float turn,float dt){
  if(WOT_BLOCK316&&!std::isfinite(dt))return;
  dt=std::max(0.f,std::min(.1f,dt));if(dt<=0)return;int n=std::max(1,int(std::ceil(dt*60)));float d=dt/n;move=std::max(-1.f,std::min(1.f,move));turn=std::max(-1.f,std::min(1.f,turn));
  for(int j=0;j<n;j++){
   float beforeSpeed=speed,beforeYaw=yaw;
   float target=move*(move>=0?9.f:3.5f);float accel=(move==0||speed*target<0)?5.f:(spec?spec->acceleration:2.8f);
#if WOT_BLOCK316
   float forward=spec?spec->forward:BattleData316::Forward,reverse=spec?spec->reverse:BattleData316::Reverse;
   target=move*(move>=0?forward:reverse);
   // Grade consumes available drive force; braking keeps its static hold on slopes.
   if(move!=0)target=std::clamp(target+9.81f*std::sin(tilt)*.35f,-reverse,forward);
#endif
   speed=approach(speed,target,accel*d);
   float traverse=1.f;
#if WOT_BLOCK316
   traverse=spec?spec->traverse:BattleData316::Traverse;
#endif
   float a=std::remainder(yaw+turn*d*traverse*(1.f-.045f*std::abs(speed)),6.2831853f),h,p,r;
   bool turnValid=pose(height,x,z,a,h,p,r);
   if(WOT_BLOCK316&&turnValid&&turn!=0)w.crush(x,z,h,a,std::abs(speed)+std::abs(turn)*traverse*std::max(hx(),hz()),hx(),hz(),bodyHeight());
   if(!turnValid||blocked(w,x,z,h,a)){a=yaw;if(turn)++hits;}
   float nx=x+std::sin(a)*speed*d,nz=z+std::cos(a)*speed*d,dist=std::abs(speed*d);
   bool valid=pose(height,nx,nz,a,h,p,r);
   if(WOT_BLOCK316&&!MapSpace356::contains(nx,nz,std::hypot(hx(),hz())))valid=false;
   float climb=.52f;
#if WOT_BLOCK316
   climb=std::tan(spec?spec->climb:BattleData316::MaxClimb);
#endif
   if(valid&&dist>1e-5f&&(h-y)>dist*climb+.035f)valid=false;
   if(valid)w.crush(nx,nz,h,a,speed,hx(),hz(),bodyHeight());
   if(!valid||blocked(w,nx,nz,h,a)){if(dist>1e-5f)++hits;speed=0;nx=x;nz=z;if(!pose(height,nx,nz,a,h,p,r))continue;}
   x=nx;z=nz;y=h;yaw=a;tilt=approach(tilt,p,2.8f*d);roll=approach(roll,r,2.8f*d);
#if WOT_BLOCK316
   float rotation=std::remainder(yaw-beforeYaw,6.2831853f)/d;
   leftTrack=std::remainder(leftTrack+(speed+rotation*(spec?hx()*.9f:1.45f))*d*(spec?spec->trackScale:BattleData316::TrackScale),1.f);
   rightTrack=std::remainder(rightTrack+(speed-rotation*(spec?hx()*.9f:1.45f))*d*(spec?spec->trackScale:BattleData316::TrackScale),1.f);
   motion(d,std::clamp((speed-beforeSpeed)/d,-12.f,12.f),rotation);
#else
   (void)beforeSpeed;(void)beforeYaw;
#endif
  }
 }
};
