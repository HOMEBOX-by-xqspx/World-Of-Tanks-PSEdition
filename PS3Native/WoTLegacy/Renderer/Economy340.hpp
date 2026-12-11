#pragma once
#include "ResearchData340.hpp"
#include "ArcadeEconomy340.hpp"
#include "Progress316.hpp"
#include "VehicleMenu320.hpp"
#include "LoadoutData340.hpp"
#include <array>
#include <cstring>

// One verified record commits wallet, unlocks, inventory, equipment and rewards
// together. The v1 career and training-choice files remain migration sources.
struct Economy340 {
 static constexpr unsigned Words=(ResearchData340::Count+31)/32;
 using Bytes=std::array<unsigned char,16384>;
 static_assert(8+4*(Progress316::Count+2+Words+ResearchData340::Count+VehicleCatalog320::Count+VehicleCatalog320::Count*5)<=16380,"Economy record capacity exceeded; explicit schema migration is required");
 Progress316 career;
 uint32_t gold=0,selected=0;
 std::array<uint32_t,Words> researched{};
 std::array<uint32_t,ResearchData340::Count> quantity{};
 std::array<uint32_t,VehicleCatalog320::Count> vehicleXP{};
 std::array<std::array<uint32_t,5>,VehicleCatalog320::Count> equipped{};
 enum Result {OK,Already,Locked,NoExperience,NoCredits,NoGold,NotOwned,Mounted,Incompatible,TooHeavy,Invalid,WriteFailed};
 static unsigned price(unsigned n){return ArcadeEconomy340::price(n);}
 static unsigned researchCost(const ResearchData340::Edge& e){return ArcadeEconomy340::experience(e);}
 static unsigned kind(unsigned slot){static const unsigned kinds[]={1,2,4,5,3};
 return kinds[slot<5?slot:0];
 }
 Economy340(){for(unsigned v=0;v<VehicleCatalog320::Count;++v)for(unsigned s=0;s<5;++s)equipped[v][s]=ResearchData340::stock(v,s);
 }
 bool known(unsigned n)const{return n<ResearchData340::Count&&(researched[n/32]&(uint32_t(1)<<(n%32)));
 }
 void unlock(unsigned n){if(n<ResearchData340::Count)researched[n/32]|=uint32_t(1)<<(n%32);
 }
 bool owns(unsigned v)const{return v<VehicleCatalog320::Count&&quantity[v]!=0;
 }
 unsigned mounted(unsigned n)const{unsigned count=0;
 for(unsigned v=0;v<VehicleCatalog320::Count;++v)if(owns(v))for(unsigned s=0;s<5;++s)count+=equipped[v][s]==n;
 return count;
 }
 void grantVehicle(unsigned v){if(v>=VehicleCatalog320::Count||owns(v))return;quantity[v]=1;
 unlock(v);
 for(unsigned s=0;s<5;++s){unsigned n=ResearchData340::stock(v,s);
 ++quantity[n];
 unlock(n);
 equipped[v][s]=n;
 }}
 bool valid()const{
  if(!career.valid()||gold>Progress316::Limit||selected>=VehicleCatalog320::Count)return false;
  for(unsigned n=ResearchData340::Count;n<Words*32;++n)if(researched[n/32]&(uint32_t(1)<<(n%32)))return false;
  unsigned owned=0;
  for(unsigned v=0;v<VehicleCatalog320::Count;++v)owned+=owns(v);
  if(!owned)return false;
  for(unsigned n=0;n<quantity.size();++n)if(quantity[n]>9999||(n<VehicleCatalog320::Count&&quantity[n]>1)||(quantity[n]&&!known(n)))return false;
  for(unsigned v=0;v<VehicleCatalog320::Count;++v){if(vehicleXP[v]>Progress316::Limit)return false;
  for(unsigned s=0;s<5;++s){auto n=equipped[v][s];
  if(n>=quantity.size()||ResearchData340::node(n).kind!=kind(s)||!ResearchData340::fits(n,v)||(owns(v)&&!known(n)))return false;
  }}
  for(unsigned v=0;v<VehicleCatalog320::Count;++v)if(owns(v)&&!LoadoutData340::find(v,equipped[v][0],equipped[v][1],equipped[v][4]))return false;
  for(unsigned n=VehicleCatalog320::Count;n<quantity.size();++n)if(mounted(n)>quantity[n])return false;
  return true;
 }
 Bytes encode()const{
  Bytes b{};
  std::memcpy(b.data(),"WTE4",4);
  b[7]=4;
  unsigned pos=8;
  auto word=[&](uint32_t n){for(unsigned i=0;i<4;++i)b[pos++]=(n>>(24-8*i))&255;
  };
  for(auto n:career.v)word(n);
  word(gold);
  word(selected);
  for(auto n:researched)word(n);
  for(auto n:quantity)word(n);
  for(auto n:vehicleXP)word(n);
  for(const auto& slots:equipped)for(auto n:slots)word(n);
  uint32_t h=2166136261u;
  for(unsigned i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;
  pos=unsigned(b.size()-4);
  word(h);
  return b;
 }
 static bool decode(const Bytes& b,Economy340& out){
  if(std::memcmp(b.data(),"WTE4",4)||b[4]||b[5]||b[6]||b[7]!=4)return false;
  Economy340 e;
  unsigned pos=8;
  auto word=[&](){uint32_t n=0;
  for(unsigned i=0;i<4;++i)n=n<<8|b[pos++];
  return n;
  };
  for(auto& n:e.career.v)n=word();
  e.gold=word();
  e.selected=word();
  for(auto& n:e.researched)n=word();
  for(auto& n:e.quantity)n=word();
  for(auto& n:e.vehicleXP)n=word();
  for(auto& slots:e.equipped)for(auto& n:slots)n=word();
  if(!e.valid()||e.encode()!=b)return false;
  out=e;
  return true;
 }
 using LegacyBytes=std::array<unsigned char,4096>;
 using LegacyBytes2=std::array<unsigned char,8192>;
 using LegacyBytes3=std::array<unsigned char,16384>;
 template<size_t N> static bool decodeOld(const std::array<unsigned char,N>& b,Economy340& out,unsigned version,unsigned vehicles,unsigned nodes){
  const char* magic=version==1?"WTE1":version==2?"WTE2":"WTE3";
  if(std::memcmp(b.data(),magic,4)||b[4]||b[5]||b[6]||b[7]!=version)return false;
  auto at=[&](unsigned p){return uint32_t(b[p])<<24|uint32_t(b[p+1])<<16|uint32_t(b[p+2])<<8|b[p+3];};
  uint32_t h=2166136261u;for(unsigned i=0;i<N-4;++i)h=(h^b[i])*16777619u;if(h!=at(N-4))return false;
  auto map=[&](unsigned old){return old<vehicles?old:old+VehicleCatalog320::Count-vehicles;};
  Economy340 e;unsigned pos=8;auto word=[&](){unsigned v=at(pos);pos+=4;return v;};
  for(auto& n:e.career.v)n=word();e.gold=word();e.selected=word();if(e.selected>=vehicles)return false;
  for(unsigned i=0;i<(nodes+31)/32;++i){uint32_t bits=word();for(unsigned k=0;k<32;++k)if(bits&(uint32_t(1)<<k)){unsigned n=i*32+k;if(n>=nodes)return false;e.unlock(map(n));}}
  for(unsigned i=0;i<nodes;++i)e.quantity[map(i)]=word();
  for(unsigned i=0;i<vehicles;++i)e.vehicleXP[i]=word();
  for(unsigned i=0;i<vehicles;++i)for(unsigned slot=0;slot<5;++slot){unsigned n=word();if(n>=nodes)return false;e.equipped[i][slot]=map(n);}
  for(;pos<N-4;++pos)if(b[pos])return false;
  if(!e.valid())return false;out=e;return true;
 }
 static bool decodeLegacy(const LegacyBytes& b,Economy340& out){return decodeOld(b,out,1,65,442);}
 static bool decodeLegacy2(const LegacyBytes2& b,Economy340& out){return decodeOld(b,out,2,125,817);}
 static bool decodeLegacy3(const LegacyBytes3& b,Economy340& out){return decodeOld(b,out,3,186,1217);}
 template<size_t N> static bool readLegacy(const std::string& path,Economy340& out,std::array<unsigned char,N>& bytes){
  FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
  bool ok=std::fread(bytes.data(),1,bytes.size(),f)==bytes.size()&&std::fgetc(f)==EOF&&!std::ferror(f);if(std::fclose(f))ok=false;
  if constexpr(N==4096)return ok&&decodeLegacy(bytes,out);else if constexpr(N==8192)return ok&&decodeLegacy2(bytes,out);else return ok&&decodeLegacy3(bytes,out);
 }
 template<size_t N> static bool migrate(const std::string& path,Economy340& e){
  std::array<unsigned char,N> bytes{};if(!readLegacy(path,e,bytes)&&!readLegacy(path+".bak",e,bytes))return false;
  const auto legacy=path+(N==4096?".v1":N==8192?".v2":".v3");FILE* f=std::fopen(legacy.c_str(),"rb");
  if(f){std::array<unsigned char,N> old{};bool ok=std::fread(old.data(),1,old.size(),f)==old.size()&&std::fgetc(f)==EOF;std::fclose(f);Economy340 check;
   if(!ok)return false;if constexpr(N==4096){if(!decodeLegacy(old,check))return false;}else if constexpr(N==8192){if(!decodeLegacy2(old,check))return false;}else {if(!decodeLegacy3(old,check))return false;}}
  else {f=std::fopen(legacy.c_str(),"wb");if(!f)return false;bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&std::fflush(f)==0;
#ifdef _WIN32
   if(ok)ok=_commit(_fileno(f))==0;
#else
   if(ok)ok=fsync(fileno(f))==0;
#endif
   if(std::fclose(f))ok=false;std::array<unsigned char,N> check{};Economy340 verified;if(!ok||!readLegacy(legacy,verified,check)||check!=bytes)return false;}
  for(unsigned n=2;n<=VehicleCatalog320::NationCount;++n)e.grantVehicle(VehicleCatalog320::starter(n));
  return LocalStore316::write(path+".bak",e)&&LocalStore316::save(path,e);
 }
 bool load(const std::string& path,const Progress316& old,const VehicleChoice320& choice){
  Economy340 e;
  if(LocalStore316::read(path,e)||LocalStore316::read(path+".bak",e)){*this=e;
  return true;
  }
  auto exists=[](const std::string& p){FILE* f=std::fopen(p.c_str(),"rb");
  if(!f)return false;
  std::fclose(f);
  return true;
  };
  if(exists(path)||exists(path+".bak")){if(!migrate<16384>(path,e)&&!migrate<8192>(path,e)&&!migrate<4096>(path,e))return false;*this=e;return true;}
  // Never overwrite an unrecoverable wallet with migration defaults.
  e.career=old;
  e.selected=choice.selected;
  e.grantVehicle(13);
  for(unsigned n=2;n<=VehicleCatalog320::NationCount;++n)e.grantVehicle(VehicleCatalog320::starter(n));
  if(e.selected!=13)e.grantVehicle(e.selected);
  // Preserve the previously selected playable tank.
  if(!LocalStore316::write(path+".bak",e)||!LocalStore316::save(path,e))return false;
  *this=e;
  return true;
 }
 Result commit(const std::string& path,const Economy340& next){if(!next.valid())return Invalid;
 if(!LocalStore316::save(path,next))return WriteFailed;
 *this=next;
 return OK;
 }
 const ResearchData340::Edge* route(unsigned node,unsigned owner=VehicleCatalog320::Count)const{
  unsigned count=0;
  auto* edges=ResearchData340::edges(count);
  const ResearchData340::Edge* best=nullptr;
  for(unsigned i=0;i<count;++i){const auto& e=edges[i];
  if(e.to==node&&(owner>=VehicleCatalog320::Count||e.vehicle==owner)&&owns(e.vehicle)&&known(e.from)&&(!best||e.xp<best->xp))best=&e;
  }return best;
 }
 const ResearchData340::Edge* requirement(unsigned node,unsigned owner=VehicleCatalog320::Count)const{
  if(auto* available=route(node,owner))return available;
  unsigned count=0;auto* edges=ResearchData340::edges(count);const ResearchData340::Edge* best=nullptr;
  auto priority=[&](const ResearchData340::Edge& e){return e.vehicle==selected?0:owns(e.vehicle)?1:2;};
  for(unsigned i=0;i<count;++i)if(edges[i].to==node&&(owner>=VehicleCatalog320::Count||edges[i].vehicle==owner)&&(!best||priority(edges[i])<priority(*best)||(priority(edges[i])==priority(*best)&&edges[i].xp<best->xp)))best=&edges[i];
  return best;
 }
 Result research(const std::string& path,unsigned n,unsigned owner=VehicleCatalog320::Count){
  if(n>=quantity.size())return Invalid;
  if(known(n))return Already;
  auto* edge=route(n,owner);
  if(!edge)return Locked;
  unsigned cost=researchCost(*edge);
  if(uint64_t(vehicleXP[edge->vehicle])+career.v[Progress316::XP]<cost)return NoExperience;
  auto next=*this;
  unsigned local=std::min(next.vehicleXP[edge->vehicle],cost);
  next.vehicleXP[edge->vehicle]-=local;
  next.career.v[Progress316::XP]-=cost-local;
  next.unlock(n);
  return commit(path,next);
 }
 Result buy(const std::string& path,unsigned n){
  if(n>=quantity.size())return Invalid;
  const auto& item=ResearchData340::node(n);
  if(item.kind==0&&owns(n))return Already;
  if(quantity[n]>=9999)return Invalid;
  if(!known(n)&&!(item.kind==0&&item.gold))return Locked;
  auto next=*this;
  auto& wallet=next.career.v[Progress316::Credits];
  if(wallet<price(n))return NoCredits;
  wallet-=price(n);
  if(item.kind==0)next.grantVehicle(n);
  else ++next.quantity[n];
  return commit(path,next);
 }
 Result sell(const std::string& path,unsigned n){
  if(n>=quantity.size())return Invalid;
  if(!quantity[n])return NotOwned;
  const auto& item=ResearchData340::node(n);

  // No invented conversion from premium gold to credits.
  if(item.kind==0){if(n==selected)return Mounted;
  unsigned count=0;
  for(unsigned v=0;v<VehicleCatalog320::Count;++v)count+=owns(v);
  if(count<=1)return Mounted;
  }
  else if(quantity[n]<=mounted(n))return Mounted;
  auto next=*this;
  --next.quantity[n];
  next.career.v[Progress316::Credits]=Progress316::add(next.career.v[Progress316::Credits],price(n)/2);
  return commit(path,next);
 }
 Result select(const std::string& path,unsigned v){if(v>=VehicleCatalog320::Count)return Invalid;
 auto next=*this;
 next.selected=v;
 return commit(path,next);
 }
 Result equip(const std::string& path,unsigned vehicle,unsigned n){
  if(vehicle>=VehicleCatalog320::Count||n>=quantity.size()||!ResearchData340::fits(n,vehicle))return Invalid;
  if(!owns(vehicle)||!quantity[n])return NotOwned;
  unsigned slot=0;
  while(slot<5&&kind(slot)!=ResearchData340::node(n).kind)++slot;
  if(slot==5)return Invalid;
  if(equipped[vehicle][slot]==n)return Already;
  if(mounted(n)>=quantity[n])return Mounted;
  auto next=*this;
  next.equipped[vehicle][slot]=n;
  auto& fitted=next.equipped[vehicle];
  auto* build=LoadoutData340::find(vehicle,fitted[0],fitted[1],fitted[4]);
  if(!build&&slot==1){for(unsigned i=0;i<LoadoutData340::Count;++i){const auto& e=LoadoutData340::get(i);
  if(e.vehicle==vehicle&&e.chassis==fitted[0]&&e.turret==fitted[1]&&quantity[e.gun]>mounted(e.gun)){fitted[4]=e.gun;
  build=&e;
  break;
  }}}
  if(!build)return Incompatible;
  float mass=build->mass-build->engineMass+ResearchData340::node(fitted[2]).weight-ResearchData340::node(ResearchData340::stock(vehicle,3)).weight+ResearchData340::node(fitted[3]).weight;
  if(mass>build->maxLoad+.1f)return TooHeavy;
  return commit(path,next);
 }
 const LoadoutData340::Entry* build(unsigned vehicle)const{if(vehicle>=VehicleCatalog320::Count)return nullptr;
 const auto& f=equipped[vehicle];
 return LoadoutData340::find(vehicle,f[0],f[1],f[4]);
 }
 void configure(VehicleSpec320& spec)const{spec=LoadoutData340::stock(selected).spec;auto* e=build(selected);
 if(!e)return;
 spec=e->spec;
 const auto& engine=ResearchData340::node(equipped[selected][2]);
 const auto& radio=ResearchData340::node(equipped[selected][3]);
 float mass=e->mass-e->engineMass+engine.weight-ResearchData340::node(ResearchData340::stock(selected,3)).weight+radio.weight;
 spec.acceleration=std::clamp(engine.power*746/std::max(1.f,mass*3),1.f,4.5f);
 spec.radioRange=radio.range;
 }
 bool reserve(const std::string& path,uint32_t& id){id=0;
 if(career.v[Progress316::NextBattle]>=Progress316::Limit)return false;
 auto next=*this;
 auto serial=next.career.v[Progress316::NextBattle]++;
 if(commit(path,next)!=OK)return false;
 id=serial;
 return true;
 }
 bool settle(const std::string& path,Round316& round){
  using P=Progress316;
  if(!round.id||round.outcome==Round316::Unfinished||round.id>=career.v[P::NextBattle])return false;
  if(round.id<=career.v[P::LastSettled]){round.settled=true;
  round.saveError=false;
  return true;
  }
  if(career.v[P::Battles]>=P::Limit){round.saveError=true;
  return false;
  }auto next=*this;
  auto inc=[&](P::Field field,uint32_t n){next.career.v[field]=P::add(next.career.v[field],n);
  };
  inc(P::Battles,1);
  inc(round.outcome==Round316::Victory?P::Wins:round.outcome==Round316::Draw?P::Draws:P::Losses,1);
  inc(P::Credits,round.credits);
  unsigned free=round.xp/20;
  inc(P::XP,free);
  next.vehicleXP[selected]=P::add(next.vehicleXP[selected],round.xp-free);
  inc(P::ModuleXP,round.xp);
  inc(P::Kills,round.kills);
  inc(P::Damage,round.damage);
  inc(P::Shots,round.shots);
  inc(P::Hits,round.hits);
  inc(P::Penetrations,round.penetrations);
  auto& v=next.career.v;
  v[P::LastSettled]=round.id;
  v[P::LastDamage]=round.damage;
  v[P::LastKills]=round.kills;
  v[P::LastHits]=round.hits;
  v[P::LastPens]=round.penetrations;
  v[P::LastShots]=round.shots;
  v[P::LastCredits]=round.credits;
  v[P::LastXP]=round.xp;
  v[P::LastOutcome]=round.outcome;
  if(commit(path,next)!=OK){round.saveError=true;
  return false;
  }round.settled=true;
  round.saveError=false;
  return true;
 }
 static const char* message(Result result){switch(result){case OK:return u8"Готово";
 case Already:return u8"Уже выполнено";
 case Locked:return u8"Сначала исследуйте предшествующий модуль";
 case NoExperience:return u8"Недостаточно опыта";
 case NoCredits:return u8"Недостаточно кредитов";
 case NoGold:return u8"Недостаточно золота";
 case NotOwned:return u8"Предмет не куплен";
 case Mounted:return u8"Предмет установлен или танк выбран";
 case Incompatible:return u8"Орудие не подходит к выбранной башне";
 case TooHeavy:return u8"Нужна ходовая большей грузоподъёмности";
 case WriteFailed:return u8"Ошибка записи. Изменения не применены";
 default:return u8"Операция недоступна";
 }}
};
