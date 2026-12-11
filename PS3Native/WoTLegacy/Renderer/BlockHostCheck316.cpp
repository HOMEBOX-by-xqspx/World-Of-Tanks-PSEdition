#include "BattleUi316.hpp"
#include "SettingsMenu311.hpp"
#include "FramePacer316.hpp"
#include "Loading30.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>

static void layout(const Hud26& h){assert(h.count>0&&h.count<Hud26::MaxQuads);for(unsigned i=0;i<h.count*4;++i){auto v=h.v[i];assert(std::isfinite(v.x)&&std::isfinite(v.y)&&v.x>=-1.001f&&v.x<=1.001f&&v.y>=-1.001f&&v.y<=1.001f&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);}}
static void dump(const std::string& path,const Hud26& h){layout(h);std::ofstream f(path,std::ios::binary);uint32_t n=h.count;f.write((char*)&n,4);f.write((char*)h.v.data(),n*4*sizeof(TankVertex));assert(f);}
int main(int argc,char** argv){
 assert(argc==2);std::string dir=argv[1],path=dir+"/progress.dat";for(auto s:{"",".bak",".tmp",".bak.tmp"})std::remove((path+s).c_str());
 Progress316 p;assert(p.load(path)==Settings311::Defaults&&p.valid()&&p.v[Progress316::AvailableTanks]==1&&p.v[Progress316::ResearchedModules]==1);
 uint32_t id=0;assert(p.reserve(path,id)&&id==1);Progress316 loaded;assert(loaded.load(path)==Settings311::Primary&&loaded.v[Progress316::NextBattle]==2);
 Bots25 bots;bots.training=true;for(auto& b:bots.bots){b.spawned=true;b.hp=500;b.body.z=65;b.spot.visibleFor=3;}Combat24 gun;Round316 round;round.begin(id,bots);gun.shots=3;bots.outgoing.contacts=2;bots.outgoing.penetrations=1;bots.bots[0].hp=0;bots.dead=1;round.observe(bots,gun);round.observe(bots,gun);assert(round.damage==500&&round.shots==3&&round.hits==2&&round.penetrations==1&&round.kills==1);round.finish(Round316::Victory);assert(round.xp>0&&round.credits>0);assert(p.settle(path,round)&&round.settled&&p.v[Progress316::Battles]==1&&p.v[Progress316::Wins]==1&&p.v[Progress316::Damage]==500);
 auto settled=p.encode();assert(p.settle(path,round)&&p.encode()==settled);assert(loaded.load(path)==Settings311::Primary&&loaded.encode()==settled);round.settled=false;assert(loaded.settle(path,round)&&loaded.encode()==settled);
 // Save failure changes neither the current balance nor the round's settled flag.
 assert(p.reserve(path,id)&&id==2);Round316 second;second.begin(id,bots);second.finish(Round316::Defeat);auto before=p.encode();assert(!p.settle(dir+"/missing/progress.dat",second)&&second.saveError&&!second.settled&&p.encode()==before);assert(p.settle(path,second)&&p.v[Progress316::Losses]==1&&p.v[Progress316::Battles]==2);
 assert(p.reserve(path,id));Round316 abandoned;abandoned.begin(id,bots);abandoned.finish(Round316::Abandoned);assert(!abandoned.xp&&!abandoned.credits&&p.settle(path,abandoned)&&p.v[Progress316::Losses]==2);
 auto b=p.encode();for(size_t i=0;i<b.size();++i){auto bad=b;bad[i]^=1;assert(!Progress316::decode(bad,loaded));}
 {FILE* f=std::fopen(path.c_str(),"wb");assert(f);std::fwrite(b.data(),1,8,f);std::fclose(f);}assert(loaded.load(path)==Settings311::Backup&&loaded.valid());{FILE* f=std::fopen((path+".bak").c_str(),"wb");assert(f);std::fclose(f);}assert(loaded.load(path)==Settings311::Defaults);
 assert(Progress316::add(Progress316::Limit,1)==Progress316::Limit);
 std::cout<<"PASS progress: durable reserve, actual damage, outcomes/rewards, idempotent retry/restart, backup, corruption, write errors and bounds\n";

 Session27 session;session.begin();assert(session.grace==10&&!session.combatActive());for(auto& bot:bots.bots)bot.hp=500;float reload=bots.bots[0].gun.reload,x=bots.bots[0].body.x;
 for(int i=0;i<299;++i){assert(!session.combatActive());session.tick(1.f/30,bots);}session.tick(1.f/30,bots);assert(session.grace==0&&session.combatActive()&&bots.bots[0].gun.reload==reload&&bots.bots[0].body.x==x);session.tick(.5f,bots);assert(session.elapsed==.5f);session.mode=Session27::Pause;session.tick(10,bots);assert(session.elapsed==.5f);session.mode=Session27::Battle;session.elapsed=899.9f;session.tick(.2f,bots);assert(session.mode==Session27::Result&&session.timedOut);
 session.begin();for(auto& bot:bots.bots)bot.hp=0;session.tick(.1f,bots);assert(session.mode==Session27::Result&&!session.timedOut);
 // Every focused pause/result action is reachable by D-pad and confirms with X.
 Session27 menus;StickInput pad;menus.begin();pad.start=true;menus.update(pad,false);assert(menus.mode==Session27::Pause&&menus.pauseSelection==0);
 menus.update({},false);pad={};pad.down=true;menus.update(pad,false);assert(menus.pauseSelection==1);menus.update({},false);pad={};pad.cross=true;assert(menus.update(pad,false)==Session27::ShowSettings&&menus.mode==Session27::Pause);
 menus.update({},false);pad={};pad.down=true;menus.update(pad,false);assert(menus.pauseSelection==2);menus.update({},false);pad={};pad.cross=true;assert(menus.update(pad,false)==Session27::Reset&&menus.mode==Session27::Hangar);
 menus.mode=Session27::Result;menus.update({},false);pad={};pad.right=true;menus.update(pad,false);assert(menus.resultSelection==1);menus.update({},false);pad={};pad.cross=true;assert(menus.update(pad,false)==Session27::Reset&&menus.mode==Session27::Hangar);
 menus.mode=Session27::Pause;menus.pauseSelection=0;menus.update({},false);pad={};pad.down=true;menus.update(pad,true);assert(menus.pauseSelection==0);menus.update(pad,false);assert(menus.pauseSelection==0);
 std::cout<<"PASS focused pause/results navigation, confirmation, shortcuts and consumed blocked input\n";
 std::cout<<"PASS 10-second preparation gate, frozen bot state, real timer, paused time, timeout draw and elimination\n";

 FramePacer316 pacer;double t=0;for(int i=0;i<900;++i){assert(pacer.remaining(t)==0);pacer.begin(t);assert(pacer.remaining(t+.01)>.023);t+=FramePacer316::Interval;assert(pacer.remaining(t)<1e-9);}pacer.begin(t);t+=4;assert(pacer.remaining(t)==0);pacer.begin(t);assert(pacer.remaining(t)>.033);assert(pacer.remaining(t+.034)==0);
 std::cout<<"PASS fixed 30 FPS deadlines and no catch-up bursts after a stall\n";

 CollisionWorld23 w;w.add({0,-5,0,10,2,1,1,0});w.types[0]=3;float f=w.cameraFraction(0,2,0,0,4,-9);assert(f>0&&f<.5f);w.destroyed[0]=1;assert(w.cameraFraction(0,2,0,0,4,-9)<1);w.types[0]=2;assert(w.cameraFraction(0,2,0,0,4,-9)==1);w.types[0]=0;w.destroyed[0]=0;assert(w.cameraFraction(10,2,0,10,4,-9)==1);
 RsxScene scene;scene.controls.enabled=true;scene.collision=w;scene.updateCamera312(.033f);assert(scene.controls.cameraDistance<9);scene.collision=CollisionWorld23{};auto distance=scene.controls.cameraDistance;scene.updateCamera312(.033f);assert(scene.controls.cameraDistance>distance&&scene.controls.cameraDistance<=distance+.2f);
 std::cout<<"PASS camera solid OBB clipping, wrecked buildings, vegetation filtering and smooth recovery\n";

 RBatch barrel;barrel.kind=3;barrel.vertices={{0,0,0,0,0},{0,0,4,0,0}};scene.batches.push_back(barrel);RBatch world;world.kind=8;auto matrix=scene.matrix(world,16.f/9);Hud26 hud;session.mode=Session27::Battle;session.grace=0;session.elapsed=91;for(auto& bot:bots.bots){bot.hp=500;bot.body.z=60;bot.body.x=15;bot.spot.visibleFor=3;}round.settled=true;
 BattleUi316::battle(hud,session,scene,bots,gun,round,matrix);dump(dir+"/preview_battle.bin",hud);session.grace=10;BattleUi316::battle(hud,session,scene,bots,gun,round,matrix);layout(hud);session.grace=0;
 bots.playerModules.track=bots.playerModules.engine=bots.playerModules.gun=bots.playerModules.crew=3;bots.playerHP=100;BattleUi316::battle(hud,session,scene,bots,gun,round,matrix);layout(hud);
 BattleUi316::results(hud,round,p);dump(dir+"/preview_results.bin",hud);round.settled=false;BattleUi316::results(hud,round,p);layout(hud);BattleUi316::pause(hud,true);layout(hud);
 SettingsMenu311 menu;Settings311 settings;menu.show(settings,StickInput{});for(unsigned tab=0;tab<3;++tab){menu.tab=tab;menu.compose(hud);layout(hud);}menu.tab=1;menu.compose(hud);dump(dir+"/preview_settings.bin",hud);
 session.mode=Session27::Hangar;session.compose(hud,scene,bots,gun,matrix);BattleUi316::garage(hud,p,true);layout(hud);Loading30 loading;loading.compose(hud,true);layout(hud);assert(hud.v[1].u==1&&hud.v[2].v==1);
 std::cout<<"PASS original-UI layouts/atlas UVs, countdown, modules, results, save error, settings, garage, loading background and native preview exports\n";
}
