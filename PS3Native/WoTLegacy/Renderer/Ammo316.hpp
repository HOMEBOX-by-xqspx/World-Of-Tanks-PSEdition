#pragma once
#include "AssetPaths316.hpp"
#include "VehicleSpec320.hpp"
#include "StickInput.hpp"
#include <array>
#include <fstream>
#include <cstring>
#include <cmath>
struct Ammo316 {
 struct Shell {unsigned damage;float penetration,speed;float gravity=9.81f;unsigned kind=0;float range=2000;};
 std::array<Shell,3> shells{{{160,120,792},{160,161,990,9.81f,1},{280,43,792,9.81f,2}}};
 std::array<unsigned,3> initial{{54,0,14}},count{{54,0,14}};
 unsigned selected=0,inFlight=0,capacity=68;bool previousLeft=false,previousUp=false,previousRight=false;
 void configure(const VehicleSpec320& v){capacity=0;for(unsigned i=0;i<3;++i){auto a=v.ammo[i];initial[i]=a.count;capacity+=a.count;shells[i]={a.damage,a.pen,a.speed,a.gravity,a.kind,a.range};}refill();}
 bool load(const std::string& path){
  std::ifstream f(assetFile316(path),std::ios::binary);unsigned char b[60];if(!f.read((char*)b,60)||std::memcmp(b,"HBS1",4)||f.peek()!=EOF)return false;
  auto u=[&](unsigned off){return uint32_t(b[off])<<24|uint32_t(b[off+1])<<16|uint32_t(b[off+2])<<8|uint32_t(b[off+3]);};
  if(u(8)!=3||u(4)<1||u(4)>200)return false;Ammo316 a;a.capacity=u(4);unsigned total=0;
  for(unsigned i=0;i<3;++i){unsigned off=12+16*i;a.initial[i]=u(off);a.shells[i].damage=u(off+4);auto p=u(off+8),s=u(off+12);std::memcpy(&a.shells[i].penetration,&p,4);std::memcpy(&a.shells[i].speed,&s,4);total+=a.initial[i];if(a.initial[i]>a.capacity||a.shells[i].damage<1||a.shells[i].damage>2000||!std::isfinite(a.shells[i].penetration)||a.shells[i].penetration<=0||a.shells[i].penetration>1000||!std::isfinite(a.shells[i].speed)||a.shells[i].speed<=0||a.shells[i].speed>3000)return false;}
  if(total!=a.capacity)return false;a.refill();*this=a;return true;
 }
 void refill(){count=initial;selected=0;while(selected<2&&!count[selected])++selected;inFlight=selected;previousLeft=previousUp=previousRight=false;}
 void consumeInput(const StickInput& p){previousLeft=p.left;previousUp=p.up;previousRight=p.right;}
 bool update(const StickInput& p,bool blocked){
  int choice=p.left&&!previousLeft?0:p.up&&!previousUp?1:p.right&&!previousRight?2:-1;consumeInput(p);
  if(blocked||choice<0||unsigned(choice)==selected||count[choice]==0)return false;selected=unsigned(choice);return true;
 }
 bool available()const{return count[selected]>0;}
 void beforeShot(){inFlight=selected;}
 void shot(){if(count[selected])--count[selected];}
 const Shell& projectile()const{return shells[inFlight];}
};
