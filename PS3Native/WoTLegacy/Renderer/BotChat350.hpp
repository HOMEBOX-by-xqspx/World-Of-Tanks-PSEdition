#pragma once
#include "BotChatData350.hpp"
#include "ChatHistory350.hpp"
#include "Bots25.hpp"
#include "Hud26.hpp"
#include <array>
#include <cstring>

struct BotChat350 {
 using E=ChatEvents350;
 using D=BotChatData350;
 static constexpr float Left=12,Width=430,Gap=16;
 struct Message {std::array<char,384> text{};bool ally=true;float age=100;};
 std::array<Message,4> messages{};
 std::array<E::Counters,Bots25::Count> seen{};
 std::array<bool,D::Count> used{};
 std::array<float,E::Count> eventAt{};
 std::array<float,Bots25::Count> botAt{};
 ChatHistory350 history;
 uint32_t rng=1;
 float clock=0,nextRandom=35,lastSent=-100,sendAt=0;
 unsigned emitted=0,attempts=0;
 int pending=-1,speaker=-1;
 bool started=false,ended=false,dirty=false,historyFlushed=false;
 bool preferAlly=true;
 bool english=false,profanity=D::DefaultProfanity,toxicity=D::DefaultToxicity;
 uint32_t random(){return BattlePlan350::next(rng);}
 float between(float low,float high){return low+(high-low)*(random()%10001)/10000.f;}
 void reset(uint32_t seed){auto keep=history;bool changed=dirty,en=english,pf=profanity,tx=toxicity;*this=BotChat350{};history=keep;dirty=changed;english=en;profanity=pf;toxicity=tx;rng=seed?seed:1;eventAt.fill(-100);botAt.fill(-100);nextRandom=between(D::RandomMin,D::RandomMax);}
 bool saveHistory(const std::string& path){if(!dirty)return true;if(!LocalStore316::save(path,history))return false;dirty=false;return true;}
 static bool eligible(const Bot25& b,unsigned event){
  if(!b.spawned)return false;
  if(event==E::Death)return b.hp<=0;
  if(event==E::Win||event==E::Loss)return true;
  if(b.hp<=0)return false;
  if(event==E::Spotted)return b.seesPlayer;
  if(event==E::Track)return b.modules.track>0;
  return true;
 }
 bool candidate(unsigned i,const Bot25& b,unsigned event)const{
  const auto& line=D::get(i);
  return line.event==event&&(!line.team||b.ally)&&(profanity||!line.profanity)&&(toxicity||!line.toxic)&&!used[i]&&!history.contains(i+1);
 }
 // Suppressed events are discarded, never replayed as a queue or dialogue.
 bool offer(const Bots25& bots,unsigned who,unsigned event){
  if(event>=E::Count||who>=Bots25::Count)return false;
  if(pending>=0||emitted>=unsigned(D::MaxMessages)||clock-lastSent<D::GlobalCooldown||clock-botAt[who]<D::BotCooldown||!eligible(bots.bots[who],event))return false;
  if(clock-eventAt[event]<D::EventCooldown)return false;
  eventAt[event]=clock;
  std::array<unsigned,D::Count> choices{};unsigned count=0;
  for(unsigned i=0;i<D::Count;++i)if(candidate(i,bots.bots[who],event))choices[count++]=i;
  if(!count)return false;
  ++attempts;
  if(random()&1)return false;
  pending=int(choices[random()%count]);speaker=int(who);sendAt=clock+between(D::DelayMin,D::DelayMax);return true;
 }
 int choose(const Bots25& bots,unsigned event,int side=-1){
  if(side<0){int who=choose(bots,event,int(preferAlly));return who>=0?who:choose(bots,event,int(!preferAlly));}
  std::array<unsigned,Bots25::Count> pool{};unsigned count=0;
  for(unsigned i=0;i<Bots25::Count;++i){const auto& b=bots.bots[i];if(!eligible(b,event)||(side>=0&&b.ally!=bool(side))||clock-botAt[i]<D::BotCooldown)continue;bool has=false;for(unsigned j=0;j<D::Count&&!has;++j)has=candidate(j,b,event);if(has)pool[count++]=i;}
  return count?int(pool[random()%count]):-1;
 }
 bool deliver(const Bots25& bots){
  if(pending<0||clock<sendAt)return false;
  unsigned id=unsigned(pending),who=unsigned(speaker);pending=speaker=-1;
  const auto& line=D::get(id);const auto& b=bots.bots[who];
  if(!eligible(b,line.event)||!candidate(id,b,line.event)||(ended&&line.event!=E::Win&&line.event!=E::Loss)||clock-lastSent<D::GlobalCooldown||clock-botAt[who]<D::BotCooldown||emitted>=unsigned(D::MaxMessages))return false;
  for(unsigned i=0;i+1<messages.size();++i)messages[i]=messages[i+1];
  auto& m=messages.back();std::snprintf(m.text.data(),m.text.size(),"%s: %s",Bots25::nickname(b),english?line.text_en:line.text);m.ally=b.ally;m.age=0;
  preferAlly=!b.ally;used[id]=true;history.add(id+1);dirty=true;lastSent=botAt[who]=clock;++emitted;return true;
 }
 // result: 0=ongoing, 1=ally victory, 2=ally defeat, 3=draw/abandoned.
 bool tick(const Bots25& bots,const Combat24&,float dt,bool active,unsigned=0,unsigned result=0){
  if((!active&&!result)||!std::isfinite(dt)||dt<=0)return false;
  dt=std::clamp(dt,0.f,.1f);clock+=dt;for(auto& m:messages)m.age+=dt;
  bool terminal=result!=0;
  if(terminal&&!ended){ended=true;pending=speaker=-1;
   if(result<=2){bool winnerAlly=result==1;bool fromWinner=(random()&1)!=0;unsigned event=fromWinner?E::Win:E::Loss;int who=choose(bots,event,fromWinner?int(winnerAlly):int(!winnerAlly));if(who>=0)offer(bots,unsigned(who),event);}
  }
  if(!terminal&&!ended){
   if(!started){started=true;int who=choose(bots,E::Start);if(who>=0)offer(bots,unsigned(who),E::Start);}
   unsigned first=random()%Bots25::Count;
   const unsigned order[]={E::Death,E::Kill,E::Track,E::Damage,E::Penetration,E::Bounce,E::Miss,E::Spotted};
   for(unsigned pass=0;pass<2;++pass)for(unsigned event:order)for(unsigned j=0;j<Bots25::Count;++j){unsigned i=(first+j)%Bots25::Count;if(bots.bots[i].ally!=(pass==0?preferAlly:!preferAlly))continue;auto serial=bots.bots[i].chatEvents[event];if(serial!=seen[i][event]){seen[i][event]=serial;offer(bots,i,event);}}
   if(clock>=nextRandom){nextRandom=clock+between(D::RandomMin,D::RandomMax);int who=choose(bots,E::Random);if(who>=0)offer(bots,unsigned(who),E::Random);}
  }
  return deliver(bots);
 }
 // The same wrapping pass measures and draws: no reserved empty second row.
 static unsigned wrapped(Hud26* h,float x,float y,const char* text,float width,unsigned style){
  text=Language363::render(text);
  char line[384]{};unsigned used=0,rows=0;float advance=0;auto* p=reinterpret_cast<const unsigned char*>(text);
  auto flush=[&](){line[used]=0;if(h){h->chatBackground(x-4,y+rows*18,advance+8,18);h->styledText(x,y+rows*18+1,line,.8f,style);}++rows;used=0;advance=0;};
  while(*p&&rows<2){auto* start=p;unsigned cp=Hud26::codepoint(p),bytes=unsigned(p-start);float next=UiFont316::advance(cp)*.8f;
   if(advance+next>width&&used){flush();if(rows>=2)break;}
   for(unsigned i=0;i<bytes&&used+1<sizeof line;++i){line[used++]=char(start[i]);}advance+=next;
  }if(used&&rows<2)flush();return rows;
 }
 void compose(Hud26& h,float panelTop)const{
  unsigned lines=0,live=0;for(const auto& m:messages)if(m.age<35){lines+=wrapped(nullptr,0,0,m.text.data(),Width,0);++live;}if(!lines)return;
  float y=panelTop-Gap-lines*18-(live-1)*2;
  for(const auto& m:messages)if(m.age<35){y+=wrapped(&h,Left,y,m.text.data(),Width,m.ally?4:5)*18+2;}
 }
};
