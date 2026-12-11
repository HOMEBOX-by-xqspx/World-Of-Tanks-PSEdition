#include "Hangar27.hpp"
#include "HangarMaterial273.hpp"
#include "Session27.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
int main(int argc,char** argv){
 assert(argc==2);std::string dir=argv[1];RsxScene scene;assert(loadEnvironment22(dir+"/hangar27.hbe",scene.batches));assert(scene.batches.size()==1);const auto& b=scene.batches.front();assert(b.vertices.size()==12402&&b.indices.size()==9432*3);
 std::vector<HangarLightVertex273> v;assert(loadHangarLight273(dir+"/hangar273.hgl",b.vertices.size(),v));assert(v.size()==b.vertices.size());unsigned different=0,wrap=0;float lo=2,hi=0;for(size_t j=0;j<v.size();++j){auto a=v[j];different+=std::abs(a.u-b.vertices[j].u)>.001f||std::abs(a.v-b.vertices[j].v)>.001f;wrap+=a.u>1||a.v>1;lo=std::min(lo,a.r);hi=std::max(hi,a.r);}assert(different>1000&&wrap&&lo<hi);assert(!loadHangarLight273(dir+"/hangar273.hgl",v.size()+1,v)&&v.size()==b.vertices.size());
 {std::ofstream f(dir+"/bad.hgl",std::ios::binary);f.write("HGL1\0\0\0\1",8);}assert(!loadHangarLight273(dir+"/bad.hgl",1,v));
 std::cout<<"PASS source mesh, aligned UV1 and RGB, repeat UV, varying original lamp lighting, malformed input rejected\n";
 Hangar27 h;for(int j=0;j<200;j++){h.orbit(j<100?1.f:-1.f,.1f);auto m=h.camera(1280.f/720.f);float x,y;assert(Hud26::project(m,{0,1.25f,0},x,y));assert(x>630&&x<650&&y>180&&y<500);}
 std::cout<<"PASS centered garage orbit\n";
 Session27 s;StickInput p;p.right=true;s.update(p,false);assert(s.selection==1);s.update(p,false);assert(s.selection==1);p.right=false;s.update(p,false);p.left=true;s.update(p,false);assert(s.selection==0);p.cross=true;assert(s.update(p,false)==Session27::Reset);assert(s.active());
 Hud26 hud;hud.localText(0,0,u8"АБВЁёИС!");assert(hud.count==8);assert(hud.v[0].v>0.62f);assert(hud.v[3*4].v>0.77f);assert(hud.v[7*4].v<.3f);std::cout<<"PASS Cyrillic UV and horizontal menu navigation\n";
}
