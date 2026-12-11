#include "Session27.hpp"
#include "Controls312.hpp"
#include <array>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <limits>

static bool close(float a,float b,float eps=.0001f){return std::abs(a-b)<eps;}
int main(int argc,char** argv){
 assert(argc==2);const std::string dir=argv[1];Controls312 cfg;assert(cfg.load(dir+"/controls312.hbc"));
 const float rad=3.14159265f/180;assert(close(cfg.minPitch,-5*rad)&&close(cfg.maxPitch,22*rad)&&close(cfg.yawRate,38*rad)&&close(cfg.pitchRate,39.375f*rad));
 std::array<unsigned char,21> b{};{std::ifstream f(dir+"/controls312.hbc",std::ios::binary);assert(f.read((char*)b.data(),20));}
 auto invalid=[&](int n){auto p=dir+"/bad.hbc";{std::ofstream f(p,std::ios::binary);f.write((char*)b.data(),n);}Controls312 c;assert(!c.load(p)&&!c.enabled);};
 invalid(19);invalid(21);b[4]=0x7f;b[5]=0xc0;b[6]=b[7]=0;invalid(20);b[0]='X';invalid(20);
 std::cout<<"PASS original descriptor endian/sign/rates; truncation, trailing bytes, NaN and bad magic rejected\n";

 auto integrate=[](int fps){Controls312 c;std::array<float,3> sum{};float dt=1.f/fps;for(int phase=0;phase<3;++phase)for(int i=0;i<fps;++i){float target=phase==0?1.f:phase==1?0.f:-1.f;auto r=c.filter(target,target,target,dt);sum[0]+=r.turn*dt;sum[1]+=r.aim*dt;sum[2]+=r.elevation*dt;}return sum;};
 auto a=integrate(30),b60=integrate(60),c120=integrate(120);for(unsigned i=0;i<3;++i){assert(close(a[i],b60[i])&&close(a[i],c120[i]));}
 Controls312 filter;auto first=filter.filter(1,1,1,1.f/60);assert(first.turn>0&&first.turn<.1f&&first.aim>0&&first.aim<.1f);for(int i=0;i<20;++i)filter.filter(1,1,1,1.f/60);assert(filter.steering==1&&filter.horizontal==1);for(int i=0;i<6;++i)filter.filter(0,0,0,1.f/60);assert(filter.steering==0&&filter.horizontal==0&&filter.vertical==0);filter.filter(1,1,1,.1f);filter.reset();auto none=filter.filter(0,0,0,.1f);assert(none.turn==0&&none.aim==0&&none.elevation==0);assert(Controls312::frameDt(-1)==0&&Controls312::frameDt(10)==.1f&&Controls312::frameDt(std::numeric_limits<float>::quiet_NaN())==0);
 std::cout<<"PASS steering/aim ramps, identical integrated turn at 30/60/120 FPS, release, reset and dt bounds\n";

 RsxScene scene;scene.controls=cfg;
 for(int i=0;i<180;++i)scene.step(0,0,2,2,1.f/60);assert(close(scene.pitch,cfg.maxPitch)&&scene.controls.vertical==0);assert(close(scene.turret,std::remainder((3.f-.0625f)*cfg.yawRate,6.2831853f),.001f));
 float oldPitch=scene.pitch;scene.step(0,0,0,-1,1.f/60);assert(scene.pitch<oldPitch);for(int i=0;i<180;++i)scene.step(0,0,0,-1,1.f/60);assert(close(scene.pitch,cfg.minPitch)&&scene.controls.vertical==0);
 scene.controls.reset();auto before=scene.turret;scene.step(0,0,0,0,.1f);assert(scene.turret==before);
 std::cout<<"PASS native pitch stops, immediate reversal from limits and physical turret speed cap\n";

 Controls312 camera;int queries=0;auto ridge=[&](float,float z,float& y){++queries;y=z<=-4&&z>=-7?8.f:0;return true;};camera.updateCamera(0,0,.08f,0,0,1.f/60,ridge);assert(queries==8&&camera.cameraLift>0);
 for(int i=1;i<=8;++i){float t=i/8.f,h=0;ridge(0,-9*t,h);assert(1.78f+(4.58f-1.78f+camera.cameraLift)*t>=h+.45f-.001f);}
 float lift=camera.cameraLift;auto flat=[](float,float,float& h){h=0;return true;};camera.updateCamera(0,0,.08f,0,0,.1f,flat);assert(close(camera.cameraLift,lift-.2f));auto unknown=[](float,float,float&){return false;};camera.updateCamera(0,0,.08f,0,0,.1f,unknown);assert(std::isfinite(camera.cameraLift));
 std::cout<<"PASS camera endpoint/path terrain clearance, eight height queries, gradual lowering and missing terrain\n";

 scene.turret=0;scene.pitch=.15f;scene.controls.cameraLift=50;RBatch gun;gun.kind=3;gun.vertices={{0,0,0,0,0},{0,0,4,0,0}};scene.batches.push_back(gun);RVec p,d;assert(scene.muzzle(p,d)&&d.y>0);scene.sniper=true;RBatch world;world.kind=8;auto matrix=scene.matrix(world,16.f/9);float x=0,y=0;assert(Hud26::project(matrix,{p.x+d.x*100,p.y+d.y*100,p.z+d.z*100},x,y));assert(close(x,640,.01f)&&close(y,360,.01f));auto liftBefore=scene.controls.cameraLift;scene.updateCamera312(.1f);assert(scene.controls.cameraLift==liftBefore);
 Bots25 bots;Combat24 combat;scene.controls.filter(1,1,1,.1f);Session27::reset(scene,bots,combat,TankPhysics23{});assert(scene.controls.enabled&&scene.controls.horizontal==0&&scene.controls.cameraLift==0&&!scene.sniper);
 std::cout<<"PASS native elevation sign, sniper muzzle projection with terrain lift and session reset\n";

 auto root=std::filesystem::path(dir).parent_path().parent_path();auto runtime=(root/"PS3Native/WoTLegacy/Build/RSX311/package_assets/USRDIR/Runtime").string();RsxScene real;
 assert(real.load(runtime)&&real.enablePhysics(runtime)&&real.controls.load(dir+"/controls312.hbc"));
 for(int i=0;i<120;++i){real.step(.6f,.25f,.4f,.1f,1.f/60);real.updateCamera312(1.f/60);auto m=real.matrix(world,16.f/9);for(float v:m.m)assert(std::isfinite(v));assert(real.pitch>=cfg.minPitch&&real.pitch<=cfg.maxPitch);}
 assert(real.muzzle(p,d));assert(std::isfinite(p.y)&&std::isfinite(d.y));
 std::cout<<"PASS actual prepared Murovanka/IS load, physical movement, terrain camera and muzzle smoke check\n";
}
