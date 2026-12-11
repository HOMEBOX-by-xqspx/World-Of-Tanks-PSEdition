#include "RsxScene.hpp"
#include <cassert>
#include <iostream>
#include <cstdlib>
static void require(bool ok,const char* what){if(!ok){std::cerr<<"FAIL: "<<what<<"\n";std::exit(1);}std::cout<<"PASS: "<<what<<"\n";}
int main(int argc,char** argv){
 auto flat=[](float x,float z,float& h){h=0;return std::abs(x)<100&&std::abs(z)<100;};
 CollisionWorld23 w;TankPhysics23 p;require(p.spawn(flat,w),"spawn");
 p.step(flat,w,1,0,1.f/60);require(p.speed>0&&p.speed<.1f,"gradual acceleration");
 for(int j=0;j<360;j++){p.step(flat,w,1,0,1.f/60);}require(std::abs(p.speed-9)<.01f&&p.z>30,"continuous forward and speed limit");
 float z=p.z;for(int j=0;j<120;j++)p.step(flat,w,0,0,1.f/60);require(p.speed==0&&p.z>z,"braking and stop");
 for(int j=0;j<180;j++){p.step(flat,w,-1,0,1.f/60);}require(std::abs(p.speed+3.5f)<.01f,"reverse speed");
 TankPhysics23 a,b;for(int i=0;i<120;i++)a.step(flat,w,1,0,1.f/60);for(int i=0;i<60;i++)b.step(flat,w,1,0,1.f/30);require(std::abs(a.z-b.z)<.1f,"frame-rate independence");
 auto slope=[](float x,float z,float& h){h=.12f*z+.08f*x;return true;};TankPhysics23 t;require(t.spawn(slope,w),"slope spawn");for(int i=0;i<120;i++)t.step(slope,w,1,0,1.f/60);require(t.tilt<-.1f&&t.roll>.06f&&t.y>.6f,"terrain pitch, roll, height");
 CollisionWorld23 walls;walls.add({0,12,-1,5,6,.1f,1,0});TankPhysics23 hit;require(hit.spawn(flat,walls),"clear spawn near wall");for(int i=0;i<600;i++)hit.step(flat,walls,1,0,1.f/60);require(hit.z<9&&hit.z>8.5f&&hit.hits>0&&hit.speed==0,"thin wall no tunnelling");
 walls.add({0,0,-1,5,2,2,1,0});TankPhysics23 safe;require(safe.spawn(flat,walls)&&!walls.blocked(safe.x,safe.z,safe.y,0),"blocked origin relocation");
 CollisionWorld23 elevated;elevated.add({0,0,6,7,4,4,1,0});require(!elevated.blocked(0,0,0,0),"vertical separation");
 CollisionBox23 ob{0,0,-1,3,4,.15f,.70710678f,.70710678f};require(CollisionWorld23::overlap(ob,0,0,0,0)&&!CollisionWorld23::overlap(ob,4,-4,0,0),"oriented collision");
 if(argc==2){RsxScene scene;require(scene.load(argv[1]),"runtime scene load");require(scene.enablePhysics(argv[1]),"binary colliders and physics spawn");for(int i=0;i<180;i++)scene.step(1,.2f,.2f,0,1.f/60);bool finite=true;for(auto& batch:scene.batches)for(float f:scene.matrix(batch,16.f/9).m)finite &= std::isfinite(f);require(finite,"finite matrices");std::cout<<"colliders="<<scene.collision.boxes.size()<<" position="<<scene.x<<","<<scene.z<<"\n";}
}
