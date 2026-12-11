#include "Frontend340.hpp"
#include "BotChat350.hpp"
#include "BattleUi316.hpp"
#include "BattleSound316.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv){
 assert(argc==2);unsigned priced=0,matchups=0,frontPens=0;
 for(unsigned n=0;n<ResearchData340::Count;++n){auto p=Economy340::price(n);assert(p<=(n<VehicleCatalog320::Count?60000u:3000u));++priced;}
 unsigned edgeCount=0;auto* edges=ResearchData340::edges(edgeCount);for(unsigned i=0;i<edgeCount;++i)assert(Economy340::researchCost(edges[i])<=(edges[i].to<VehicleCatalog320::Count?5000u:1200u));
 for(unsigned from=0;from<VehicleCatalog320::Count;++from)for(unsigned to=0;to<VehicleCatalog320::Count;++to){const auto& source=VehicleCatalog320::get(from);const auto& target=VehicleCatalog320::get(to);if(!VehicleCatalog320::battleEligible(from)||std::abs(int(source.tier)-int(target.tier))>1)continue;
  TankPhysics23 body;body.spec=&target;bool canDamage=false;
  for(const auto& shell:source.ammo)if(shell.count&&shell.damage){auto side=Armor291::resolve({body.hx()-.01f,body.bodyHeight()*.5f,0},{-1000,0,0},body,int(shell.damage),false,shell.pen,shell.kind==2);auto rear=Armor291::resolve({0,body.bodyHeight()*.5f,-body.hz()+.01f},{0,0,1000},body,int(shell.damage),false,shell.pen,shell.kind==2);canDamage|=side.damage>0||rear.damage>0;
   auto front=Armor291::resolve({0,body.bodyHeight()*.5f,body.hz()-.01f},{0,0,-1000},body,int(shell.damage),false,shell.pen,shell.kind==2);frontPens+=front.outcome==Armor291::Penetration;
   auto same=Armor291::resolve({body.hx()-.01f,body.bodyHeight()*.5f,0},{-1000,0,0},body,int(shell.damage),true,shell.pen,shell.kind==2);assert(same.damage==side.damage&&same.outcome==side.outcome);
  }if(!canDamage)std::cerr<<"UNWINNABLE STOCK MATCHUP "<<from<<" "<<source.id<<" vs "<<to<<" "<<target.id<<std::endl;assert(canDamage);++matchups;
 }
 std::cout<<"PASS arcade economy/armor: "<<priced<<" prices bounded, all XP bounded; "<<matchups<<" tier+-1 matchups can damage flank/rear with stocked ammo; symmetric player/bot armor and "<<frontPens<<" frontal penetrations\n";
 Bots25 bots;Combat24 gun;for(unsigned i=0;i<4;++i){auto& b=bots.bots[i];b.spawned=true;b.hp=100;b.ally=i<2;b.nameIndex=i;}
 BotChat350 chat;chat.reset(182);chat.started=true;chat.nextRandom=0;unsigned allied=0,enemy=0;
 for(unsigned frame=0;frame<9000;++frame)if(chat.tick(bots,gun,.1f,true)){if(chat.messages.back().ally)++allied;else ++enemy;}
 assert(allied>1&&enemy>1&&std::abs(int(allied)-int(enemy))<=1);
 Hud26 hud;chat.messages={};auto& message=chat.messages.back();message.age=0;std::snprintf(message.text.data(),message.text.size(),"A: short");chat.compose(hud,BattleUi316::DamagePanelTop);assert(hud.v[0].z==6);
 float height=(hud.v[0].y-hud.v[2].y)*360,width=(hud.v[1].x-hud.v[0].x)*640;assert(std::abs(height-18)<.01f&&width<100);float bottom=(1-hud.v[2].y)*360;assert(std::abs(bottom-(BattleUi316::DamagePanelTop-16))<.01f);
 BattleSound316 cues;RsxScene scene;unsigned speech=0;auto emit=[&](AudioMixer28::Id id,float){speech+=id==AudioMixer28::NotPierced;};bots.outgoing.blocked=1;cues.tick(scene,bots,.1f,emit);assert(speech==1);cues.tick(scene,bots,.1f,emit);assert(speech==1);assert(AudioMixer28::isSpeech(AudioMixer28::NotPierced));
 std::cout<<"PASS arcade chat/sound: both teams="<<allied<<"/"<<enemy<<", alternating random speakers, compact one-line background and original non-penetration speech cooldown\n";
 Economy340 e;e.grantVehicle(0);e.grantVehicle(13);e.selected=13;e.career.v[Progress316::Credits]=27000;e.career.v[Progress316::XP]=2000;Frontend340 front;front.show(Frontend340::Research,StickInput{});front.researchVehicle=13;
 for(unsigned selected:{13u,21u}){front.cursor=selected;front.garage(hud,e,VehicleCatalog320::get(13));assert(hud.count<Hud26::MaxQuads);auto name=selected==13?"preview_arcade_research_owned.bin":"preview_arcade_research_locked.bin";std::ofstream out(std::filesystem::path(argv[1])/name,std::ios::binary);uint32_t n=hud.count;out.write(reinterpret_cast<const char*>(&n),4);out.write(reinterpret_cast<const char*>(hud.v.data()),n*4*sizeof(TankVertex));}
 assert(!std::strcmp(Frontend340::researchAction(e,13),u8"В ангар"));assert(!std::strcmp(Frontend340::researchAction(e,21),u8"Исследовать"));
 std::cout<<"PASS arcade research previews: owned/locked branch, original links, explicit XP/credit prices and contextual next action\n";
}
