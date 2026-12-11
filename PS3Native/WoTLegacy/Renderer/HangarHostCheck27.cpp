#include "Hangar27.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
 assert(argc==2);RsxScene scene;assert(loadEnvironment22(std::string(argv[1])+"/hangar27.hbe",scene.batches));
 assert(scene.terrain.count()==0&&scene.collision.boxes.empty());assert(scene.batches.size()==1);
 const auto& b=scene.batches.front();assert(b.vertices.size()==12402&&b.indices.size()==9432*3);assert(b.texture=="hg27_original.hbtx");
 Hangar27 h;float x=0,y=0;for(int i=0;i<200;i++){
  h.orbit(i<100?1.f:-1.f,.1f);auto m=h.camera(1280.f/720.f);
  for(float a:m.m)assert(std::isfinite(a));float w=m.m[12]*0+m.m[13]*1.25f+m.m[14]*0+m.m[15];assert(w>0);
  x=(m.m[1]*1.25f+m.m[3])/w;y=(m.m[5]*1.25f+m.m[7])/w;assert(x>-.9f&&x<.9f&&y>-.9f&&y<.9f);
 }
 assert(h.angle>=-1.12f&&h.angle<=1.12f);std::cout<<"PASS actual original HBE1: 12402 vertices, 9432 triangles; bounded orbit and visible target; no terrain or collision\n";
}
