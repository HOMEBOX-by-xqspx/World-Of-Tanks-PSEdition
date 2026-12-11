#include "Bots25.hpp"
#include "Session27.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

static bool flat(float,float,float& h){h=0;return true;}
static void actor(Bots25& bots,unsigned i,float x,float z,bool ally=true){auto& b=bots.bots[i];b=Bot25{};b.spawned=true;b.ally=ally;b.hp=b.maxHP=1000;b.body.spec=&VehicleCatalog320::get(0);b.body.x=x;b.body.z=z;b.body.y=.08f;b.gun.shotDamage=10;b.gun.shotPenetration=120;b.gun.shotSpeed=792;b.gun.reloadSeconds=1;b.gun.repeatTrigger=true;b.knownX=x;b.knownZ=z;b.ai.lastX=x;b.ai.lastZ=z;}
static void memory(Bots25& bots,unsigned who,int target,float x,float z,bool visible=true){bots.bots[who].ai.memory[unsigned(target+1)]={x,z,.08f,0,0,bots.aiClock,bots.aiClock,1000,true,visible};}
static bool noMuzzle(const Bot25&,RVec&,RVec&){return false;}
static bool muzzle(const Bot25& b,RVec& p,RVec& d){float yaw=b.body.yaw+b.aim;p={b.body.x+std::sin(yaw)*4,b.body.y+1.4f,b.body.z+std::cos(yaw)*4};d={std::sin(yaw)*std::cos(b.elevation),std::sin(b.elevation),std::cos(yaw)*std::cos(b.elevation)};return true;}
int main(int argc,char** argv){
 assert(argc==2);auto tmp=std::filesystem::path(argv[1]),root=tmp.parent_path().parent_path();
 CollisionWorld23 u;u.add({0,-30,-2,8,32,2,1,0});u.add({-30,0,-2,8,2,32,1,0});u.add({30,0,-2,8,2,32,1,0});Navigation351 nav;assert(nav.prepare(flat,u));assert(nav.bytes()<=768*1024);
 std::array<Navigation351::Agent,19> agents{};TankPhysics23 body;body.spec=&VehicleCatalog320::get(0);body.y=.08f;assert(nav.request(agents[0],body,0,-80));unsigned frames=0;
 while(agents[0].pending&&frames++<5000){nav.advance([&](unsigned i)->Navigation351::Agent&{return agents[i];},[](unsigned i){return i==0;});assert(nav.lastExpanded<=96);}
 assert(!agents[0].failed&&agents[0].count>2);bool exit=false;for(unsigned i=0;i<agents[0].count;++i){auto n=agents[0].path[i];exit|=Navigation351::z(n)>35;assert(!body.blocked(u,Navigation351::x(n),Navigation351::z(n),nav.cells[n].height,0));}assert(exit);
 TankPhysics23 player;player.x=300;player.z=300;
 for(unsigned fps:{30u,60u}){ Bots25 driving;actor(driving,0,0,0);assert(driving.prepareNavigation(flat,u));driving.bots[0].ai.nav=agents[0];driving.bots[0].body.yaw=3.14159265f;driving.bots[0].knownX=driving.bots[0].ai.goalX=0;driving.bots[0].knownZ=driving.bots[0].ai.goalZ=-80;driving.bots[0].ai.hasGoal=true;float closest=1000,maxZ=0;
 for(unsigned i=0;i<150*fps&&closest>11;++i){driving.step(flat,u,player,1.f/fps,noMuzzle);driving.tickBattle(flat,u,player,1.f/fps,0);const auto& b=driving.bots[0];closest=std::min(closest,std::hypot(b.body.x,b.body.z+80));maxZ=std::max(maxZ,b.body.z);assert(!b.body.blocked(u,b.body.x,b.body.z,b.body.y,b.body.yaw));}
 if(closest>=11)std::cerr<<"U drive failed closest="<<closest<<" position="<<driving.bots[0].body.x<<","<<driving.bots[0].body.z<<" recovery="<<driving.bots[0].ai.recoveries<<"\n";
 assert(closest<11&&maxZ>35);}
 std::cout<<"PASS ai351 U trap: incremental path and real differential tank physics exit opening, route around wall and reach destination without collision\n";
 CollisionWorld23 gap;gap.add({-204,0,-2,10,198,2,1,0});gap.add({204,0,-2,10,198,2,1,0});Navigation351 gate;assert(gate.prepare(flat,gap));auto small=VehicleCatalog320::get(0),large=small;small.halfX=1;small.halfZ=2;large.halfX=3;large.halfZ=5;body.spec=&small;body.x=0;body.z=-50;Navigation351::Agent a;assert(gate.request(a,body,0,50));body.spec=&large;assert(!gate.request(a,body,0,50));assert(gate.owner<0);
 CollisionWorld23 corner;corner.add({3,3,-2,10,.3f,.3f,1,0});Navigation351 corners;assert(corners.prepare(flat,corner));auto zero=Navigation351::node(0,0);assert(!(corners.cells[zero].links[0]&(1u<<4)));
 Navigation351 cliff;assert(cliff.prepare([](float x,float,float& h){h=x;return true;},corner));assert(cliff.nearest(0,0,0)==Navigation351::None);
 std::cout<<"PASS ai351 clearance: narrow passage by hull class, disconnected goal rejected before A*, diagonal corner cutting and steep terrain rejected\n";
 CollisionWorld23 wall;wall.add({0,0,-2,10,395,2,1,0});Bots25 blind;actor(blind,0,0,50);actor(blind,1,0,-50,false);
 for(unsigned i=0;i<120;++i)blind.tickBattle(flat,wall,player,.1f,0);assert(!blind.bots[0].ai.memory[2].known);
 CollisionWorld23 empty;for(unsigned i=0;i<80;++i)blind.tickBattle(flat,empty,player,.1f,0);assert(blind.bots[0].ai.memory[2].known);float known=blind.bots[0].ai.memory[2].x;blind.bots[1].body.x=100;
 for(unsigned i=0;i<80;++i)blind.tickBattle(flat,wall,player,.1f,0);assert(blind.bots[0].ai.memory[2].x==known&&!blind.bots[0].ai.memory[2].visible);assert(blind.maxVisionChecks<=8);
 assert(blind.prepareNavigation(flat,wall));blind.aiClock+=13;blind.thinkAI(flat,wall,0);assert(blind.bots[0].target==-2);
 std::cout<<"PASS ai351 knowledge: opaque wall prevents discovery, lost contacts keep last position instead of tracking hidden movement, memory expires, at most eight bot vision checks/frame\n";
 Bots25 tactics;actor(tactics,0,0,55);actor(tactics,1,0,-25,false);tactics.playerProxyForAI=player;tactics.bots[0].hp=200;assert(tactics.prepareNavigation(flat,empty));memory(tactics,0,1,0,-25,false);tactics.thinkAI(flat,empty,0);assert(tactics.bots[0].ai.state==TankAI351::Retreat);assert(tactics.bots[0].ai.goalZ>55);
 CollisionWorld23 cover;cover.add({0,30,-2,10,12,2,1,0});assert(tactics.prepareNavigation(flat,cover));memory(tactics,0,1,0,-25,false);tactics.bots[0].ai.cover=false;tactics.bots[0].ai.nextCover=0;tactics.thinkAI(flat,cover,0);auto& coward=tactics.bots[0];assert(coward.ai.cover&&coward.ai.hidden);coward.body.x=coward.ai.coverX;coward.body.z=coward.ai.coverZ;tactics.thinkAI(flat,cover,0);assert(coward.ai.state==TankAI351::HoldCover&&!coward.ai.hasGoal);
 Bots25 stuck;actor(stuck,0,0,0);assert(stuck.prepareNavigation(flat,empty));auto& s=stuck.bots[0];s.ai.nav.pending=false;s.ai.nav.failed=false;s.ai.nav.count=1;s.ai.nav.cursor=0;s.ai.nav.path[0]=Navigation351::node(0,30);s.ai.hasGoal=true;
 for(unsigned i=0;i<30;++i){float move=0,turn=0;stuck.aiClock+=.1f;stuck.driveAI(0,player,.1f,move,turn);}assert(s.ai.recoveries>0&&s.ai.nav.ban!=Navigation351::None);
 Bots25 ranking;actor(ranking,0,-80,0);actor(ranking,1,40,0,false);actor(ranking,2,-80,130,false);CollisionWorld23 split;split.add({0,0,-2,10,2,400,1,0});assert(ranking.prepareNavigation(flat,split));memory(ranking,0,1,40,0,false);memory(ranking,0,2,-80,130,false);ranking.thinkAI(flat,split,0);assert(ranking.bots[0].target==2);
 Bots25 radio;actor(radio,0,0,0);actor(radio,1,0,100,false);actor(radio,2,100,0);radio.scanContact(flat,empty,player,0,1);assert(radio.bots[2].ai.memory[2].known&&!radio.bots[2].ai.memory[2].visible);
 auto fixed=VehicleCatalog320::get(0);fixed.yawMin=-.1f;fixed.yawMax=.1f;radio.bots[0].body.spec=&fixed;radio.bots[0].target=1;radio.bots[0].knownX=80;radio.bots[0].knownZ=0;radio.bots[0].ai.hasGoal=false;radio.bots[0].ai.state=TankAI351::Engage;float move=0,turn=0;radio.driveAI(0,player,.1f,move,turn);assert(turn>0&&move==0);
 std::cout<<"PASS ai351 target/radio/TD: reachable remembered target preferred to isolated closer target, radio never grants firing vision, limited-traverse gun turns hull\n";
 Bots25 flanking;actor(flanking,0,0,90);actor(flanking,1,0,0,false);flanking.playerProxyForAI=player;assert(flanking.prepareNavigation(flat,empty));flanking.bots[0].gun.shotPenetration=10;memory(flanking,0,1,0,0);flanking.thinkAI(flat,empty,0);assert(flanking.bots[0].ai.state==TankAI351::Flank);float flankX=flanking.bots[0].ai.goalX,flankZ=flanking.bots[0].ai.goalZ;flanking.aiClock=.5f;flanking.thinkAI(flat,empty,0);assert(flanking.bots[0].ai.goalX==flankX&&flanking.bots[0].ai.goalZ==flankZ);
 coward.hp=1000;coward.body.x=0;coward.body.z=55;coward.gun.reload=4;coward.ai.cover=false;coward.ai.state=TankAI351::Patrol;coward.ai.nextCover=0;memory(tactics,0,1,0,-25);tactics.thinkAI(flat,cover,0);assert(coward.ai.state==TankAI351::SeekCover&&coward.ai.cover);
 for(unsigned n=0;n<LoadoutData340::Count;++n){TankPhysics23 hull;hull.spec=&LoadoutData340::get(n).spec;assert(std::hypot(hull.hx(),hull.hz())<=Navigation351::radius(Navigation351::size(hull)));assert(hull.bodyHeight()<=Navigation351::ClearanceHeight);}
 std::cout<<"PASS ai351 tactics: low-HP retreat increases separation, real solid cover is selected/held, reload cover, stable flank goal, recovery/replanning and all 1808 hull envelopes\n";
 Bots25 fire;actor(fire,0,0,0);actor(fire,1,0,35);actor(fire,2,0,75,false);fire.bots[2].body.yaw=3.14159265f;assert(fire.prepareNavigation(flat,empty));
 for(unsigned i=0;i<180;++i){fire.step(flat,empty,player,1.f/30,muzzle);fire.tickBattle(flat,empty,player,1.f/30,0);}assert(fire.fireSafetyBlocks>0&&fire.bots[0].gun.shots==0);
 fire.bots[1].body.x=25;for(unsigned i=0;i<150;++i){fire.step(flat,empty,player,1.f/30,muzzle);fire.tickBattle(flat,empty,player,1.f/30,0);}assert(fire.bots[0].gun.shots>0);
 auto expanded=fire.navigation.expanded;float time=fire.aiClock;auto vision=fire.visionCursor;fire.step(flat,empty,player,0,muzzle);fire.tickBattle(flat,empty,player,0,0);assert(fire.navigation.expanded==expanded&&fire.aiClock==time&&fire.visionCursor==vision);
 std::cout<<"PASS ai351 firing: ally in ballistic corridor suppresses fire, moving ally aside enables combat, paused dt stops planner and timers\n";
 // The actual map, models and stock mixed rosters; no mocked collision service.
 unsigned realShots=0,realRecoveries=0,realDetections=0,allyShots=0,enemyShots=0;std::array<unsigned,TankAI351::StateCount> states{};double totalMs=0,maxMs=0;size_t bytes=0;unsigned simFrames=0;
 for(unsigned team:{3u,10u}){BattlePlan350 plan;plan.prepare(0,team,false,35100+team);RsxScene scene;auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();assert(scene.load(dir)&&scene.enablePhysics(dir));std::vector<const VehicleSpec320*> models;for(unsigned i=1;i<plan.count();++i)models.push_back(&plan.spec(i));assert(scene.addTankModels(dir,models));auto height=[&](float x,float z,float& h){return scene.renderHeight(x,z,h);};Bots25 bots;bots.configure(plan);assert(bots.spawn(height,scene.collision,scene.body,true)==plan.count()-1);assert(bots.prepareNavigation(height,scene.collision));bytes=std::max(bytes,bots.navigation.bytes());
  for(unsigned frame=0;frame<3600;++frame){auto begin=std::chrono::steady_clock::now();bots.step(height,scene.collision,scene.body,1.f/30,[&](const Bot25& b,RVec& p,RVec& d){return scene.tankMuzzle(b.body,b.aim,b.elevation,p,d);});bots.tickBattle(height,scene.collision,scene.body,1.f/30,0);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();totalMs+=ms;maxMs=std::max(maxMs,ms);++simFrames;assert(bots.navigation.lastExpanded<=96&&bots.maxVisionChecks<=8);for(const auto& b:bots.bots)if(b.spawned){assert(std::isfinite(b.body.x+b.body.z+b.aim+b.elevation)&&std::abs(b.body.x)<397&&std::abs(b.body.z)<397);if(b.hp>0)++states[unsigned(b.ai.state)];}}
  for(const auto& b:bots.bots)if(b.spawned){realShots+=b.gun.shots;if(b.ally)allyShots+=b.gun.shots;else enemyShots+=b.gun.shots;realDetections+=b.chatEvents[ChatEvents350::Spotted];realRecoveries+=b.ai.recoveries;}
  if(team==3){Combat24 gun;gun.finishedShots=10;Session27::reset(scene,bots,gun,scene.body);assert(bots.navigation.ready&&bots.aiClock==0&&bots.total(true)==3&&bots.total(false)==3);for(const auto& bot:bots.bots)for(const auto& c:bot.ai.memory)assert(!c.known);}

 }
 std::cout<<"PASS ai351 real Murovanka: 3v3/10v10, 120s each, detection_events="<<realDetections<<" shots="<<realShots<<" ally/enemy="<<allyShots<<"/"<<enemyShots<<" recoveries="<<realRecoveries<<" navigation_heap_bytes="<<bytes<<" host_AI_ms_avg="<<totalMs/simFrames<<" max="<<maxMs<<" (not PS3 frame time)\n";
 assert(realShots>0&&allyShots>0&&enemyShots>0&&bytes<=768*1024);
 std::ofstream metrics(tmp/"ai351_metrics.json");metrics<<"{\"navigation_heap_bytes\":"<<bytes<<",\"host_average_ms\":"<<totalMs/simFrames<<",\"host_max_ms\":"<<maxMs<<",\"detection_events\":"<<realDetections<<",\"shots\":"<<realShots<<",\"allied_shots\":"<<allyShots<<",\"enemy_shots\":"<<enemyShots<<",\"recoveries\":"<<realRecoveries<<",\"state_frames\":[";for(unsigned i=0;i<states.size();++i){if(i)metrics<<",";metrics<<states[i];}metrics<<"]}";

}
