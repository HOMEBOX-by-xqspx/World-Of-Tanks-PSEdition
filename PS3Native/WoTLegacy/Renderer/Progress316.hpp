#pragma once
#include "LocalStore316.hpp"
#include "Bots25.hpp"

struct Round316 {
 enum Outcome {Unfinished=0,Victory=1,Defeat=2,Draw=3,Abandoned=4};
 uint32_t id=0,shots=0,hits=0,penetrations=0,kills=0,damage=0,credits=0,xp=0;
 Outcome outcome=Unfinished;bool settled=false,saveError=false;
 std::array<int,Bots25::Count> previousHP{};
 void begin(uint32_t serial,const Bots25& bots){*this=Round316{};id=serial;for(unsigned i=0;i<bots.bots.size();++i)previousHP[i]=bots.bots[i].spawned?bots.bots[i].hp:0;}
 void observe(const Bots25& bots,const Combat24& gun){
  if(outcome!=Unfinished||!id)return;
  for(unsigned i=0;i<bots.bots.size();++i){int hp=bots.bots[i].spawned?bots.bots[i].hp:0;if(!WOT_TEAMS350&&!bots.bots[i].ally)damage+=unsigned(std::max(0,previousHP[i]-hp));previousHP[i]=hp;}
  shots=gun.shots;hits=bots.outgoing.contacts;penetrations=bots.outgoing.penetrations;kills=bots.dead;
#if WOT_TEAMS350
  kills=bots.playerKills;damage=bots.playerDamage;
#endif
 }
 void finish(Outcome result){
  if(outcome!=Unfinished)return;
  outcome=result;
  // Offline training economy: original server-side reward formula is unavailable.
  if(result!=Abandoned){credits=1500+damage*3+kills*500+(result==Victory?1000:0);xp=100+damage/5+kills*50+(result==Victory?150:0);}
 }
};

struct Progress316 {
 enum Field {Credits,XP,Battles,Wins,Losses,Draws,Kills,Damage,Shots,Hits,Penetrations,NextBattle,LastSettled,AvailableTanks,ResearchedModules,SelectedTank,ModuleXP,LastDamage,LastKills,LastHits,LastPens,LastShots,LastCredits,LastXP,LastOutcome,Count};
 static constexpr uint32_t Limit=1000000000;
 std::array<uint32_t,Count> v{};
 using Bytes=std::array<unsigned char,8+Count*4+4>;
 Progress316(){v[NextBattle]=1;v[AvailableTanks]=v[ResearchedModules]=1;}
 static uint32_t checksum(const Bytes& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;return h;}
 bool valid()const{
  for(auto n:v)if(n>Limit)return false;
  return v[NextBattle]>v[LastSettled]&&v[NextBattle]>0&&v[SelectedTank]==0&&(v[AvailableTanks]&1)&&(v[ResearchedModules]&1)&&v[AvailableTanks]<65536&&v[ResearchedModules]<65536&&v[LastOutcome]<=4&&uint64_t(v[Wins])+v[Losses]+v[Draws]==v[Battles];
 }
 Bytes encode()const{Bytes b{};b[0]='W';b[1]='O';b[2]='T';b[3]='P';b[7]=1;for(unsigned i=0;i<Count;++i)for(int k=0;k<4;++k)b[8+i*4+k]=(v[i]>>(24-k*8))&255;auto h=checksum(b);for(int k=0;k<4;++k)b[b.size()-4+k]=(h>>(24-k*8))&255;return b;}
 static bool decode(const Bytes& b,Progress316& out){
  if(b[0]!='W'||b[1]!='O'||b[2]!='T'||b[3]!='P'||b[4]||b[5]||b[6]||b[7]!=1)return false;
  Progress316 p;
  for(unsigned i=0;i<Count;++i){uint32_t n=0;for(unsigned k=0;k<4;++k)n=(n<<8)|b[8+i*4+k];p.v[i]=n;}
  uint32_t h=0;for(unsigned k=0;k<4;++k)h=(h<<8)|b[b.size()-4+k];if(h!=checksum(b)||!p.valid())return false;out=p;return true;
 }
 Settings311::Load load(const std::string& path){Progress316 p;if(LocalStore316::read(path,p)){*this=p;return Settings311::Primary;}if(LocalStore316::read(path+".bak",p)){*this=p;return Settings311::Backup;}*this=Progress316{};return Settings311::Defaults;}
 bool reserve(const std::string& path,uint32_t& id){
  id=0;if(v[NextBattle]>=Limit)return false;auto p=*this;uint32_t n=p.v[NextBattle]++;
  if(!LocalStore316::save(path,p))return false;
  *this=p;id=n;return true;
 }
 static uint32_t add(uint32_t a,uint32_t b){return uint32_t(std::min(uint64_t(Limit),uint64_t(a)+b));}
 bool settle(const std::string& path,Round316& round){
  if(!round.id||round.outcome==Round316::Unfinished||round.id>=v[NextBattle])return false;
  if(round.id<=v[LastSettled]){round.settled=true;round.saveError=false;return true;}
  auto p=*this;auto inc=[&](Field f,uint32_t n){p.v[f]=add(p.v[f],n);};
  // Refuse a saturated battle count rather than invalidating the balance identity.
  if(p.v[Battles]>=Limit){round.saveError=true;return false;}
  inc(Battles,1);inc(round.outcome==Round316::Victory?Wins:round.outcome==Round316::Draw?Draws:Losses,1);
  inc(Credits,round.credits);inc(XP,round.xp);inc(ModuleXP,round.xp);inc(Kills,round.kills);inc(Damage,round.damage);inc(Shots,round.shots);inc(Hits,round.hits);inc(Penetrations,round.penetrations);
  p.v[LastSettled]=round.id;p.v[LastDamage]=round.damage;p.v[LastKills]=round.kills;p.v[LastHits]=round.hits;p.v[LastPens]=round.penetrations;p.v[LastShots]=round.shots;p.v[LastCredits]=round.credits;p.v[LastXP]=round.xp;p.v[LastOutcome]=round.outcome;
  if(!LocalStore316::save(path,p)){round.saveError=true;return false;}*this=p;round.settled=true;round.saveError=false;return true;
 }
};
