#pragma once
#include "ResearchData340.hpp"
#include "VehicleCatalog320.hpp"
#include <algorithm>
// Offline balance, independent of the preserved original 0.8.2 metadata/save.
struct ArcadeEconomy340 {
 static unsigned price(unsigned n){const auto& item=ResearchData340::node(n);
  if(n<VehicleCatalog320::Count){static constexpr unsigned credits[]={0,0,1500,3000,5000,8000,12000,18000,26000,36000,48000};auto cost=credits[std::min(10u,VehicleCatalog320::get(n).tier)];return item.gold?cost*5/4:cost;}
  return std::clamp(item.price/100,100u,3000u);
 }
 static unsigned experience(const ResearchData340::Edge& e){if(!e.xp)return 0;
  if(e.to<VehicleCatalog320::Count){static constexpr unsigned xp[]={0,0,200,400,700,1100,1600,2200,3000,3900,5000};return xp[std::min(10u,VehicleCatalog320::get(e.to).tier)];}
  return std::clamp(e.xp/20,50u,1200u);
 }
};
