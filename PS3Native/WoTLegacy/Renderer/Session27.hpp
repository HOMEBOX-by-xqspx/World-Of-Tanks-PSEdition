#pragma once
#include "Hud26.hpp"
#include "StickInput.hpp"
#ifndef WOT_HANGAR273
#define WOT_HANGAR273 0
#endif
#ifndef WOT_SETTINGS311
#define WOT_SETTINGS311 0
#endif
// All transitions are edge-triggered. XMB pauses do not advance game time.
struct Session27 {
 enum Mode {Hangar,Battle,Pause,Result}; enum Action {None,Reset,Exit,ShowSettings};
 Mode mode=Hangar; unsigned selection=0,pauseSelection=0,resultSelection=0,rounds=0; float grace=0,elapsed=0;bool timedOut=false; bool prevCross=false,prevStart=false,prevTriangle=false,prevUp=false,prevDown=false,prevLeft=false,prevRight=false,prevSquare=false;
 Action update(const StickInput& pad,bool blocked){
  bool cross=pad.cross&&!prevCross,start=pad.start&&!prevStart,triangle=pad.triangle&&!prevTriangle,up=pad.up&&!prevUp,down=pad.down&&!prevDown;
  bool left=pad.left&&!prevLeft,right=pad.right&&!prevRight,square=pad.square&&!prevSquare;prevLeft=pad.left;prevRight=pad.right;prevSquare=pad.square;
  prevCross=pad.cross;prevStart=pad.start;prevTriangle=pad.triangle;prevUp=pad.up;prevDown=pad.down;
  if(blocked)return None;
  if(mode==Hangar){if(WOT_SETTINGS311){if(WOT_BLOCK316){if(down||right)selection=std::min(2u,selection+1);if(up||left)selection=selection?selection-1:0;}else{if(down||right)selection=(selection+1)%3;if(up||left)selection=(selection+2)%3;}if(start)return ShowSettings;}else if(up||down||(WOT_HANGAR273&&(left||right)))selection^=1;if(cross){if(WOT_SETTINGS311&&selection==unsigned(WOT_BLOCK316?1:2))return ShowSettings;if(selection)return Exit;return begin();}}
  else if(mode==Battle){if(start){mode=Pause;pauseSelection=0;}}
  else if(mode==Pause){if(WOT_BLOCK316){if(down)pauseSelection=std::min(2u,pauseSelection+1);if(up)pauseSelection=pauseSelection?pauseSelection-1:0;if(cross&&pauseSelection==1)return ShowSettings;if(cross&&pauseSelection==2){mode=Hangar;selection=0;return Reset;}}if(WOT_SETTINGS311&&square)return ShowSettings;if(triangle){mode=Hangar;selection=0;return Reset;}if(start||cross)mode=Battle;}
  else if(mode==Result){if(WOT_BLOCK316){if(down||right)resultSelection=1;if(up||left)resultSelection=0;if(cross&&resultSelection==1){mode=Hangar;selection=0;return Reset;}}if(triangle){mode=Hangar;selection=0;return Reset;}if(cross)return begin();}
  return None;
 }
 Action begin(){mode=Battle;grace=10.f;elapsed=0;timedOut=false; ++rounds;return Reset;}
 bool active()const{return mode==Battle;}
 bool combatActive()const{return mode==Battle&&(!WOT_BLOCK316||grace<=0);}
 void tick(float dt,const Bots25& bots){if(mode!=Battle)return;dt=WOT_BLOCK316?(std::isfinite(dt)?std::max(0.f,dt):0.f):std::clamp(dt,0.f,.1f);if(WOT_BLOCK316&&grace<=0)elapsed=std::min(900.f,elapsed+dt);grace=std::max(0.f,grace-dt);if(WOT_BLOCK316&&grace<.001f)grace=0;bool live=false;for(const auto& b:bots.bots)live|=b.spawned&&b.hp>0&&!b.ally;timedOut=WOT_BLOCK316&&elapsed>=900.f&&live&&(WOT_TEAMS350?bots.living(true)>0:bots.playerHP>0);if(!live||(WOT_TEAMS350?bots.living(true)==0:bots.playerHP<=0)||timedOut){mode=Result;resultSelection=0;}}
 static void reset(RsxScene& scene,Bots25& bots,Combat24& gun,const TankPhysics23& spawn){
  std::fill(scene.collision.destroyed.begin(),scene.collision.destroyed.end(),0);
  // Keep damage spans, original index snapshots and owner tables intact.
  std::fill(gun.fallAge.begin(),gun.fallAge.end(),0.f);
  gun.flying={};gun.clipSpent=0;gun.repeatTrigger=true;gun.reloadSeconds=scene.vehicle?scene.vehicle->reload:3.f;gun.active=gun.previous=false;gun.reload=gun.life=gun.flash=gun.shotFlash=0;gun.p=gun.v=gun.impact=gun.muzzleFlash={};gun.shots=gun.impacts=gun.objectHits=gun.finishedShots=0;
  scene.body=spawn;scene.x=spawn.x;scene.z=spawn.z;scene.yaw=spawn.yaw;scene.turret=scene.pitch=0;scene.sniper=false;scene.controls.reset();scene.controls.cameraLift=0;scene.controls.cameraDistance=9;
#if WOT_TEAMS350
  auto* plan=bots.plan;
#endif
  bots=Bots25{};
#if WOT_TEAMS350
  if(plan)bots.configure(*plan);
#endif
  bots.spawn([&](float x,float z,float& y){return scene.renderHeight(x,z,y);},scene.collision,scene.body,true);
#if WOT_TEAMS350
  bots.prepareNavigation([&](float x,float z,float& y){return scene.renderHeight(x,z,y);},scene.collision);
#endif
 }
 void compose(Hud26& h,const RsxScene& scene,const Bots25& bots,const Combat24& gun,const RMat& world)const{
  using C=Hud26;
  if(mode==Battle){h.compose(scene,bots,gun,world);if(grace>0){char s[64];std::snprintf(s,sizeof s,"PREPARE  %02d",int(std::ceil(grace)));h.rect(480,84,320,40,C::Panel);h.text(500,94,s,1.5f);}return;}
  h.count=0;
#if WOT_HANGAR273
  if(mode==Hangar){
   // Reference 1280x720 layout: top battle strip, right stats, bottom tank carousel.
   h.rect(0,0,1280,70,C::GarageDark);h.rect(0,68,1280,2,C::GarageBorder);
   h.text(24,12,"WORLD OF TANKS",1.55f);h.text(25,38,"LEGACY 0.8.2  /  PS3",.95f);
   h.rect(502,8,276,52,selection==0?C::Gold:C::GarageBorder);h.battleButton(505,11,270,46);h.localText(572,23,u8"В БОЙ!",1.75f);
   h.rect(1122,14,134,38,selection==1?C::Gold:C::GarageBorder);h.rect(1125,17,128,32,C::GaragePanel);h.localText(1150,25,u8"ВЫХОД",1.15f);
#if WOT_SETTINGS311
   h.rect(824,14,280,38,selection==2?C::Gold:C::GarageBorder);h.rect(827,17,274,32,C::GaragePanel);h.quad(838,23,24,20,96.f/512,320.f/512,120.f/512,340.f/512);h.localText(875,25,u8"НАСТРОЙКИ",1.1f);
#endif
   h.localText(26,82,u8"АНГАР",1.4f);h.rect(24,110,118,2,C::Gold);h.localText(170,84,u8"ОФЛАЙН",1.05f);
   h.rect(1014,116,242,393,C::GarageDark);h.rect(1014,116,242,2,C::GarageBorder);h.localText(1028,130,u8"VII  ИС",1.55f);h.localText(1028,163,u8"ТЯЖЁЛЫЙ ТАНК",1.05f);h.rect(1028,192,214,1,C::GarageBorder);
   h.localText(1028,205,u8"ПРОЧНОСТЬ",1);h.text(1028,228,"1000 HP",1.2f);h.bar(1028,251,214,5,1,C::Olive);
   h.localText(1028,269,u8"СКОРОСТЬ",1);h.text(1028,292,"32.4 KM/H",1.2f);
   h.localText(1028,330,u8"УРОН",1);h.text(1028,353,"250 HP",1.2f);
   h.localText(1028,391,u8"ПЕРЕЗАРЯДКА",1);h.text(1028,414,"3.0 S",1.2f);
   h.rect(1028,449,214,1,C::GarageBorder);h.localText(1028,463,u8"ТРЕНИРОВКА",1);h.localText(1028,483,u8"3 ПРОТИВНИКА",1);
   h.rect(0,553,1280,167,C::GarageDark);h.rect(0,553,1280,2,C::GarageBorder);
   h.localText(24,563,u8"ТЕХНИКА В АНГАРЕ",1.05f);h.localText(1008,563,u8"МУРОВАНКА",1.05f);
   h.rect(24,590,214,91,C::Gold);h.rect(27,593,208,85,C::GaragePanel);h.rect(27,593,208,4,C::Olive);
   h.text(40,605,"VII",1.25f);h.localText(98,602,u8"ИС",1.6f);h.localText(40,644,u8"СССР  /  ТЯЖЁЛЫЙ",.95f);
   h.localText(264,606,u8"ДОСТУПЕН 1 ТАНК",1.1f);h.localText(264,632,u8"ВЫБРАН ИС",1.05f);
   h.rect(24,688,1232,1,C::GarageBorder);h.localText(24,695,u8"D-PAD: ВЫБОР   X: ПОДТВЕРДИТЬ   ПРАВЫЙ СТИК: КАМЕРА",.95f);
   return;
  }
#else
  if(mode==Hangar){h.rect(24,24,460,656,C::Panel);h.rect(36,36,436,3,C::Green);h.text(48,60,"WORLD OF TANKS",2.5f);h.text(48,115,"LEGACY PS3  /  OFFLINE",1.25f);h.rect(48,170,410,1,C::Border);h.text(48,190,"GARAGE",2);h.text(48,244,"IS  /  HEAVY TANK",1.4f);h.text(48,280,"MAP: MUROVANKA");h.text(48,304,"OPPONENTS: 3");h.text(48,328,"HP: 1000");h.text(48,352,"TRAINING BATTLE");
   for(unsigned i=0;i<2;++i){h.rect(48,390+i*60,410,48,i==selection?C::Border:C::Track);if(i==selection)h.rect(48,390+i*60,5,48,C::Green);h.text(68,403+i*60,i?"EXIT GAME":"START BATTLE",1.5f);}h.text(48,590,"D-PAD: SELECT   X: CONFIRM");h.text(48,623,"RIGHT STICK: CAMERA");return;}
#endif
  h.rect(390,235,500,250,C::Panel);h.rect(402,247,476,3,C::Green);
  if(mode==Pause){h.text(430,275,"PAUSED",2.5f);h.text(430,355,"X / START: RESUME",1.4f);h.text(430,400,"TRIANGLE: GARAGE",1.4f);if(WOT_SETTINGS311)h.localText(430,442,u8"КВАДРАТ: НАСТРОЙКИ",1.05f);}
  else {h.text(430,270,bots.playerHP<=0?"DEFEAT":"VICTORY",2.5f);char s[64];std::snprintf(s,sizeof s,"KILLS: %u  /  HP: %d",bots.dead,bots.playerHP);h.text(430,330,s,1.25f);h.text(430,380,"X: REMATCH",1.4f);h.text(430,420,"TRIANGLE: GARAGE",1.4f);}
 }
};
