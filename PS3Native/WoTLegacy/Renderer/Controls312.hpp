#pragma once
#include "AssetPaths316.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#ifndef WOT_BLOCK316
#define WOT_BLOCK316 0
#endif
#ifndef WOT_CONTROLS312
#define WOT_CONTROLS312 0
#endif

struct Controls312 {
 bool enabled=false;
 float minPitch=-.3f,maxPitch=.5f,yawRate=1,pitchRate=1;
 float steering=0,horizontal=0,vertical=0,cameraLift=0,cameraDistance=9;
 struct Input {float turn,aim,elevation;};
 void reset(){steering=horizontal=vertical=0;}
 bool load(const std::string& path){
  std::ifstream f(assetFile316(path),std::ios::binary);unsigned char b[20];
  if(!f.read(reinterpret_cast<char*>(b),20)||std::memcmp(b,"HBC1",4)||f.peek()!=EOF)return false;
  float v[4];for(unsigned i=0;i<4;++i){unsigned o=4+i*4;uint32_t u=(uint32_t(b[o])<<24)|(uint32_t(b[o+1])<<16)|(uint32_t(b[o+2])<<8)|b[o+3];std::memcpy(&v[i],&u,4);if(!std::isfinite(v[i]))return false;}
  if(v[0]>=0||v[0]<-1.5f||v[1]<=0||v[1]>1.5f||v[2]<=0||v[2]>4||v[3]<=0||v[3]>4)return false;
  minPitch=v[0];maxPitch=v[1];yawRate=v[2];pitchRate=v[3];enabled=true;reset();cameraLift=0;return true;
 }
 static float frameDt(float dt){return std::isfinite(dt)?std::clamp(dt,0.f,.1f):0.f;}
 // Integrate the ramp, including the fraction of a frame spent at its target.
 // This avoids changing the turning distance between 30 and 60 FPS.
 static float advance(float& value,float target,float acceleration,float dt){
  target=std::isfinite(target)?std::clamp(target,-1.f,1.f):0.f;
  if(dt<=0)return value;
  float delta=target-value,reach=std::abs(delta)/acceleration;
  if(reach<=dt){float average=target+(value-target)*.5f*(reach/dt);value=target;return average;}
  float next=value+std::copysign(acceleration*dt,delta),average=(value+next)*.5f;value=next;return average;
 }
 Input filter(float turn,float aim,float elevation,float dt){
  dt=frameDt(dt);
  return {advance(steering,turn,turn==0?12.f:6.f,dt),advance(horizontal,aim,aim==0?12.f:8.f,dt),advance(vertical,elevation,elevation==0?12.f:8.f,dt)};
 }
 // Eight terrain samples once per rendered frame; no mesh/object traversal.
 // Raise immediately to clear a ridge, lower gradually as it leaves the view.
 template<class Height> void updateCamera(float x,float z,float y,float heading,float pitch,float dt,Height height){
  float s=std::sin(heading),c=std::cos(heading),focus=y+1.7f+pitch*1.5f,eye=y+4.5f,required=0;
  for(int i=1;i<=8;++i){float t=i/8.f,ground=0;if(height(x-9*s*t,z-9*c*t,ground)&&std::isfinite(ground))required=std::max(required,(ground+.45f-(focus+(eye-focus)*t))/t);}
  if(required>cameraLift)cameraLift=required;
  else cameraLift=std::max(required,cameraLift-frameDt(dt)*2.f);
 }
};
