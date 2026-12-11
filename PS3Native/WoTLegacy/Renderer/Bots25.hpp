#pragma once
#include "VehicleSpec320.hpp"
#if WOT_TEAMS350
#include "Teams350.hpp"
#else
#include "Combat24.hpp"
#include <array>
#include "Armor291.hpp"
#include "Battle295.hpp"
#if WOT_BLOCK316
#include "BotNames316.hpp"
#endif
struct Bot25 { unsigned nameIndex=0; TankPhysics23 body; Combat24 gun; float aim=0,elevation=0,avoid=0; int hp=1000,maxHP=1000; bool spawned=false,ally=false; Modules295 modules; Spot295 spot; float wreckAge=0; unsigned spotShots=0; bool seesPlayer=false; float knownX=0,knownZ=0; };
struct Bots25 {
 static constexpr unsigned Count=3;
 std::array<Bot25,Count> bots{};
 const VehicleSpec320* vehicle=nullptr;
 unsigned living(bool allies)const{unsigned n=allies&&playerHP>0?1:0;for(const auto& b:bots)n+=b.spawned&&b.hp>0&&b.ally==allies;return n;}
 unsigned total(bool allies)const{return allies?1:Count;}
 bool training=false;
 static constexpr int TrainingHP=500, TrainingDamage=75;
 static constexpr float TrainingReload=5.5f;
 Armor291::Stats outgoing,incoming;
 Modules295 playerModules; Aim295 aimState; Spot295 playerSpot; float spotClock=0,playerWreckAge=0; unsigned playerSpotShots=0; bool playerDetected=false; unsigned moduleEvents=0;
 int playerHP=1000; unsigned playerHits=0,botHits=0,dead=0,playerDamage=0;
 void assignNames(uint32_t seed){
#if WOT_BLOCK316
  std::array<unsigned,BotNames316::Count> pool{};for(unsigned i=0;i<pool.size();++i)pool[i]=i;
  uint32_t rng=seed?seed:0x316192u;for(unsigned i=unsigned(pool.size())-1;i>0;--i){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;std::swap(pool[i],pool[rng%(i+1)]);}for(unsigned i=0;i<Count;++i)bots[i].nameIndex=pool[i];
#else
  (void)seed;
#endif
 }
 static const char* nickname(const Bot25& b){
#if WOT_BLOCK316
  return BotNames316::name(b.nameIndex);
#else
  (void)b;return "Bot";
#endif
 }
 static float angle(float a){return std::remainder(a,6.2831853f);}
 static float distance2(float x,float z,const TankPhysics23& b){float dx=x-b.x,dz=z-b.z;return dx*dx+dz*dz;}
 static bool inside(RVec p,const TankPhysics23& b){float dx=p.x-b.x,dz=p.z-b.z,c=std::cos(b.yaw),s=std::sin(b.yaw);return p.y>=b.y-.1f&&p.y<=b.y+b.bodyHeight()&&std::abs(dx*c-dz*s)<=b.hx()&&std::abs(dx*s+dz*c)<=b.hz();}
 bool occupied(float x,float z,const TankPhysics23& player,int ignore=-1)const{if(distance2(x,z,player)<49.f)return true;for(unsigned i=0;i<Count;i++)if(int(i)!=ignore&&bots[i].spawned&&(bots[i].hp>0||WOT_BATTLE295)&&distance2(x,z,bots[i].body)<49.f)return true;return false;}
 bool blocksPlayer(float x,float z)const{for(const auto& b:bots)if(b.spawned&&(b.hp>0||WOT_BATTLE295)&&distance2(x,z,b.body)<49.f)return true;return false;}
 template<class Height> unsigned spawn(Height height,const CollisionWorld23& w,const TankPhysics23& player,bool trainingMode=false){training=trainingMode;vehicle=player.spec;if(vehicle)playerHP=int(vehicle->hp);unsigned n=0;for(unsigned k=0;k<Count;k++){auto& b=bots[k];b=Bot25{};if(training){b.hp=TrainingHP;b.gun.reloadSeconds=TrainingReload;b.gun.reload=1.5f+1.5f*k;}b.body.spec=vehicle;if(vehicle){b.hp=b.maxHP=int(vehicle->hp);b.gun.reloadSeconds=vehicle->reload;auto shell=vehicle->ammo[vehicle->firstShell()];b.gun.shotSpeed=shell.speed;b.gun.shotGravity=shell.gravity;}else b.maxHP=training?TrainingHP:1000;if(WOT_BLOCK316){
#if WOT_BLOCK316
 const auto* points=BattleData316::team2();for(unsigned j=0;j<BattleData316::Count&&!b.spawned;++j){auto q=points[(k*BattleData316::Count/Count+j)%BattleData316::Count];float h,p,r;if(occupied(q.x,q.z,player)||!b.body.pose(height,q.x,q.z,q.yaw,h,p,r)||std::abs(p)>.3f||std::abs(r)>.3f||b.body.blocked(w,q.x,q.z,h,q.yaw))continue;b.body.x=q.x;b.body.z=q.z;b.body.y=h;b.body.yaw=q.yaw;b.body.tilt=p;b.body.roll=r;b.knownX=player.x;b.knownZ=player.z;b.spawned=true;++n;}
#endif
 }else for(int ring=0;ring<7&&!b.spawned;ring++)for(int j=0;j<24&&!b.spawned;j++){float a=(float(k)*8+j)*.2617994f,r=(training?65.f:48.f)+ring*8.f,x=player.x+std::sin(a)*r,z=player.z+std::cos(a)*r,y,p,roll;float yaw=angle(a+3.14159265f);if(occupied(x,z,player)||!b.body.pose(height,x,z,yaw,y,p,roll)||std::abs(p)>.28f||std::abs(roll)>.25f||w.blocked(x,z,y,yaw))continue;b.body.x=x;b.body.z=z;b.body.y=y;b.body.yaw=yaw;b.body.tilt=p;b.body.roll=roll;b.knownX=player.x;b.knownZ=player.z;b.spawned=true;++n;}}return n;}
 bool hitWreck(RVec p)const{if(WOT_BATTLE295)for(const auto& b:bots)if(b.spawned&&b.hp<=0&&inside(p,b.body))return true;return false;}
 bool hitBot(RVec p){for(auto& b:bots)if(b.spawned&&b.hp>0&&inside(p,b.body)){b.hp=std::max(0,b.hp-250);++playerHits;if(!b.hp)++dead;return true;}return false;}
 bool hitPlayer(RVec p,const TankPhysics23& player){if(playerHP>0&&inside(p,player)){playerHP=std::max(0,playerHP-(training?TrainingDamage:150));++botHits;return true;}return false;}
 // Contact returns true even for non-penetrating shots, terminating the projectile.
 bool hitBot(RVec p,RVec v,int damage=250,float penetration=120,bool highExplosive=false){if(!WOT_ARMOR291)return hitBot(p);if(hitWreck(p))return true;for(auto& b:bots)if(b.spawned&&b.hp>0&&inside(p,b.body)){auto r=Armor291::resolve(p,v,b.body,damage,false,penetration,highExplosive);outgoing.add(r);if(r.damage){if(WOT_BATTLE295){b.modules.damage(r);++moduleEvents;}b.hp=std::max(0,b.hp-r.damage);++playerHits;if(!b.hp)++dead;}return true;}return false;}
 bool hitPlayer(RVec p,const TankPhysics23& player,RVec v){if(!WOT_ARMOR291)return hitPlayer(p,player);if(playerHP>0&&inside(p,player)){auto shell=player.spec?player.spec->ammo[player.spec->firstShell()]:VehicleSpec320::Shell{};auto r=Armor291::resolve(p,v,player,player.spec?int(shell.damage):(training?TrainingDamage:150),true,player.spec?shell.pen:120,player.spec&&shell.kind==2);incoming.add(r);if(r.damage){if(WOT_BATTLE295){playerModules.damage(r);++moduleEvents;}playerHP=std::max(0,playerHP-r.damage);++botHits;}return true;}return false;}
 template<class Height> void tickBattle(Height height,const CollisionWorld23& w,const TankPhysics23& player,float dt,unsigned shots){
  if(!WOT_BATTLE295)return;dt=std::clamp(dt,0.f,.1f);playerModules.tick(dt);playerSpot.tick(dt,shots!=playerSpotShots);playerSpotShots=shots;if(playerHP<=0)playerWreckAge+=dt;spotClock-=dt;bool scan=spotClock<=0;if(scan){spotClock=.2f;playerDetected=false;}for(auto& b:bots){if(!b.spawned)continue;b.modules.tick(dt);b.spot.tick(dt,b.gun.shots!=b.spotShots);b.spotShots=b.gun.shots;if(b.hp<=0){b.wreckAge+=dt;continue;}if(scan){if(Spot295::detect(w,height,player,b.body,b.spot.fireFor>0))b.spot.visibleFor=WOT_BLOCK316?10.f:3.f;b.seesPlayer=Spot295::detect(w,height,b.body,player,playerSpot.fireFor>0);if(b.seesPlayer){b.knownX=player.x;b.knownZ=player.z;}playerDetected|=b.seesPlayer;}}
 }
 template<class Height> static bool clearShot(const CollisionWorld23& w,Height height,RVec a,RVec b){float dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z;int n=std::max(1,int(std::ceil(std::sqrt(dx*dx+dy*dy+dz*dz)/1.f)));for(int i=1;i<n;i++){float t=float(i)/n,x=a.x+dx*t,y=a.y+dy*t,z=a.z+dz*t,h=0;if(w.point(x,y,z)>=0||(height(x,z,h)&&y<h))return false;}return true;}
 template<class Height,class Muzzle> void step(Height height,CollisionWorld23& w,const TankPhysics23& player,float dt,Muzzle muzzle){dt=std::max(0.f,std::min(.1f,dt));for(unsigned k=0;k<Count;k++){auto& b=bots[k];if(!b.spawned)continue;bool alive=b.hp>0&&playerHP>0;float targetX=WOT_BATTLE295&&!b.seesPlayer?b.knownX:player.x,targetZ=WOT_BATTLE295&&!b.seesPlayer?b.knownZ:player.z;if(WOT_BATTLE295&&!b.seesPlayer&&distance2(targetX,targetZ,b.body)<100.f){b.knownX=targetX=std::clamp(b.knownX+std::sin(b.body.yaw+1.2f)*35.f,WOT_BLOCK316?-390.f:-490.f,WOT_BLOCK316?390.f:490.f);b.knownZ=targetZ=std::clamp(b.knownZ+std::cos(b.body.yaw+1.2f)*35.f,WOT_BLOCK316?-390.f:-490.f,WOT_BLOCK316?390.f:490.f);}float dx=targetX-b.body.x,dz=targetZ-b.body.z,dist=std::sqrt(dx*dx+dz*dz),heading=std::atan2(dx,dz);if(alive){float err=angle(heading-b.body.yaw);b.avoid=std::max(0.f,b.avoid-dt);float turn=std::clamp(err*1.8f,-1.f,1.f);float move=dist>(WOT_BATTLE295&&!b.seesPlayer?8.f:32.f)&&std::abs(err)<.8f?.68f:0.f;if(b.avoid>0){turn=k%2?1.f:-1.f;move=-.35f;}auto old=b.body;unsigned hits=b.body.hits;if(WOT_BATTLE295&&b.modules.track>0)b.body.speed=0;b.body.step(height,w,move*(WOT_BATTLE295?b.modules.drive():1.f),turn*(WOT_BATTLE295?b.modules.traverse():1.f),dt);if(occupied(b.body.x,b.body.z,player,int(k))){b.body=old;b.body.speed=0;b.avoid=1.3f;}else if(b.body.hits!=hits&&move>0)b.avoid=1.3f;dx=targetX-b.body.x;dz=targetZ-b.body.z;dist=std::sqrt(dx*dx+dz*dz);heading=std::atan2(dx,dz);float rel=angle(heading-b.body.yaw);b.aim=angle(b.aim+std::clamp(angle(rel-b.aim),-dt*(vehicle?vehicle->yawRate:1.f)*(WOT_BATTLE295?b.modules.aim():1.f),dt*(vehicle?vehicle->yawRate:1.f)*(WOT_BATTLE295?b.modules.aim():1.f)));if(vehicle&&vehicle->yawMax-vehicle->yawMin<6.28f)b.aim=std::clamp(b.aim,vehicle->yawMin,vehicle->yawMax);float desired=std::clamp(std::atan2((WOT_BATTLE295&&!b.seesPlayer?b.body.y:player.y)+1.2f-(b.body.y+1.6f)+.5f*b.gun.shotGravity*(dist/b.gun.shotSpeed)*(dist/b.gun.shotSpeed),std::max(1.f,dist))+b.body.tilt,vehicle?vehicle->pitchMin:-.3f,vehicle?vehicle->pitchMax:.5f);b.elevation=TankPhysics23::approach(b.elevation,desired,dt*(vehicle?vehicle->pitchRate:1.f));}
 RVec origin{},direction{};bool valid=alive&&muzzle(b,origin,direction);RVec target{player.x,player.y+1.2f,player.z};float tx=target.x-origin.x,tz=target.z-origin.z,ty=target.y-origin.y;float horizontal=std::sqrt(tx*tx+tz*tz),len=std::max(.01f,std::sqrt(tx*tx+ty*ty+tz*tz));bool aligned=(tx*direction.x+ty*direction.y+tz*direction.z)/len>.995f;if(WOT_BATTLE295)b.gun.reloadSeconds=b.modules.reload(vehicle?vehicle->reload:training?TrainingReload:3.f);bool trigger=valid&&(!WOT_BATTLE295||b.seesPlayer)&&horizontal<95.f&&aligned&&!b.gun.previous&&b.gun.reload<=0&&clearShot(w,height,origin,target);unsigned beforeShots=b.gun.shots;b.gun.stepTarget(w,height,trigger,origin,direction,valid,dt,[&](RVec p){return hitWreck(p)||hitPlayer(p,player,b.gun.v);});if(WOT_BLOCK316&&b.gun.shots!=beforeShots)b.body.shotImpulse(b.aim);}}
};

#endif
