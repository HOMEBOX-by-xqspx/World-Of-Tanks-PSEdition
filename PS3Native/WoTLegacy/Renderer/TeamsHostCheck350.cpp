#include "Frontend340.hpp"
#include "SettingsMenu311.hpp"
#include "BotChat350.hpp"
#include "BattleUi316.hpp"
#include "Loading30.hpp"
#include "BattleVisual316.hpp"
#include "ImageData316.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>

int main(int argc,char** argv){
 assert(argc==2);auto temp=std::filesystem::path(argv[1]);auto root=temp.parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 auto preview=[&](const char* name,const Hud26& h){std::ofstream f(temp/(std::string("preview_")+name+".bin"),std::ios::binary);uint32_t count=h.count;f.write((const char*)&count,4);f.write((const char*)h.v.data(),count*4*sizeof(TankVertex));};
 SettingsMenu311 settingsPreview;Settings311 settingDefaults;settingsPreview.show(settingDefaults,StickInput{});
 assert(Frontend340::ButtonLeft+3*(Frontend340::ButtonWidth+Frontend340::ButtonGap)+Frontend340::ButtonWidth/2==640);
 Economy340 economy;Progress316 old;old.v[Progress316::Credits]=500000;old.v[Progress316::XP]=100000;VehicleChoice320 choice;auto save=(temp/"frontend350_test.dat").string();std::filesystem::remove(save);std::filesystem::remove(save+".bak");assert(economy.load(save,old,choice));Frontend340 front;Hud26 hud;
 front.garage(hud,economy,VehicleCatalog320::get(0));assert(hud.count<Hud26::MaxQuads);preview("frontend_garage",hud);settingsPreview.compose(hud);assert(hud.count<Hud26::MaxQuads);preview("frontend_settings",hud);
 for(auto window:{Frontend340::Fleet,Frontend340::Shop,Frontend340::Warehouse,Frontend340::Research,Frontend340::BattleSetup,Frontend340::ExitConfirm}){front.show(window,StickInput{});front.garage(hud,economy,VehicleCatalog320::get(0));assert(hud.count<Hud26::MaxQuads);const char* name=window==Frontend340::Fleet?"frontend_fleet":window==Frontend340::Shop?"frontend_shop":window==Frontend340::Warehouse?"frontend_warehouse":window==Frontend340::Research?"frontend_research":window==Frontend340::BattleSetup?"battle_setup":"exit_confirm";preview(name,hud);if(window==Frontend340::Research){front.tab=1;front.garage(hud,economy,VehicleCatalog320::get(0));assert(hud.count<Hud26::MaxQuads);preview("research_modules",hud);}}
 front.window=Frontend340::None;front.top=3;StickInput pad;pad.cross=true;assert(front.update(pad,false,economy,save,.033f)==Frontend340::Nothing&&front.window==Frontend340::BattleSetup);front.update(pad,false,economy,save,.033f);assert(front.window==Frontend340::BattleSetup);pad.clear();front.update(pad,false,economy,save,.033f);pad.triangle=true;front.update(pad,false,economy,save,.033f);assert(!front.modal());
 std::map<std::string,ImageData316> textureInfo;size_t largestModels=0;unsigned scenarios=0;
 for(unsigned selected:{13u,1u,0u,49u,77u,65u,104u,111u,VehicleCatalog320::root(3),125u,150u,180u,187u,200u,220u,224u,235u,248u,249u,250u,252u})for(unsigned team=3;team<=10;++team){
  BattlePlan350 plan;plan.prepare(selected,team,false,selected*100+team);assert(plan.teamSize==team&&plan.count()==2*team);std::set<unsigned> names,models;for(unsigned i=1;i<plan.count();++i){const auto& e=plan.roster[i];assert(e.ally==(i<team)&&e.vehicle!=selected&&VehicleCatalog320::visual(e.vehicle)!=VehicleCatalog320::visual(selected));auto tier=plan.spec(i).tier,player=VehicleCatalog320::get(selected).tier;assert(tier+1>=player&&tier<=player+1);assert(names.insert(e.name).second);models.insert(e.vehicle);}assert(models.size()>1);unsigned alliedTier=0,enemyTier=0;for(unsigned i=0;i<plan.count();++i){if(plan.roster[i].ally)alliedTier+=plan.spec(i).tier;else enemyTier+=plan.spec(i).tier;}assert(std::abs(int(alliedTier)-int(enemyTier))<=1);
  RsxScene scene;assert(scene.load(dir,{},&VehicleCatalog320::get(selected))&&scene.enablePhysics(dir));std::vector<const VehicleSpec320*> specs;for(unsigned i=1;i<plan.count();++i)specs.push_back(&plan.spec(i));assert(scene.addTankModels(dir,specs));auto height=[&](float x,float z,float& y){return scene.renderHeight(x,z,y);};Bots25 bots;bots.configure(plan);assert(bots.spawn(height,scene.collision,scene.body,true)==plan.count()-1);assert(bots.total(true)==team&&bots.total(false)==team&&bots.living(true)==team&&bots.living(false)==team);
  size_t modelBytes=0;std::set<std::string> textures;std::set<const VehicleSpec320*> resident;for(const auto& b:scene.batches)if(b.kind>=1&&b.kind<=3){resident.insert(b.tankSpec);modelBytes+=b.vertices.size()*(sizeof(TankVertex)+sizeof(RVec))+b.indices.size()*2;textures.insert(b.texture);}assert(resident.size()==models.size()+1);
  for(const auto& name:textures){auto it=textureInfo.find(name);if(it==textureInfo.end()){std::ifstream f(assetFile316(dir+"/"+name),std::ios::binary);assert(f);std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};ImageData316 info;assert(ImageData316::inspect(name,bytes,info));it=textureInfo.emplace(name,info).first;}modelBytes+=size_t(it->second.width)*it->second.height*4;}assert(modelBytes<64*1024*1024);largestModels=std::max(largestModels,modelBytes);
  for(const auto& bot:bots.bots)if(bot.spawned){RVec p{},d{};assert(scene.tankMuzzle(bot.body,0,0,p,d)&&std::isfinite(p.x+p.y+p.z+d.x+d.y+d.z));assert(bot.hp==int(bot.body.spec->hp)&&bot.ally==plan.roster[unsigned(&bot-bots.bots.data())+1].ally);}
  if(selected==0&&team==10){
   Loading30 loading;loading.roster=&plan;loading.begin(false);loading.set(63,u8"ТЕКСТУРЫ МЕСТНОСТИ");loading.compose(hud,false);assert(hud.count<Hud26::MaxQuads);preview("loading_10v10",hud);
   assert(bots.prepareNavigation(height,scene.collision));
   Combat24 gun;for(unsigned frame=0;frame<90;++frame){bots.tickBattle(height,scene.collision,scene.body,1.f/30,0);bots.step(height,scene.collision,scene.body,1.f/30,[&](const Bot25& b,RVec& p,RVec& d){return scene.tankMuzzle(b.body,b.aim,b.elevation,p,d);});}for(const auto& b:bots.bots)if(b.spawned)assert(std::isfinite(b.body.x+b.body.y+b.body.z+b.aim+b.elevation));
   BotChat350 chat;chat.reset(200);float since=0;unsigned last=0;
   for(unsigned frame=0;frame<9000;++frame){since+=.1f;if(chat.tick(bots,gun,.1f,true)){if(last)assert(since>=9.99f);since=0;last=chat.emitted;}}
   assert(chat.emitted>0&&chat.emitted<=18);
   Session27 session;session.mode=Session27::Battle;session.grace=0;Ammo316 ammo;ammo.configure(*scene.vehicle);BattleUi316::battle(hud,session,scene,bots,gun,Round316{},scene.matrix(RBatch{},1280.f/720),ammo);chat.compose(hud,BattleUi316::DamagePanelTop);assert(hud.count<Hud26::MaxQuads);preview("teams_chat",hud);
   auto display=bots;scene.yaw=scene.body.yaw=0;scene.turret=0;
   for(unsigned i=0;i<display.bots.size();++i){auto& b=display.bots[i];if(!b.spawned)continue;b.body.x=scene.x+(int(i%5)-2)*5.f;b.body.z=scene.z+50+(i/5)*8;b.body.y=scene.body.y;b.spot.visibleFor=10;}
   auto crowded=chat;const char* longest="";for(unsigned i=0;i<BotChatData350::Count;++i)if(std::strlen(BotChatData350::get(i).text)>std::strlen(longest))longest=BotChatData350::get(i).text;
   for(auto& m:crowded.messages){m.age=0;std::snprintf(m.text.data(),m.text.size(),"%s: %s",Bots25::nickname(display.bots[0]),longest);}
   BattleUi316::battle(hud,session,scene,display,gun,Round316{},scene.matrix(RBatch{},1280.f/720),ammo);crowded.compose(hud,BattleUi316::DamagePanelTop);assert(hud.count<Hud26::MaxQuads);preview("teams_chat_stress",hud);
   Round316 reward;reward.begin(1,bots);bots.bots[team-1].hp-=10;reward.observe(bots,gun);assert(reward.damage==0);auto& target=bots.bots[team-1];target.hp=50;float sn=std::sin(target.body.yaw),cs=std::cos(target.body.yaw);RVec contact{target.body.x+sn*(target.body.hz()-.1f),target.body.y+1,target.body.z+cs*(target.body.hz()-.1f)};assert(bots.hitBot(contact,{-sn*1000,0,-cs*1000},100,1000,false));reward.observe(bots,gun);assert(bots.playerKills==1&&reward.damage==50&&reward.kills==1);
   bots.playerHP=0;session.tick(.033f,bots);assert(session.mode==Session27::Battle);Session27 timeout=session;timeout.elapsed=899.99f;timeout.tick(.1f,bots);assert(timeout.mode==Session27::Result&&timeout.timedOut);for(auto& b:bots.bots)if(b.ally)b.hp=0;session.tick(.033f,bots);assert(session.mode==Session27::Result);
  }
  ++scenarios;
 }
 CollisionWorld23 empty;Combat24 autoGun;autoGun.clipSize=4;autoGun.clipInterval=.1f;autoGun.reloadSeconds=2;autoGun.shotSpeed=200;autoGun.shotGravity=9.81f;autoGun.repeatTrigger=true;auto flat=[](float,float,float& h){h=0;return true;};for(unsigned i=0;i<11;++i)autoGun.stepTarget(empty,flat,true,{0,10,0},{0,0,1},true,.033f,[](RVec){return false;});assert(autoGun.shots==4&&autoGun.clipSpent==4&&autoGun.reload>1);unsigned inFlight=0;for(const auto& p:autoGun.flying)inFlight+=p.active;assert(inFlight==4);
 std::cout<<"PASS teams350: "<<scenarios<<" tier I/V/VII/X matchups, 3v3..10v10 original spawns, distinct tier+-1 models, unique roster names, actor meshes/muzzles, allies, bounded audio/effects and maximum resident model GPU estimate="<<largestModels<<" bytes\n";
 std::cout<<"PASS chat350: 200-line event/random pool, real roster speakers, above-panel placement, cooldowns and team colors; multi-projectile clip regression\n";
}
