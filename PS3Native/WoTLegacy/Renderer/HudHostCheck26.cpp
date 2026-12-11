#include "Hud26.hpp"
#include <cassert>
#include <iostream>
int main(){Hud26 h;float x,y;assert(Hud26::mapPoint(-500,500,x,y)&&x==1048&&y==476);assert(Hud26::mapPoint(500,-500,x,y)&&x==1248&&y==676);assert(!Hud26::mapPoint(501,0,x,y));assert(Hud26::mapPoint(0,0,x,y)&&x==1148&&y==576);std::cout<<"PASS map world coordinate orientation and bounds\n";
 RMat m{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};assert(Hud26::project(m,{0,0,0},x,y)&&x==640&&y==360);assert(!Hud26::project(m,{2,0,0},x,y));m.m[15]=-1;assert(!Hud26::project(m,{0,0,0},x,y));m.m[15]=1;std::cout<<"PASS projection and behind-camera rejection\n";
 RsxScene scene;Bots25 bots;Combat24 combat;for(auto& b:bots.bots)b.spawned=true;
 h.compose(scene,bots,combat,m);unsigned live=h.count;assert(live>50&&live<Hud26::MaxQuads);for(unsigned i=0;i<h.count*4;i++){auto v=h.v[i];assert(v.x>=-1&&v.x<=1&&v.y>=-1&&v.y<=1&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);}std::cout<<"PASS active HUD layout ("<<live<<" quads)\n";
 bots.playerHP=0;h.compose(scene,bots,combat,m);assert(h.count>50&&h.count<Hud26::MaxQuads);bots.playerHP=1000;for(auto& b:bots.bots)b.hp=0;h.compose(scene,bots,combat,m);assert(h.count>50&&h.count<Hud26::MaxQuads);std::cout<<"PASS victory/defeat HUD layout\n";
 h.count=0;h.bar(0,0,100,10,-1,Hud26::Green);assert(h.count==1);h.bar(0,0,100,10,2,Hud26::Green);assert(h.count==3);for(unsigned i=0;i<1000;i++)h.rect(0,0,1,1,Hud26::White);assert(h.count==Hud26::MaxQuads);std::cout<<"PASS bar clamp and buffer capacity\n";
}
