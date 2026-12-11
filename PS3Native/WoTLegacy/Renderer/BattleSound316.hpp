#pragma once
#include "Bots25.hpp"
#include "AudioMixer282.hpp"

struct BattleSound316 {
 unsigned oldBlocked=0,oldRicochets=0;float voiceCooldown=0;
 bool trackDisabled=false;unsigned previousHits=0;float collisionCooldown=0;
 static AudioMixer28::Id impact(Armor291::Outcome outcome){return outcome==Armor291::Ricochet?AudioMixer28::Ricochet:outcome==Armor291::Blocked?AudioMixer28::Blocked:AudioMixer28::Armor;}
 static float burning(const RsxScene& scene,const Bots25& bots){
  float gain=bots.playerHP<=0?.22f:0;
  for(const auto& b:bots.bots)if(b.spawned&&b.hp<=0){float d=std::hypot(b.body.x-scene.x,b.body.z-scene.z);if(d<100)gain=std::max(gain,.26f/(1+d/20));}
  return gain;
 }
 template<class Emit> void tick(const RsxScene& scene,const Bots25& bots,float dt,Emit emit){
  dt=std::isfinite(dt)?std::clamp(dt,0.f,.1f):0;collisionCooldown=std::max(0.f,collisionCooldown-dt);
  voiceCooldown=std::max(0.f,voiceCooldown-dt);
  if(voiceCooldown<=0&&(bots.outgoing.blocked>oldBlocked||bots.outgoing.ricochets>oldRicochets)){emit(AudioMixer28::NotPierced,.85f);voiceCooldown=2.5f;}
  oldBlocked=bots.outgoing.blocked;oldRicochets=bots.outgoing.ricochets;
  bool disabled=bots.playerModules.track>0;
  if(bots.playerHP>0&&disabled&&!trackDisabled){emit(AudioMixer28::TrackHit,.55f);emit(AudioMixer28::TrackBroken,.72f);}
  if(bots.playerHP>0&&!disabled&&trackDisabled)emit(AudioMixer28::TrackRepaired,.72f);
  trackDisabled=disabled;
  if(scene.body.hits>previousHits&&collisionCooldown<=0&&bots.playerHP>0){emit(AudioMixer28::Collision,.35f);collisionCooldown=.8f;}
  previousHits=scene.body.hits;
 }
};
