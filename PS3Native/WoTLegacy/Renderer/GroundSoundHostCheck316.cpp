#include "BattleVisual316.hpp"
#include "BattleUi316.hpp"
#include "BattleSound316.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>

static float clearance(const RsxScene& scene,const TurretDebris316& debris){
 float result=1e6f;for(const auto& b:scene.batches)if(b.kind==2||b.kind==3){auto m=debris.model(unsigned(b.kind));for(auto v:b.vertices){float x=m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z+m.m[3],y=m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z+m.m[7],z=m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z+m.m[11],ground=0;if(scene.renderHeight(x,z,ground))result=std::min(result,y-ground);}}return result;
}
int main(int argc,char** argv){
 assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();RsxScene scene;assert(scene.load(dir)&&scene.enablePhysics(dir));
 for(int pose=0;pose<4;++pose){TurretDebris316 debris;debris.begin(scene,scene.body,pose*.8f,pose%2?.3f:-.08f);assert(debris.contactCount==26);for(int i=0;i<2400&&!debris.sleeping;++i)debris.step(scene,1.f/60);assert(debris.sleeping);float gap=clearance(scene,debris);assert(gap>=.029f&&gap<=.031f);
  // A resting model displaced into the air must be corrected down, not merely prevented from sinking.
  debris.position.y+=5;debris.settle(scene);assert(clearance(scene,debris)<=.031f);
 }
 std::cout<<"PASS real turret/gun mesh contacts: four launch poses, gravity, sleep at terrain within 3cm and downward air-gap correction\n";
 float x,y;assert(Hud26::MapLeft+Hud26::MapPixels+4==1280&&Hud26::MapTop+Hud26::MapPixels+4==720);assert(Hud26::mapPoint(400,-400,x,y)&&x==1276&&y==716);assert(Hud26::mapPoint(0,0,x,y)&&x==1168&&y==608);
 std::cout<<"PASS bottom-right flush minimap frame, consistent map transform and marker extents\n";
 using M=AudioMixer28;M audio;assert(audio.load(dir)&&audio.bytes<=28*1024*1024);float out[512];assert(audio.shot(M::Ricochet,.5f));assert(audio.voices[8].id<0);audio.mix(out);double energy=0;for(float v:out){assert(std::isfinite(v)&&std::abs(v)<=1);energy+=v*v;}assert(energy>0);audio.clear();audio.loop(9,M::Burning,.2f);audio.mix(out);energy=0;for(float v:out)energy+=v*v;assert(energy>0);
 audio.effectsVolume=.25f;audio.voiceVolume=.7f;assert(audio.categoryVolume(M::Gun85)==.25f&&audio.categoryVolume(M::TrackBroken)==.7f);audio.clear();assert(audio.shot(M::TrackBroken,.6f)&&audio.voices[8].id==M::TrackBroken);
 assert(BattleSound316::impact(Armor291::Ricochet)==M::Ricochet&&BattleSound316::impact(Armor291::Blocked)==M::Blocked&&BattleSound316::impact(Armor291::Penetration)==M::Armor);
 BattleSound316 cues;Bots25 bots;std::vector<M::Id> events;auto emit=[&](M::Id id,float){events.push_back(id);};bots.playerModules.track=4;cues.tick(scene,bots,.1f,emit);assert(events.size()==2&&events[0]==M::TrackHit&&events[1]==M::TrackBroken);cues.tick(scene,bots,.1f,emit);assert(events.size()==2);bots.playerModules.track=0;cues.tick(scene,bots,.1f,emit);assert(events.back()==M::TrackRepaired);scene.body.hits++;cues.tick(scene,bots,.1f,emit);assert(events.back()==M::Collision);auto count=events.size();scene.body.hits++;cues.tick(scene,bots,.1f,emit);assert(events.size()==count);
 std::cout<<"PASS eight new original sounds: actual PCM decode/load/mix, 28MiB budget, effects/voice categories, burning loop and module/collision events\n";
}
