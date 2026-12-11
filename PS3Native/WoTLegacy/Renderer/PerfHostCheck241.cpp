#include "PerfBounds241.hpp"
#include <vector>
#include <cassert>
#include <cstdio>
#include <random>
struct V{float x,y,z;};
int main(){float m[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};auto b=[](float x,float y){return Bounds241::from(std::vector<V>{{x,y,0},{x+.5f,y+.5f,1}});};assert(!b(0,0).outside(m));assert(b(2,0).outside(m));assert(b(-3,0).outside(m));assert(b(0,2).outside(m));assert(b(0,-3).outside(m));assert(!b(.8f,0).outside(m));assert(!b(-1.2f,0).outside(m));assert(!Bounds241{}.outside(m));float p[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0};assert(!Bounds241::from(std::vector<V>{{0,0,3},{1,1,4}}).outside(p));assert(Bounds241::from(std::vector<V>{{0,0,-4},{1,1,-3}}).outside(p));std::mt19937 rng(5);std::uniform_real_distribution<float> u(-5,5);for(int n=0;n<10000;++n){V a{u(rng),u(rng),u(rng)};V c{a.x+1,a.y+2,a.z+3};auto box=Bounds241::from(std::vector<V>{a,c});if(box.outside(p)){for(int j=0;j<8;j++){float x=(j&1)?a.x:c.x,y=(j&2)?a.y:c.y,z=(j&4)?a.z:c.z;assert(!(z>=0&&std::fabs(x)<=z&&std::fabs(y)<=z));}}}puts("bounds tests passed (10 fixed and 10000 random boxes)");}
