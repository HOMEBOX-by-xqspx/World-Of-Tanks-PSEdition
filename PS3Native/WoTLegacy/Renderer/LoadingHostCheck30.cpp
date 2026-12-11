#include "Loading30.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 Loading30 load;Hud26 hud;
 for(bool garage:{true,false}){
  load.begin(garage);assert(load.percent==0&&load.garage==garage);
  unsigned last=0;for(unsigned i=0;i<=811;++i){unsigned p=Loading30::span(28,garage?85:68,i,811);assert(p>=last&&p<100);last=p;load.set(p,u8"МОДЕЛИ И ТЕКСТУРЫ");}
  unsigned prev=load.percent;load.set(0,"old");assert(load.percent==prev);
  for(bool bg:{true,false}){load.compose(hud,bg);assert(hud.count>20&&hud.count<Hud26::MaxQuads);for(unsigned i=0;i<hud.count*4;i++){auto v=hud.v[i];assert(std::isfinite(v.x)&&std::isfinite(v.y)&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);assert(v.x>=-1.001f&&v.x<=1.001f&&v.y>=-1.001f&&v.y<=1.001f);}if(bg)assert(hud.v[0].x==-1&&hud.v[0].y==1&&hud.v[2].x==1&&hud.v[2].y==-1);}
  load.set(100,u8"ГОТОВО");assert(load.percent==100);load.compose(hud,true);assert(hud.count<Hud26::MaxQuads);
  load.begin(garage);load.set(45,u8"МОДЕЛИ");load.compose(hud,true,true);assert(load.percent==45&&hud.count<Hud26::MaxQuads);
 }
 assert(Loading30::span(77,96,149,149)==96);assert(Loading30::span(77,96,500,149)==96);
 std::cout<<"PASS loading progress, monotonicity, completion, error and both HUD layouts\n";
}
