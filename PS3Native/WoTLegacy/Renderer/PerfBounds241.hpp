#pragma once
#include <cmath>
#include <algorithm>
// Conservative local AABB, transformed by the same row-major MVP as the shader.
struct Bounds241 {
 float center[3]{}, extent[3]{};
 bool valid=false;
 template<class Vertices> static Bounds241 from(const Vertices& vs){
  Bounds241 b; if(vs.empty())return b;
  float lo[3]={vs[0].x,vs[0].y,vs[0].z},hi[3]={lo[0],lo[1],lo[2]};
  for(const auto& v:vs){float p[3]={v.x,v.y,v.z};for(int i=0;i<3;++i){if(!std::isfinite(p[i]))return b;lo[i]=std::min(lo[i],p[i]);hi[i]=std::max(hi[i],p[i]);}}
  for(int i=0;i<3;++i){b.center[i]=lo[i]+(hi[i]-lo[i])*.5f;b.extent[i]=(hi[i]-lo[i])*.5f+.05f;}b.valid=true;return b;
 }
 bool outside(const float* m)const{
  if(!valid)return false;
  // Only the horizontal/vertical homogeneous clip planes. Leave depth tests to RSX.
  for(int axis=0;axis<2;++axis)for(int sign=-1;sign<=1;sign+=2){
   float d=m[15]+sign*m[axis*4+3],r=0;
   for(int k=0;k<3;++k){float n=m[12+k]+sign*m[axis*4+k];d+=n*center[k];r+=std::fabs(n)*extent[k];}
   if(d+r<-.01f)return true;
  }
  return false;
 }
};
