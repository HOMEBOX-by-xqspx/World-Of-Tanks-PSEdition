#include "Session27.hpp"
#include <cassert>
#include <iostream>
int main(){
 auto height=[](float x,float z,float& y){y=0;return std::abs(x)<500&&std::abs(z)<500;}; CollisionWorld23 w; TankPhysics23 player;
 Bots25 b; assert(b.spawn(height,w,player,true)==3); assert(b.training);
 for(unsigned i=0;i<3;i++){auto& t=b.bots[i];assert(t.hp==500&&t.gun.reloadSeconds==5.5f&&t.gun.reload==1.5f+1.5f*i);assert(Bots25::distance2(t.body.x,t.body.z,player)>64*64);}
 for(auto& t:b.bots){RVec p{t.body.x,t.body.y+1,t.body.z};assert(b.hitBot(p)&&t.hp==250);assert(b.hitBot(p)&&t.hp==0);assert(!b.hitBot(p));}assert(b.dead==3);
 RVec p{0,1,0};for(int i=0;i<13;i++)assert(b.hitPlayer(p,player));assert(b.playerHP==25);assert(b.hitPlayer(p,player)&&b.playerHP==0);
 Bots25 legacy;assert(legacy.spawn(height,w,player)==3&&legacy.bots[0].hp==1000&&legacy.bots[0].gun.reloadSeconds==3);assert(legacy.hitPlayer(p,player)&&legacy.playerHP==850);
 Combat24 gun;gun.repeatTrigger=true;for(int i=0;i<40;i++)gun.step(w,height,true,{0,2,0},{0,0,1},true,.1f);assert(gun.shots==2);Combat24 old;for(int i=0;i<40;i++)old.step(w,height,true,{0,2,0},{0,0,1},true,.1f);assert(old.shots==1);
 Combat24 enemy;enemy.reloadSeconds=5.5f;enemy.step(w,height,true,{0,2,0},{0,0,1},true,.1f);assert(enemy.reload==5.5f);for(int i=0;i<50;i++)enemy.step(w,height,false,{},{},false,.1f);assert(enemy.reload>0);enemy.step(w,height,true,{0,2,0},{0,0,1},true,.1f);assert(enemy.shots==1);
 Hud26 hud;RsxScene scene;RMat m{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};hud.compose(scene,b,gun,m);assert(hud.count>0&&hud.count<Hud26::MaxQuads);for(unsigned i=0;i<hud.count*4;i++){auto v=hud.v[i];assert(v.x>=-1&&v.x<=1&&v.y>=-1&&v.y<=1);}
 Session27::reset(scene,b,gun,player);assert(b.training&&gun.repeatTrigger&&b.playerHP==1000&&gun.shots==0);
 std::cout<<"PASS training HP, damage, stagger, reload, spawn, legacy defaults, held fire, HUD bounds, round reset\n";
}
