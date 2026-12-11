#pragma once
#include "../Renderer/MapData356.hpp"
#include <string>
#include <cmath>

// Changed only after the previous scene's asynchronous reader has joined.
struct MapSpace356 {
 inline static unsigned active=0;
 static const MapData356::Entry& current(){return MapData356::get(active);}
 static unsigned points(){return current().points;}
 static const BattleData316::Spawn* team1(){return MapData356::spawns(active,false);}
 static const BattleData316::Spawn* team2(){return MapData356::spawns(active,true);}
 static bool contains(float x,float z,float radius=0){const auto& b=current();return std::isfinite(x+z)&&x-radius>=b.x0&&x+radius<=b.x1&&z-radius>=b.z0&&z+radius<=b.z1;}
 static bool local(const std::string& n){
  if(n=="water361.hwt"||n=="water361_a001.hbtx"||n=="murovanka.hbw"||n=="environment.hbe"||n=="trees224.htr"||n=="collision23.hcl"||n=="damage24.hds"||n=="blob22.hbtx"||n=="shot24.hbtx"||n=="minimap356_a001.hbtx"||n=="loading30_battle.hbtx")return true;
  if(n.compare(0,4,"env_")==0)return true;
  if(n.size()<14||n[8]!='o')return false;
  for(unsigned i=0;i<8;++i)if(!((n[i]>='0'&&n[i]<='9')||(n[i]>='a'&&n[i]<='f')))return false;
  return n.substr(9)==".hbtx"||n.substr(9)==".hbar"||n.substr(9)=="_128.hbtx"||n.substr(9)=="_128.hbar"||n.substr(9)=="_256.hbtx"||n.substr(9)=="_256.hbar"||n.substr(9)=="_64.hbtx";
 }
};
