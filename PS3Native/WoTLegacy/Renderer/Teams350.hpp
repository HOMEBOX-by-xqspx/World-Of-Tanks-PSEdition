#pragma once
#include "BattlePlan350.hpp"
#include "ChatEvents350.hpp"
#include "Combat24.hpp"
#include "Armor291.hpp"
#include "Battle295.hpp"
#include "TankAI351.hpp"
#include <array>
#include <limits>

struct Bot25 {
 TankAI351 ai;
 ChatEvents350::Counters chatEvents{};
 unsigned tankContacts=0;
 unsigned nameIndex=0;
 TankPhysics23 body;
 Combat24 gun;
 float aim=0,elevation=0,avoid=0;
 int hp=1000,maxHP=1000;
 bool spawned=false,ally=false;
 Modules295 modules;
 Spot295 spot;
 float wreckAge=0;
 unsigned spotShots=0;
 bool seesPlayer=false;
 float knownX=0,knownZ=0;
 int target=-2;
};
struct Bots25 {
 static constexpr unsigned Count=19;
 static constexpr int TrainingHP=500,TrainingDamage=75;
 static constexpr float TrainingReload=5.5f;
 std::array<Bot25,Count> bots{};
 Navigation351 navigation;
 float aiClock=0;unsigned thinkCursor=0,visionCursor=0,trackingCursor=0,visionChecks=0,maxVisionChecks=0,fireSafetyBlocks=0;
 const VehicleSpec320* vehicle=nullptr;
 const BattlePlan350* plan=nullptr;
 bool training=true;
 Armor291::Stats outgoing,incoming;
 Modules295 playerModules;
 Aim295 aimState;
 Spot295 playerSpot;
 float spotClock=0,playerWreckAge=0;
 unsigned playerSpotShots=0;
 bool playerDetected=false;
 unsigned moduleEvents=0;
 int playerHP=1000;
 unsigned playerHits=0,botHits=0,dead=0,playerKills=0,playerDamage=0,friendlyFire=0,scan=0,spotScan=0;
 void configure(const BattlePlan350& value){plan=&value;
 }
 void assignNames(uint32_t){if(plan)for(unsigned i=0;i<Count;++i)bots[i].nameIndex=plan->roster[i+1].name;
 }
 static const char* nickname(const Bot25& b){return BotNames316::name(b.nameIndex);
 }
 static float angle(float a){return std::remainder(a,6.2831853f);
 }
 static float distance2(float x,float z,const TankPhysics23& b){float dx=x-b.x,dz=z-b.z;
 return dx*dx+dz*dz;
 }
 static bool inside(RVec p,const TankPhysics23& b){float dx=p.x-b.x,dz=p.z-b.z,c=std::cos(b.yaw),s=std::sin(b.yaw);
 return p.y>=b.y-.1f&&p.y<=b.y+b.bodyHeight()&&std::abs(dx*c-dz*s)<=b.hx()&&std::abs(dx*s+dz*c)<=b.hz();
 }
 unsigned living(bool allies)const{unsigned n=allies&&playerHP>0?1:0;
 for(const auto& b:bots)n+=b.spawned&&b.hp>0&&b.ally==allies;
 return n;
 }
 unsigned total(bool allies)const{unsigned n=allies?1:0;
 for(const auto& b:bots)n+=b.spawned&&b.ally==allies;
 return n;
 }
 static float spacing(const TankPhysics23& a,const TankPhysics23& b){return std::max(a.hx(),a.hz())+std::max(b.hx(),b.hz())+.6f;
 }
 bool occupied(float x,float z,const TankPhysics23& player,int ignore=-1)const{
  const auto& candidate=ignore>=0?bots[unsigned(ignore)].body:player;
  float radius=spacing(candidate,player);
  if(distance2(x,z,player)<radius*radius)return true;
  for(unsigned i=0;i<Count;++i)if(int(i)!=ignore&&bots[i].spawned){radius=spacing(candidate,bots[i].body);
  if(distance2(x,z,bots[i].body)<radius*radius)return true;
  }return false;
 }
 bool blocksPlayer(float x,float z)const{for(const auto& b:bots)if(b.spawned){float r=(vehicle?std::max(vehicle->halfX,vehicle->halfZ):3.f)+std::max(b.body.hx(),b.body.hz())+.6f;
 if(distance2(x,z,b.body)<r*r)return true;
 }return false;
 }
 static bool touching(const TankPhysics23& a,const TankPhysics23& b){CollisionBox23 box{b.x,b.z,b.y-.08f,b.y+b.bodyHeight(),b.hx()+.08f,b.hz()+.08f,std::cos(b.yaw),-std::sin(b.yaw)};return CollisionWorld23::overlap(box,a.x,a.z,a.y,a.yaw,a.hx()+.08f,a.hz()+.08f,a.bodyHeight());}
 bool contacts(const TankPhysics23& candidate,const TankPhysics23& player,int ignore=-1)const{
  if(ignore>=0&&touching(candidate,player))return true;
  for(unsigned i=0;i<Count;++i)if(int(i)!=ignore&&bots[i].spawned&&touching(candidate,bots[i].body))return true;
  return false;
 }
 bool blocksPlayer(const TankPhysics23& player)const{return contacts(player,player);}
 template<class Height> unsigned spawn(Height height,const CollisionWorld23& world,const TankPhysics23& player,bool trainingMode=false){
  navigation=Navigation351{};aiClock=0;thinkCursor=visionCursor=trackingCursor=visionChecks=maxVisionChecks=fireSafetyBlocks=0;
  training=trainingMode;
  vehicle=player.spec;
  playerHP=int(vehicle?vehicle->hp:1000);
  unsigned count=0;
  if(!plan||!plan->ready)return 0;
  for(unsigned i=0;i<Count;++i){auto& b=bots[i];
  b=Bot25{};
  if(i+1>=plan->count())continue;
  const auto& entry=plan->roster[i+1];
  const auto& spec=plan->spec(i+1);
  b.ally=entry.ally;
  b.nameIndex=entry.name;
  b.body.spec=&spec;
  b.hp=b.maxHP=int(spec.hp);
  b.gun.reloadSeconds=spec.reload;
  b.gun.shotSpeed=spec.ammo[spec.firstShell()].speed;
  b.gun.shotGravity=spec.ammo[spec.firstShell()].gravity;
  b.gun.repeatTrigger=true;
  b.gun.clipSize=spec.clipCount;
  b.gun.clipInterval=spec.clipInterval;
  auto shell=spec.ammo[spec.firstShell()];
  b.gun.shotDamage=shell.damage;
  b.gun.shotPenetration=shell.pen;
  b.gun.shotHE=shell.kind==2;
  b.gun.shotRange=shell.range;
   const auto* points=b.ally?MapSpace356::team1():MapSpace356::team2();
   unsigned first=b.ally?i+1:i+1-plan->teamSize;
   for(unsigned j=0;j<MapSpace356::points();++j){auto q=points[(first+j)%MapSpace356::points()];
   float h,p,r;
   if(occupied(q.x,q.z,player,int(i))||!b.body.pose(height,q.x,q.z,q.yaw,h,p,r)||std::abs(p)>.3f||std::abs(r)>.3f||b.body.blocked(world,q.x,q.z,h,q.yaw))continue;
   b.body.x=q.x;
   b.body.z=q.z;
   b.body.y=h;
   b.body.yaw=q.yaw;
   b.body.tilt=p;
   b.body.roll=r;
   b.spawned=true;
   ++count;
   break;
   }
   const auto& destination=b.ally?MapSpace356::team2()[MapSpace356::points()/2]:MapSpace356::team1()[MapSpace356::points()/2];
   b.knownX=destination.x;
   b.knownZ=destination.z;
   b.ai.goalX=b.knownX;b.ai.goalZ=b.knownZ;b.ai.hasGoal=true;b.ai.lastX=b.body.x;b.ai.lastZ=b.body.z;b.ai.nextThink=float(i)*.025f;
  }
  return count;
 }
 bool hitWreck(RVec p)const{for(const auto& b:bots)if(b.spawned&&b.hp<=0&&inside(p,b.body))return true;
 return false;
 }
 void apply(Bot25& b,const Armor291::Result& hit){if(!hit.damage)return;
 bool hadTrack=b.modules.track>0;
 ++b.chatEvents[ChatEvents350::Damage];
 b.modules.damage(hit);
 if(!hadTrack&&b.modules.track>0)++b.chatEvents[ChatEvents350::Track];
 ++moduleEvents;
 b.hp=std::max(0,b.hp-hit.damage);
 if(!b.hp){++b.chatEvents[ChatEvents350::Death];if(!b.ally)++dead;}
 }
 bool hitBot(RVec p,RVec velocity,int damage=250,float penetration=120,bool he=false){
  for(auto& b:bots)if(b.spawned&&inside(p,b.body)){if(b.hp<=0)return true;
  auto hit=Armor291::resolve(p,velocity,b.body,damage,false,penetration,he);
  if(!b.ally){callSupport(unsigned(&b-bots.data()));outgoing.add(hit);}
  if(hit.damage){if(b.ally)++friendlyFire;
  else {++playerHits;
  playerDamage+=unsigned(std::min(b.hp,hit.damage));
  }apply(b,hit);
  if(!b.ally&&!b.hp)++playerKills;
  }return true;
  }return false;
 }
 bool hitBot(RVec p){return hitBot(p,{0,0,160});
 }
 bool hitPlayer(RVec p,const TankPhysics23& player,RVec velocity){if(playerHP<=0||!inside(p,player))return false;
 auto hit=Armor291::resolve(p,velocity,player,150,true);
 incoming.add(hit);
 playerHP=std::max(0,playerHP-hit.damage);
 return true;
 }
 bool hitPlayer(RVec p,const TankPhysics23& player){return hitPlayer(p,player,{0,0,160});
 }
 bool botContact(RVec p,RVec velocity,const TankPhysics23& player,unsigned shooter,int damage,float pen,bool he){
  if(playerHP>0&&inside(p,player)){auto hit=Armor291::resolve(p,velocity,player,damage,true,pen,he);
  ++bots[shooter].tankContacts;
  if(!bots[shooter].ally){if(hit.damage)++bots[shooter].chatEvents[ChatEvents350::Penetration];else ++bots[shooter].chatEvents[ChatEvents350::Bounce];}
  incoming.add(hit);
  if(hit.damage){playerModules.damage(hit);
  ++moduleEvents;
  ++botHits;
  playerHP=std::max(0,playerHP-hit.damage);
  if(!playerHP&&!bots[shooter].ally)++bots[shooter].chatEvents[ChatEvents350::Kill];
  }return true;
  }
  for(unsigned i=0;i<Count;++i){auto& b=bots[i];
  if(i==shooter||!b.spawned||!inside(p,b.body))continue;
  ++bots[shooter].tankContacts;
  if(b.hp>0){auto hit=Armor291::resolve(p,velocity,b.body,damage,false,pen,he);
   bool enemy=b.ally!=bots[shooter].ally;
   if(enemy)callSupport(i);
   if(enemy)++bots[shooter].chatEvents[hit.damage?ChatEvents350::Penetration:ChatEvents350::Bounce];
   apply(b,hit);
   if(enemy&&!b.hp)++bots[shooter].chatEvents[ChatEvents350::Kill];
  }
  return true;
  }return false;
 }
 template<class Height> static bool clearShot(const CollisionWorld23& world,Height height,RVec a,RVec b){float dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z;
 unsigned steps=std::max(1u,unsigned(std::ceil(std::sqrt(dx*dx+dy*dy+dz*dz))));
 for(unsigned i=1;i<steps;++i){float t=float(i)/steps,h=0,x=a.x+dx*t,y=a.y+dy*t,z=a.z+dz*t;
 if(world.point(x,y,z)>=0||(height(x,z,h)&&h>y))return false;
 }return true;
 }
 #include "BotTactics351.inl"
 template<class Height> void tickBattle(Height height,const CollisionWorld23& world,const TankPhysics23& player,float dt,unsigned shots){
  if(!std::isfinite(dt)||dt<=0)return;
  dt=std::clamp(dt,0.f,.1f);
  playerModules.tick(dt);
  playerSpot.tick(dt,shots!=playerSpotShots);
  playerSpotShots=shots;
  if(playerHP<=0)playerWreckAge+=dt;
  for(auto& b:bots){if(!b.spawned)continue;
  b.modules.tick(dt);
  b.spot.tick(dt,b.gun.shots!=b.spotShots);
  b.spotShots=b.gun.shots;
  if(b.hp<=0)b.wreckAge+=dt;
  }
  aiClock+=dt;visionChecks=0;
  // Two selected-target checks and six discovery checks per simulation frame.
  // Discovery sweeps all enemy pairs, rather than repeatedly testing only the
  // closest tank hidden behind a wall.
  for(unsigned work=0;work<2;++work){unsigned k=trackingCursor++%Count;if(bots[k].spawned&&bots[k].hp>0&&bots[k].target!=-2)scanContact(height,world,player,k,bots[k].target);}
  for(unsigned work=0;work<6;++work){for(unsigned skip=0;skip<Count*20;++skip){unsigned pair=visionCursor++%(Count*20),k=pair/20;int target=int(pair%20)-1;if(validEnemy(k,target)){scanContact(height,world,player,k,target);break;}}}
  maxVisionChecks=std::max(maxVisionChecks,visionChecks);
  for(unsigned work=0;work<2;++work){auto& b=bots[spotScan++%Count];
  if(b.spawned&&!b.ally&&b.hp>0&&playerHP>0&&Spot295::detect(world,height,player,b.body,b.spot.fireFor>0))b.spot.visibleFor=10;
  }
  playerDetected=false;
  for(const auto& b:bots)playerDetected|=b.spawned&&!b.ally&&b.hp>0&&b.seesPlayer&&b.target==-1;
 }
 static float elevation(float speed,float gravity,float distance,float dy){float square=speed*speed;
 float discriminant=square*square-gravity*(gravity*distance*distance+2*dy*square);
 return discriminant>=0?std::atan2(square-std::sqrt(discriminant),gravity*std::max(1.f,distance)):.75f;
 }
 template<class Height,class Muzzle> void step(Height height,CollisionWorld23& world,const TankPhysics23& player,float dt,Muzzle muzzle){
  if(!std::isfinite(dt)||dt<=0||!navigation.ready)return;
  dt=std::clamp(dt,0.f,.1f);playerProxyForAI=player;
  for(unsigned work=0;work<2;++work){unsigned k=thinkCursor++%Count;if(bots[k].spawned&&bots[k].hp>0&&aiClock>=bots[k].ai.nextThink&&aiClock>=bots[k].ai.recoverUntil)thinkAI(height,world,k);}
  navigation.advance([&](unsigned i)->Navigation351::Agent&{return bots[i].ai.nav;},[&](unsigned i){return bots[i].spawned&&bots[i].hp>0;});
  for(unsigned k=0;k<Count;++k){auto& b=bots[k];
  if(!b.spawned)continue;
  bool alive=b.hp>0;const auto& spec=*b.body.spec;
  float tx=b.knownX,tz=b.knownZ,ty=b.body.y+1;
  if(b.target!=-2){auto& m=b.ai.memory[unsigned(b.target+1)];b.seesPlayer=validEnemy(k,b.target)&&m.visible&&aiClock-m.direct<.8f;
   float lead=b.seesPlayer?std::clamp(std::hypot(m.x-b.body.x,m.z-b.body.z)/std::max(1.f,b.gun.shotSpeed)+aiClock-m.direct,0.f,1.2f):0;
   tx=m.x+std::sin(m.yaw)*m.speed*lead;tz=m.z+std::cos(m.yaw)*m.speed*lead;ty=m.y+1.2f;
  }else b.seesPlayer=false;
  if(alive){float move=0,turn=0;driveAI(k,player,dt,move,turn);auto old=b.body;
   b.body.step(height,world,move*b.modules.drive(),turn*b.modules.traverse(),dt);
   if(contacts(b.body,player,int(k))){b.body=old;b.body.speed=0;b.ai.stuck+=dt;}
  }
  float wanted=angle(std::atan2(tx-b.body.x,tz-b.body.z)-b.body.yaw);
  if(alive){b.aim=angle(b.aim+std::clamp(angle(wanted-b.aim),-dt*spec.yawRate*b.modules.aim(),dt*spec.yawRate*b.modules.aim()));if(spec.yawMax-spec.yawMin<6.28f)b.aim=std::clamp(b.aim,spec.yawMin,spec.yawMax);}
   RVec origin{},direction{};
   bool valid=alive&&muzzle(b,origin,direction);
   float range=std::hypot(tx-origin.x,tz-origin.z);
   float desired=elevation(b.gun.shotSpeed,b.gun.shotGravity,range,ty-origin.y)+b.body.tilt;
   desired=std::clamp(desired,spec.pitchMin,spec.pitchMax);
   b.elevation=TankPhysics23::approach(b.elevation,desired,dt*spec.pitchRate*b.modules.aim());
   if(valid)valid=muzzle(b,origin,direction);
   bool aligned=std::abs(angle(wanted-b.aim))<.035f&&std::abs(b.elevation-desired)<.025f;
   bool trigger=valid&&b.seesPlayer&&aligned&&range<=std::min(445.f,b.gun.shotRange)&&b.gun.reload<=dt;
   if(trigger){RVec breech{b.body.x,origin.y,b.body.z};if(friendlySegment(breech,origin,k,player)){trigger=false;++fireSafetyBlocks;}else if(!Navigation351::solidLine(world,breech,origin))trigger=false;}
   if(trigger){float flight=range/std::max(1.f,b.gun.shotSpeed*std::cos(desired));RVec previous=origin;
   for(unsigned sample=1;sample<=24;++sample){float t=flight*sample/24,x=origin.x+direction.x*b.gun.shotSpeed*t,y=origin.y+direction.y*b.gun.shotSpeed*t-.5f*b.gun.shotGravity*t*t,z=origin.z+direction.z*b.gun.shotSpeed*t,h=0;
   RVec point{x,y,z};
   if(friendlySegment(previous,point,k,player)){trigger=false;++fireSafetyBlocks;break;}
   if(!Navigation351::solidLine(world,previous,point)||world.point(x,y,z)>=0||(height(x,z,h)&&h>y)){trigger=false;break;}
   previous=point;
   }}
   b.gun.reloadSeconds=b.modules.reload(spec.reload);
   unsigned before=b.gun.shots,finished=b.gun.finishedShots,contacts=b.tankContacts;
   b.gun.stepTarget(world,height,trigger,origin,direction,valid,dt,[&](RVec p){return botContact(p,b.gun.v,player,k,int(b.gun.contactDamage),b.gun.contactPenetration,b.gun.contactHE);});
   b.chatEvents[ChatEvents350::Miss]+=(b.gun.finishedShots-finished)-(b.tankContacts-contacts);
   if(b.gun.shots!=before)b.body.shotImpulse(b.aim);
  }
 }
};
