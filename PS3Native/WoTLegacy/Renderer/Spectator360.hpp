#pragma once
#include "Bots25.hpp"
#include "StickInput.hpp"
// Separate view state: observing never moves the player's wreck or turret.
struct Spectator360 {
 int selected=-1;bool active=false,previousL=false,previousR=false;
 float heading=0,pitch=0;
 void update(RsxScene& scene,const Bots25& bots,const StickInput& pad,float aim,float elevation,float dt){
  bool left=pad.l1&&!previousL,right=pad.r1&&!previousR;previousL=pad.l1;previousR=pad.r1;
  if(bots.playerHP>0){active=false;selected=-1;scene.observing=false;return;}
  if(!active){active=true;heading=scene.yaw+scene.turret;pitch=scene.pitch;}
  auto live=[&](int id){return id>=0&&id<int(Bots25::Count)&&bots.bots[unsigned(id)].spawned&&bots.bots[unsigned(id)].hp>0;};
  if((selected>=0&&!live(selected))||left||right){
   int start=selected<0&&left?0:selected,step=left?-1:1;selected=-1;
   for(unsigned i=1;i<=Bots25::Count;++i){int next=(start+step*int(i)+int(Bots25::Count)*2)%int(Bots25::Count);if(live(next)){selected=next;break;}}
  }
  dt=Controls312::frameDt(dt);auto input=scene.controls.enabled?scene.controls.filter(0,aim,elevation,dt):Controls312::Input{0,aim,elevation};
  heading=std::remainder(heading+input.aim*(scene.controls.enabled?scene.controls.yawRate:1.f)*dt,6.2831853f);
  pitch=std::clamp(pitch+input.elevation*(scene.controls.enabled?scene.controls.pitchRate:1.f)*dt,-.7f,.7f);
  const auto& target=selected>=0?bots.bots[unsigned(selected)].body:scene.body;
  scene.observing=true;scene.observer={target.x,target.y,target.z};scene.observerHeading=heading;scene.observerPitch=pitch;scene.sniper=false;
 }
};
