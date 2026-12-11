#pragma once
#include "VehicleCatalog320.hpp"
#include "LoadoutData340.hpp"
#include "BotNames316.hpp"
#include "MapSpace356.hpp"
#include <array>
#include <algorithm>
#include <vector>
#include <cmath>

struct BattlePlan350 {
 struct Entry {unsigned vehicle=0,name=0;
 bool ally=false;
 };
 std::array<Entry,20> roster{};
 unsigned teamSize=3,map=0;
 uint32_t seed=1;
 bool ready=false;
 static uint32_t next(uint32_t& r){r^=r<<13;
 r^=r>>17;
 r^=r<<5;
 return r;
 }
 void prepare(unsigned selected,unsigned requested,bool random,uint32_t value,unsigned mapChoice=1){
  seed=value?value:0x350123u;
  uint32_t rng=seed;
  teamSize=random?3+next(rng)%8:std::clamp(requested,3u,10u);
  map=(random||!mapChoice)?next(rng)%MapData356::Count:(mapChoice-1)%MapData356::Count;
  roster={};
  roster[0]={selected,0,true};
  std::vector<unsigned> pool;
  auto tier=VehicleCatalog320::get(selected).tier;
  for(unsigned i=0;i<VehicleCatalog320::Count;++i){auto level=VehicleCatalog320::get(i).tier;
  if(VehicleCatalog320::battleEligible(i)&&i!=selected&&VehicleCatalog320::visual(i)!=VehicleCatalog320::visual(selected)&&level+1>=tier&&level<=tier+1){bool duplicate=false;for(unsigned existing:pool)duplicate|=VehicleCatalog320::visual(existing)==VehicleCatalog320::visual(i);if(!duplicate)pool.push_back(i);}
  }
  if(pool.empty()){ready=false;return;}
  for(unsigned i=unsigned(pool.size());i>1;--i)std::swap(pool[i-1],pool[next(rng)%i]);
  std::array<unsigned,BotNames316::Count> names{};
  for(unsigned i=0;i<names.size();++i)names[i]=i;
  for(unsigned i=unsigned(names.size());i>1;--i)std::swap(names[i-1],names[next(rng)%i]);
  for(unsigned i=1;i<teamSize;++i)roster[i]={pool[(i-1)%pool.size()],names[i-1],true};
  std::array<unsigned,VehicleCatalog320::Count> used{};
  for(unsigned row=0;row<teamSize;++row){const auto& counterpart=spec(row);unsigned chosen=pool[0],score=100000;
   for(unsigned candidate:pool){const auto& option=VehicleCatalog320::get(candidate);unsigned value=unsigned(std::abs(int(option.tier)-int(counterpart.tier)))*100+(option.kind!=counterpart.kind?20:0)+used[candidate]*4+next(rng)%4;if(value<score){score=value;chosen=candidate;}}
   unsigned slot=teamSize+row;roster[slot]={chosen,names[slot-1],false};++used[chosen];
  }
  ready=true;
 }
 unsigned count()const{return ready?teamSize*2:0;
 }
 const char* nickname(unsigned i)const{return i==0?u8"Игрок":BotNames316::name(roster[i].name);
 }
 const VehicleSpec320& spec(unsigned i)const{return LoadoutData340::stock(roster[i].vehicle).spec;
 }
};
