#include "BattleVisual316.hpp"
#include "BattleUi316.hpp"
#include "Effects295.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>

static float distance(float x,float z,float a,float b){return std::hypot(x-a,z-b);}
static bool original(const TankPhysics23& b,const BattleData316::Spawn* points){for(unsigned i=0;i<BattleData316::Count;++i)if(distance(b.x,b.z,points[i].x,points[i].z)<.001f&&std::abs(b.yaw-points[i].yaw)<.001f)return true;return false;}
int main(int argc,char** argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();
 auto flat=[](float,float,float& h){h=0;return true;};CollisionWorld23 empty;
 TankPhysics23 moving;for(int i=0;i<15;++i)moving.step(flat,empty,1,0,1.f/30);
 assert(moving.speed>0&&moving.swingPitch<-.005f&&std::abs(moving.leftTrack-moving.rightTrack)<.0001f);
 float oldPitch=moving.swingPitch;for(int i=0;i<30;++i)moving.step(flat,empty,0,0,1.f/30);assert(moving.speed==0&&moving.swingPitch>oldPitch);
 for(int i=0;i<300;++i)moving.step(flat,empty,0,0,1.f/30);assert(std::abs(moving.swingPitch)<.0001f);
 TankPhysics23 turning;turning.step(flat,empty,0,1,.1f);assert(turning.leftTrack>0&&turning.rightTrack<0);
 TankPhysics23 reverse;reverse.step(flat,empty,-1,0,.1f);assert(reverse.leftTrack<0&&reverse.rightTrack<0);
 TankPhysics23 limit;for(int i=0;i<300;++i)limit.step(flat,empty,1,0,1.f/30);assert(std::abs(limit.speed-BattleData316::Forward)<.0001f);
 TankPhysics23 a,b,c;for(int i=0;i<60;++i)a.step(flat,empty,1,.5f,1.f/30);for(int i=0;i<120;++i)b.step(flat,empty,1,.5f,1.f/60);for(int i=0;i<240;++i)c.step(flat,empty,1,.5f,1.f/120);
 assert(distance(a.x,a.z,b.x,b.z)<.03f&&distance(a.x,a.z,c.x,c.z)<.08f&&std::abs(a.swingPitch-c.swingPitch)<.003f);
 TankPhysics23 recoil;recoil.shotImpulse(0);assert(recoil.pitchVelocity<0&&recoil.recoil>0);recoil.motion(.1f,0,0);assert(recoil.swingPitch<0);for(int i=0;i<300;++i)recoil.motion(1.f/60,0,0);assert(std::abs(recoil.swingPitch)<.0001f&&recoil.recoil==0);
 TankPhysics23 side;side.shotImpulse(1.5707963f);side.motion(.1f,0,0);assert(side.swingRoll>0&&std::abs(side.swingPitch)<.0001f);
 TankPhysics23 edge;edge.x=396.4f;edge.yaw=1.5707963f;edge.speed=BattleData316::Forward;edge.step(flat,empty,1,0,.1f);assert(edge.x+std::hypot(edge.hx(),edge.hz())<=400.001f&&edge.speed<.3f);
 TankPhysics23 unsupported;auto missing=[](float,float,float&){return false;};assert(!unsupported.spawn(missing,empty));Bots25 noGround;assert(noGround.spawn(missing,empty,unsupported,true)==0);
 float track=turning.leftTrack;turning.step(flat,empty,1,1,0);turning.step(flat,empty,1,1,NAN);assert(turning.leftTrack==track);
 std::cout<<"PASS native suspension acceleration/braking/recoil decay, stock speed, differential track travel and 30/60/120 FPS bounds\n";

 RsxScene scene;const auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();assert(scene.load(dir)&&scene.enablePhysics(dir));assert(original(scene.body,BattleData316::team1()));
 auto height=[&](float x,float z,float& h){return scene.renderHeight(x,z,h);};Bots25 bots;assert(bots.spawn(height,scene.collision,scene.body,true)==Bots25::Count);
 for(unsigned i=0;i<Bots25::Count;++i){const auto& bot=bots.bots[i];assert(original(bot.body,BattleData316::team2())&&!scene.collision.blocked(bot.body.x,bot.body.z,bot.body.y,bot.body.yaw));assert(distance(scene.x,scene.z,bot.body.x,bot.body.z)>450);for(unsigned j=0;j<i;++j)assert(distance(bot.body.x,bot.body.z,bots.bots[j].body.x,bots.bots[j].body.z)>7);}
 // Chassis stays on the terrain plane while the sprung hull/gun oscillate.
 RBatch chassis;chassis.kind=1;RBatch hull=chassis;hull.suspended=true;TankPhysics23 rocking;auto staticChassis=scene.tankModel(chassis,rocking,0,0);rocking.swingPitch=.05f;auto stillChassis=scene.tankModel(chassis,rocking,0,0),suspendedHull=scene.tankModel(hull,rocking,0,0);assert(staticChassis.m[6]==stillChassis.m[6]&&std::abs(suspendedHull.m[6])>.04f);
 std::cout<<"PASS actual prepared Murovanka: exact original CTF team poses, terrain/OBB validation, separation and complete roster\n";

 // The sniper camera and white direction point use the same recoiling sprung gun transform.
 auto savedBody=scene.body;scene.body.swingPitch=.035f;scene.body.swingRoll=-.02f;scene.body.recoil=.2f;scene.sniper=true;RVec muzzle{},direction{};assert(scene.muzzle(muzzle,direction));RBatch camera;camera.kind=8;float px=0,py=0;assert(Hud26::project(scene.matrix(camera,16.f/9),{muzzle.x+direction.x*100,muzzle.y+direction.y*100,muzzle.z+direction.z*100},px,py)&&std::abs(px-640)<.01f&&std::abs(py-360)<.01f);scene.sniper=false;scene.body=savedBody;
 Bots25 shooter;auto& firing=shooter.bots[0];firing.spawned=true;firing.seesPlayer=true;firing.body.z=30;firing.body.yaw=3.14159265f;TankPhysics23 target;shooter.step(flat,empty,target,.1f,[&](const Bot25& b,RVec& p,RVec& d){return scene.tankMuzzle(b.body,b.aim,b.elevation,p,d);});assert(firing.gun.shots==1&&firing.body.recoil>0);
 std::cout<<"PASS recoiling sniper muzzle projection/white point and bot shot impulse integration\n";
 BattleVisual316 visuals;bots.playerHP=0;bots.bots[0].hp=0;visuals.update(scene,bots,1.f/30);assert(visuals.player.active&&visuals.opponents[0].active&&!visuals.opponents[1].active);
 auto before=visuals.player.matrix();float previousAge=visuals.player.age;visuals.update(scene,bots,1.f/30);assert(visuals.player.age>previousAge);
 for(int i=0;i<330;++i)visuals.update(scene,bots,1.f/30);auto after=visuals.player.matrix();for(float v:after.m)assert(std::isfinite(v));assert(distance(before.m[3],before.m[11],after.m[3],after.m[11])>.2f);
 assert(visuals.player.sleeping);float clearance=1e6f;for(const auto& part:scene.batches)if(part.kind==2||part.kind==3){auto m=visuals.player.model(unsigned(part.kind));for(auto v:part.vertices){float x=m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z+m.m[3],y=m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z+m.m[7],z=m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z+m.m[11],ground=0;if(height(x,z,ground))clearance=std::min(clearance,y-ground);}}assert(clearance>=.029f&&clearance<=.031f);
 visuals=BattleVisual316{};assert(!visuals.player.active&&!visuals.opponents[0].active);
 std::cout<<"PASS detached original turret assembly: one-shot launch, finite rigid motion, terrain support, sleep and reset\n";

 Hud26 hud;Effects295 effects;Combat24 gun;gun.shots=1;gun.muzzleFlash={scene.x,scene.body.y+2,scene.z+5};effects.tick(gun,bots,1.f/30);assert(effects.smoke[0].age==0);effects.tick(gun,bots,.1f);assert(effects.smoke[0].age>0);
 RBatch world;world.kind=8;auto matrix=scene.matrix(world,16.f/9);unsigned added=effects.appendWorld(hud,scene,bots,gun,matrix);assert(added>0&&added<=Effects295::Max);
 for(unsigned i=0;i<added*4;++i){const auto& v=hud.v[i];assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.u>=0&&v.u<=192.f/2048&&v.v>=448.f/1024&&v.v<=.5f);}
 for(unsigned i=0;i<200;++i)effects.add({},1,0);assert(effects.count==Effects295::Max);
 hud.count=0;BattleUi316::roster(hud,bots);assert(hud.count<Hud26::MaxQuads);auto muted=UiAtlas316::cell(UiAtlas316::MutedGlyphs);bool grey=false;for(unsigned i=0;i<hud.count*4;++i){auto v=hud.v[i];grey|=v.u>=muted.x/2048&&v.u<(muted.x+muted.w)/2048&&v.v>=muted.y/1024&&v.v<(muted.y+muted.h)/1024;}assert(grey);
 std::cout<<"PASS bounded world-effect atlas UVs/lifetimes and original-font grey eliminated roster rows\n";
 std::cout<<"INFO bounded CPU state bytes: effects="<<sizeof(Effects295)<<" debris="<<sizeof(BattleVisual316)<<" tank="<<sizeof(TankPhysics23)<<" HUD quads="<<Hud26::MaxQuads<<"; motion/fx GPU buffers unchanged (outline normals reported separately)\n";
}
