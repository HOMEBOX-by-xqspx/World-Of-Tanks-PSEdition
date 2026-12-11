#pragma once
#include <algorithm>
#include <cmath>
struct StickInput {
 int lx=128,ly=128,rx=128,ry=128;
 bool up=false,down=false,left=false,right=false,l1=false,l2=false,r1=false,r2=false,triangle=false,cross=false,start=false,square=false;
 void clear(){*this=StickInput{};}
 static float axis(int v){
  v=std::max(0,std::min(255,v));
  const float raw=(v-128)/(v<128?128.f:127.f);
  const float mag=std::abs(raw), dead=.16f;
  return mag<=dead?0.f:std::copysign((mag-dead)/(1.f-dead),raw);
 }
 static float pick(float a,bool positive,bool negative){return a!=0.f?a:float(positive)-float(negative);}
 float move() const{return pick(-axis(ly),up,down);}
 float turn() const{return pick(axis(lx),right,left);}
 float aim() const{return pick(axis(rx),r1,l1);}
 float elevation() const{return pick(-axis(ry),triangle,cross);}
};
