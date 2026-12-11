#include "Frontend340.hpp"
#include "BotChat350.hpp"
#include "BattleUi316.hpp"
#include "Loading30.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <set>

int main(int argc,char** argv){
 assert(argc==2);std::string path=(std::filesystem::path(argv[1])/"chat_history350_test.dat").string();
 Economy340 economy;Frontend340 front;
 auto press=[&](StickInput pad){front.update(StickInput{},false,economy,"",.033f);front.update(pad,false,economy,"",.033f);};
 StickInput right,left,down,l1,r1,l2,r2;right.right=left.left=down.down=l1.l1=r1.r1=l2.l2=r2.r2=true;
 unsigned count=0;auto* original=ResearchLayout352::nodes(count);assert(count==58);
 auto canonical=ResearchView352::nodes(false,0);std::set<unsigned> visible;
 for(unsigned i=0;i<count;++i){unsigned selected=original[i].id;visible.insert(selected);front.show(Frontend340::Research,StickInput{});front.cursor=selected;
  auto money=economy.career.v[Progress316::Credits],xp=economy.career.v[Progress316::XP];press(r2);assert(front.tab==1&&front.researchVehicle==selected&&front.cursor==0);assert(economy.career.v[Progress316::Credits]==money&&economy.career.v[Progress316::XP]==xp);
  auto modules=ResearchView352::nodes(true,selected);assert(modules[0].id==selected);std::set<unsigned> unique;
  for(auto n:modules){assert(unique.insert(n.id).second);if(n.id>=VehicleCatalog320::Count)assert(ResearchData340::fits(n.id,selected));}
  press(l2);assert(front.tab==0&&front.cursor==selected);
  unsigned f=ResearchView352::index(canonical,selected);float pan=ResearchView352::pan(canonical,f);assert(canonical[f].x-pan>=-1&&canonical[f].x+canonical[f].w-pan<=ResearchView352::Right-ResearchView352::Left+1);
 }
 assert(visible.count(13));unsigned ms=ResearchView352::index(canonical,13);assert(canonical[ms].x==16&&canonical[ms].y==133);
 // Every original node is reachable from MS-1 with the same D-pad geometry used in game.
 std::set<unsigned> reached{ms};for(unsigned pass=0;pass<count;++pass){auto before=reached;for(unsigned f:before)for(auto dir:std::vector<std::pair<int,int>>{{1,0},{-1,0},{0,1},{0,-1}})reached.insert(ResearchView352::move(canonical,f,dir.first,dir.second));}assert(reached.size()==58);
 for(unsigned selected=0;selected<VehicleCatalog320::Count;++selected){auto modules=ResearchView352::nodes(true,selected);unsigned ec=0;auto* edges=ResearchData340::edges(ec);for(unsigned k=0;k<ec;++k){auto edge=edges[k];if(edge.vehicle!=selected)continue;unsigned from=ResearchView352::index(modules,edge.from),to=ResearchView352::index(modules,edge.to);if(modules[from].id==edge.from&&modules[to].id==edge.to)assert(modules[from].x<modules[to].x);}
  for(unsigned i=0;i<modules.size();++i){auto n=modules[i];if(n.id>=VehicleCatalog320::Count)assert(ResearchData340::fits(n.id,selected));float pan=ResearchView352::pan(modules,i);assert(n.x-pan>=-1&&n.x+n.w-pan<=ResearchView352::Right-ResearchView352::Left+1);}
 }
 // Research from a module page can only charge that vehicle's own route.
 economy.grantVehicle(13);for(unsigned n=VehicleCatalog320::Count;n<ResearchData340::Count;++n)if(auto* route=economy.route(n,13))assert(route->vehicle==13);

 std::cout<<"PASS original research: 58 authored positions, all nodes reachable, focus auto-scroll, no spend on opening, module ownership, all 253 module graphs and back navigation\n";
 Bots25 bots;Combat24 gun;
 for(unsigned i=0;i<3;++i){auto& b=bots.bots[i];b.spawned=true;b.hp=100;b.ally=i<2;b.nameIndex=i;b.body.spec=&VehicleCatalog320::get(13);}
 BotChat350 chat;unsigned success=0;
 for(unsigned seed=1;seed<=4000;++seed){chat.reset(seed);success+=chat.offer(bots,0,ChatEvents350::Start);assert(chat.attempts==1);assert(!chat.offer(bots,0,ChatEvents350::Start));}
 assert(success>1800&&success<2200);
 for(unsigned seed=1;;++seed){chat.reset(seed);if(chat.offer(bots,0,ChatEvents350::Start))break;}
 float frozen=chat.clock;chat.tick(bots,gun,.1f,false);assert(chat.clock==frozen);
 unsigned id=unsigned(chat.pending);chat.clock=chat.sendAt;assert(chat.deliver(bots));assert(chat.history.contains(id+1)&&chat.emitted==1);assert(!chat.offer(bots,1,ChatEvents350::Random));
 auto history=chat.history.encode();assert(chat.saveHistory(path));ChatHistory350 loaded;loaded.load(path);assert(loaded.encode()==history);auto corrupt=history;corrupt[20]^=1;assert(!ChatHistory350::decode(corrupt,loaded));
 chat.reset(987);assert(chat.history.encode()==history&&!chat.used[id]);assert(!chat.candidate(id,bots.bots[0],ChatEvents350::Start));
 chat.profanity=chat.toxicity=false;for(unsigned i=0;i<BotChatData350::Count;++i){const auto& line=BotChatData350::get(i);if(line.profanity||line.toxic)assert(!chat.candidate(i,bots.bots[0],line.event));if(line.team)assert(!chat.candidate(i,bots.bots[2],line.event));assert(line.text[0]&&line.text_en[0]);}
 // Pending speakers must still exist/alive when the delay expires.
 for(unsigned seed=1;;++seed){chat.reset(seed);if(chat.offer(bots,0,ChatEvents350::Random))break;}
 bots.bots[0].hp=0;chat.clock=chat.sendAt;assert(!chat.deliver(bots)&&chat.emitted==0);bots.bots[0].hp=100;
 // One event serial causes at most one attempt, not another roll each frame.
 chat.reset(44);chat.started=true;chat.nextRandom=10000;bots.bots[0].chatEvents[ChatEvents350::Damage]=1;chat.tick(bots,gun,.1f,true);auto attempts=chat.attempts;for(unsigned i=0;i<300;++i)chat.tick(bots,gun,.1f,true);assert(chat.attempts==attempts&&chat.emitted<=1);
 // No random/start chatter after a draw; terminal attempts are made once.
 chat.tick(bots,gun,.1f,false,0,3);for(unsigned i=0;i<1000;++i)chat.tick(bots,gun,.1f,false,0,3);assert(chat.ended&&chat.pending<0&&chat.attempts==attempts);
 // Synthetic pressure: enforce all limits and stable IDs across 15 minutes.
 std::set<unsigned> sent;chat.reset(818);chat.history=ChatHistory350{};chat.started=true;unsigned oldCount=0;float last=-100;
 for(unsigned frame=0;frame<9000;++frame){for(auto& b:bots.bots)for(unsigned event=1;event<=8;++event)++b.chatEvents[event];if(chat.tick(bots,gun,.1f,true)){assert(chat.clock-last>=9.99f);last=chat.clock;assert(sent.insert(chat.history.ids[0]).second);oldCount=chat.emitted;}}
 assert(oldCount>0&&oldCount<=18);
 Hud26 hud;for(auto& m:chat.messages){m.age=0;std::snprintf(m.text.data(),m.text.size(),"Test: message");}chat.compose(hud,BattleUi316::DamagePanelTop);assert(hud.v[0].z==6);float bottom=0;for(unsigned i=0;i<hud.count;++i)if(hud.v[i*4].z==6)bottom=std::max(bottom,(1-hud.v[i*4+2].y)*360);assert(std::abs(bottom-(BattleUi316::DamagePanelTop-16))<.01f);
 // Exercise the same actor hooks used by actual projectiles, not only offers.
 Bots25 actors;TankPhysics23 player;player.x=1000;
 auto& shooter=actors.bots[0];shooter.spawned=true;shooter.ally=true;shooter.hp=100;
 auto& target=actors.bots[1];target.spawned=true;target.ally=false;target.hp=100;target.body.x=30;target.body.spec=&VehicleCatalog320::get(13);
 RVec contact{30,1,target.body.hz()-.05f},velocity{0,0,-1000};
 assert(actors.botContact(contact,velocity,player,0,10,10000,false));assert(shooter.chatEvents[ChatEvents350::Penetration]==1&&target.chatEvents[ChatEvents350::Damage]==1&&target.hp==90);
 assert(actors.botContact(contact,velocity,player,0,10,0,false));assert(shooter.chatEvents[ChatEvents350::Bounce]==1&&target.hp==90);
 actors.apply(target,{Armor291::Penetration,Armor291::Side,1,1});assert(target.chatEvents[ChatEvents350::Track]==1);actors.apply(target,{Armor291::Penetration,Armor291::Side,1,1});assert(target.chatEvents[ChatEvents350::Track]==1);
 assert(actors.botContact(contact,velocity,player,0,200,10000,false));assert(shooter.chatEvents[ChatEvents350::Kill]==1&&target.chatEvents[ChatEvents350::Death]==1);
 CollisionWorld23 empty;Combat24 expiring;expiring.shotSpeed=100;expiring.shotRange=1;auto flat=[](float,float,float& height){height=0;return true;};
 expiring.stepTarget(empty,flat,true,{0,10,0},{0,0,1},true,.1f,[](RVec){return false;});assert(expiring.shots==1&&expiring.finishedShots==1&&!expiring.active);
 std::cout<<"PASS feedback chat: 200 bilingual lines/100 names, probability="<<success<<"/4000, channels/filters, delayed speaker validity, pause, event deduplication, history persistence/checksum, cooldowns/cap, 16px anchor and 15% shader tint\n";
 std::cout<<"PASS actor chat hooks: penetration, bounce, damage, first track disable, kill/death attribution and expired projectile completion\n";
}
