#pragma once
#include "RsxScene.hpp"
#include "Environment22.hpp"
#include <utility>
#ifndef WOT_HANGAR273
#define WOT_HANGAR273 0
#endif
// Standalone garage: no terrain, world collision, vegetation or bots.
struct Hangar27 {
 float angle=.68f,viewScale=1;
 bool load(const std::string& dir,RsxScene& scene,const LoadProgress30& progress={},const VehicleSpec320* selected=nullptr){
  scene.vehicle=selected;scene.body.spec=selected;viewScale=selected?std::clamp(std::max(selected->halfZ/3.f,selected->halfX/1.65f),.7f,1.7f):1;TankMesh tank;if(!tank.load(dir+"/"+(selected?selected->mesh:"is.hbm")))return false;
  for(auto& p:tank.parts){RBatch b;b.tankSpec=selected;b.kind=p.name.find("Gun")==0?3:p.name.find("Turret")==0?2:1;b.pivot={p.pivot[0],p.pivot[1],p.pivot[2]};if(b.kind==2)scene.turretPivot=b.pivot;b.track=p.material!=0;b.texture=p.texture.empty()?(p.material?"KV_track.hbtx":"IS.hbtx"):p.texture;b.vertices=std::move(p.vertices);for(auto& v:b.vertices)v.v=1-v.v;b.indices=std::move(p.indices);scene.batches.push_back(std::move(b));}
  if(selected){scene.turretPivot={selected->turretX,selected->turretY,selected->turretZ};}
  scene.body.y=.08f;return !scene.batches.empty()&&loadEnvironment22(dir+"/hangar27.hbe",scene.batches,progress);
 }
 void orbit(float input,float dt){angle=std::remainder(angle+input*std::clamp(dt,0.f,.1f)*.85f,6.2831853f);}
 static RVec norm(RVec a){float k=1/std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);return {a.x*k,a.y*k,a.z*k};}
 static RVec cross(RVec a,RVec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
 static float dot(RVec a,RVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
 static RMat multiply(const RMat& a,const RMat& b){RMat c{};for(int i=0;i<4;i++)for(int j=0;j<4;j++)for(int k=0;k<4;k++)c.m[i*4+j]+=a.m[i*4+k]*b.m[k*4+j];return c;}
 RMat camera(float aspect)const{
  RVec eye{std::sin(angle)*10.5f*viewScale,4.5f*viewScale,std::cos(angle)*10.5f*viewScale};RVec f=norm({-eye.x,1.25f-eye.y,-eye.z}),r=norm(cross({0,1,0},f)),u=cross(f,r);
  RMat view{{r.x,r.y,r.z,-dot(r,eye),u.x,u.y,u.z,-dot(u,eye),f.x,f.y,f.z,-dot(f,eye),0,0,0,1}};
  constexpr float n=.25f,far=90.f,k=1.75f;RMat projection{{k/aspect,0,WOT_HANGAR273?0.f:.32f,0,0,k,-.05f,0,0,0,(far+n)/(far-n),-2*far*n/(far-n),0,0,1,0}};return multiply(projection,view);
 }
 RMat matrix(const RsxScene& scene,const RBatch& b,const RMat& camera)const{return b.kind>=1&&b.kind<=3?multiply(camera,scene.tankModel(b,scene.body,0,0)):camera;}
};
