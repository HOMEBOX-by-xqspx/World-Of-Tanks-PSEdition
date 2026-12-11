#include "Combat24.hpp"
#include <iostream>
#include <cstdlib>
static void require(bool ok,const char* what){if(!ok){std::cerr<<"FAIL: "<<what<<"\n";std::exit(1);}std::cout<<"PASS: "<<what<<"\n";}
int main(int argc,char** argv){
 auto flat=[](float,float,float& h){h=0;return true;};
 CollisionWorld23 w;w.add({0,12,0,4,3,.1f,1,0});w.types[0]=1;TankPhysics23 tank;
 for(int i=0;i<240;i++)tank.step(flat,w,1,0,1.f/60);
 require(w.destroyed[0]&&tank.z>12,"fence crush and pass");
 CollisionWorld23 solid;solid.add({0,12,0,4,3,.1f,1,0});TankPhysics23 t;for(int i=0;i<240;i++)t.step(flat,solid,1,0,1.f/60);require(t.z<9.1f&&!solid.destroyed[0],"solid collision retained");
 Combat24 c;CollisionWorld23 targets;targets.add({0,20,0,8,2,.1f,1,0});targets.types[0]=2;
 c.step(targets,flat,true,{0,2,0},{0,0,1},true,.05f);require(c.shots==1&&c.active,"fire");
 for(int i=0;i<40;i++)c.step(targets,flat,true,{0,2,0},{0,0,1},true,.05f);
 require(c.shots==1&&c.impacts==1&&targets.destroyed[0],"swept projectile tree impact and held trigger");
 require(targets.point(0,2,20)==-1,"destroyed tree collider removed");
 c.step(targets,flat,false,{0,2,0},{0,0,1},true,.05f);c.step(targets,flat,true,{0,2,0},{0,0,1},true,.05f);require(c.shots==1,"reload blocks early shot");
 for(int i=0;i<80;i++)c.step(targets,flat,false,{0,2,0},{0,0,1},true,.05f);
 c.step(targets,flat,true,{0,2,0},{0,-1,0},true,.05f);require(c.shots==2&&c.impacts==2,"reload and terrain hit");
 RsxScene scene;scene.collision.add({0,0,0,4,1,1,1,0});scene.collision.types[0]=3;scene.batches.resize(2);scene.batches[0].indices={0,1,2};scene.batches[1].indices={0,1,2};c.spans={{0,0,0,3,0},{0,1,0,3,1}};c.applied={0};bool visible[2]={};auto writer=[&](const DamageSpan24& s,bool show){visible[s.batch]=show;};c.apply(scene,writer,true);require(visible[0]&&!visible[1],"intact initial geometry");scene.collision.destroyed[0]=1;c.apply(scene,writer);require(!visible[0]&&visible[1],"swap to original crash geometry");require(scene.collision.blocked(0,0,0,0),"conservative ruin collider");
 if(argc>=2){RsxScene s;require(s.load(argv[1]),"original tank and terrain load");require(s.enablePhysics(argv[1]),"physics fixture load");RVec p{},d{};require(s.muzzle(p,d)&&std::isfinite(p.x)&&std::isfinite(p.y)&&d.z>.8f,"muzzle transform on original mesh");if(argc==3){size_t base=0;while(base<s.batches.size()&&s.batches[base].kind<4)++base;Combat24 fixture;require(fixture.load(std::string(argv[1])+"/damage24.hds",s,base,s.batches.size(),1),"HDS1 validation with original model batches");require(fixture.treeFall(0,s.collision)<0,"live tree");s.collision.destroyed[fixture.treeOwners[0]]=1;fixture.tickFalls(s.collision,.1f);require(fixture.treeFall(0,s.collision)>.09f,"tree fall time");}}
}
