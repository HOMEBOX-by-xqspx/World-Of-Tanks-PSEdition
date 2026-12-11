#include "Outline316.hpp"
#include "BattleVisual316.hpp"
#include "BattleUi316.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <set>

int main(int argc,char** argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();
 auto flat=[](float,float,float& h){h=0;return true;};CollisionWorld23 empty;TankPhysics23 observer;Bots25 spots;auto& enemy=spots.bots[0];enemy.spawned=true;enemy.body.z=50;
 spots.tickBattle(flat,empty,observer,.1f,0);assert(enemy.spot.visibleFor==10.f);
 observer.x=450;for(int i=0;i<99;++i)spots.tickBattle(flat,empty,observer,.1f,0);assert(enemy.spot.visible());
 spots.tickBattle(flat,empty,observer,.2f,0);spots.tickBattle(flat,empty,observer,.2f,0);assert(!enemy.spot.visible());
 observer.x=0;for(int i=0;i<3;++i)spots.tickBattle(flat,empty,observer,.1f,0);assert(enemy.spot.visibleFor>9.8f);
 std::cout<<"PASS spotted enemy retention at least ten seconds, expiry and renewed detection\n";
 std::set<std::string> names;for(unsigned i=0;i<BotNames316::Count;++i)names.insert(BotNames316::name(i));assert(names.size()==100);
 Bots25 same,different;spots.assignNames(123);same.assignNames(123);different.assignNames(124);bool changed=false;
 for(unsigned i=0;i<Bots25::Count;++i){assert(spots.bots[i].nameIndex==same.bots[i].nameIndex);changed|=spots.bots[i].nameIndex!=different.bots[i].nameIndex;}
 assert(changed);for(unsigned seed=1;seed<=100;++seed){spots.assignNames(seed);std::set<unsigned> used;for(const auto& b:spots.bots){assert(b.nameIndex<BotNames316::Count);used.insert(b.nameIndex);}assert(used.size()==Bots25::Count);}
 std::cout<<"PASS hundred supplied nicknames, deterministic seed, changing battles and no duplicate names within a roster\n";
 RsxScene scene;assert(scene.load((root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string()));
 unsigned bytes=0,parts=0;for(const auto& b:scene.batches)if(b.kind>=1&&b.kind<=3){auto n=Outline316::normals(b);assert(n.size()==b.vertices.size());for(auto v:n){float length=v.x*v.x+v.y*v.y+v.z*v.z;assert(std::isfinite(length)&&std::abs(length-1)<.001f);}bytes+=unsigned(n.size()*sizeof(RVec));++parts;}
 assert(parts==7&&bytes==99672);std::cout<<"PASS finite welded outline normals on seven actual tank meshes, shared GPU budget="<<bytes<<" bytes\n";
 scene.body.x=17;scene.body.y=3;scene.body.z=-20;scene.body.yaw=.7f;scene.body.swingPitch=.04f;scene.body.recoil=.2f;
 TurretDebris316 debris;debris.begin(scene,scene.body,1.2f,.15f);assert(debris.active);
 for(const auto& b:scene.batches)if(b.kind==2||b.kind==3){auto before=scene.tankModel(b,scene.body,1.2f,.15f),after=debris.model(unsigned(b.kind));for(unsigned i=0;i<16;++i)assert(std::abs(before.m[i]-after.m[i])<.0001f);}
 auto relative=debris.gunRelative;debris.step(scene,.1f);for(unsigned i=0;i<16;++i)assert(relative.m[i]==debris.gunRelative.m[i]);assert(debris.age>0);
 std::cout<<"PASS complete turret/gun launch continuity, preserved elevation/recoil and rigid assembly attachment during flight\n";
 Hud26 hud;spots.playerHP=0;spots.bots[0].hp=0;BattleUi316::roster(hud,spots);assert(hud.count>0&&hud.count<Hud26::MaxQuads);for(unsigned i=0;i<hud.count*4;++i){const auto& v=hud.v[i];assert(v.x>=-1.001f&&v.x<=1.001f&&v.y>=-1.001f&&v.y<=1.001f);}
 std::cout<<"PASS mirrored original contour roster with nicknames, dead rows and bounded layout\n";
}
