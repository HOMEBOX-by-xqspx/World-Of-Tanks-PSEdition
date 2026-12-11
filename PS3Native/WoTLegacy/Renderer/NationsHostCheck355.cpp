#include "Frontend340.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <set>

static std::vector<unsigned char> bytes355(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
int main(int argc,char** argv){
 assert(argc==2);auto temp=std::filesystem::path(argv[1]),root=temp.parent_path().parent_path();
 assert(VehicleCatalog320::Count==253&&ResearchData340::Count==1670&&LoadoutData340::Count==1808);
 for(const char* name:{"economy340_test.dat","frontend350_test.dat","migration340_185.dat"}){
  auto original=root/"Temp/nations355_fixtures"/name;auto raw=bytes355(original);assert(raw.size()==16384&&raw[3]=='3');
  auto word=[&](unsigned p){return uint32_t(raw[p])<<24|uint32_t(raw[p+1])<<16|uint32_t(raw[p+2])<<8|raw[p+3];};
  auto path=temp/(std::string("n355_")+name);for(const char* suffix:{"",".bak",".v3",".tmp",".bak.tmp"})std::filesystem::remove(path.string()+suffix);
  std::filesystem::copy_file(original,path);Economy340 e;assert(e.load(path.string(),Progress316{},VehicleChoice320{}));assert(e.valid()&&e.owns(187)&&e.owns(224));
  for(unsigned v=249;v<253;++v)assert(!e.owns(v));
  unsigned p=8;for(unsigned i=0;i<Progress316::Count;++i,p+=4)assert(e.career.v[i]==word(p));assert(e.gold==word(p));p+=4;assert(e.selected==word(p));p+=4;
  for(unsigned n=0;n<1217;++n){unsigned mapped=n<186?n:n+67;assert(e.known(mapped)==bool(word(p+(n/32)*4)&(uint32_t(1)<<(n%32))));}
  p+=39*4;for(unsigned n=0;n<1217;++n,p+=4)assert(e.quantity[n<186?n:n+67]==word(p));
  for(unsigned n=0;n<186;++n,p+=4)assert(e.vehicleXP[n]==word(p));
  for(unsigned v=0;v<186;++v)for(unsigned slot=0;slot<5;++slot,p+=4){unsigned n=word(p);assert(e.equipped[v][slot]==(n<186?n:n+67));}
  assert(bytes355(path.string()+".v3")==raw&&bytes355(original)==raw&&bytes355(path)[3]=='4');
  auto expected=e.encode();Economy340 again;assert(again.load(path.string(),Progress316{},VehicleChoice320{})&&again.encode()==expected);
  {std::ofstream f(path,std::ios::binary);f<<"bad";}assert(again.load(path.string(),Progress316{},VehicleChoice320{})&&again.encode()==expected);
  raw[200]^=1;Economy340::LegacyBytes3 corrupt{};std::copy(raw.begin(),raw.end(),corrupt.begin());assert(!Economy340::decodeLegacy3(corrupt,again));
 }
 std::cout<<"PASS nations355 migration: three pre-expansion WTE3 records, every wallet/unlock/inventory/XP/equipment field, preserved v3 copy, WTE4 same-size version dispatch, backup recovery and checksum rejection\n";
 Progress316 old;old.v[Progress316::Credits]=500000;old.v[Progress316::XP]=100000;Economy340 e;auto save=(temp/"n355_operations.dat").string();std::filesystem::remove(save);std::filesystem::remove(save+".bak");assert(e.load(save,old,VehicleChoice320{}));
 for(unsigned country=1;country<=5;++country)assert(e.owns(VehicleCatalog320::starter(country)));
 assert(VehicleCatalog320::starter(6)==253);for(unsigned id=249;id<253;++id)assert(!e.owns(id));
 auto credits=e.career.v[Progress316::Credits];assert(e.buy(save,249)==Economy340::OK&&e.owns(249));assert(e.career.v[Progress316::Credits]==credits-Economy340::price(249));
 assert(e.buy(save,251)==Economy340::OK&&e.owns(251)&&VehicleCatalog320::appearanceFallback(251));
 auto poor=e;poor.career.v[Progress316::Credits]=0;auto unchanged=poor.encode();assert(poor.buy(save,250)==Economy340::NoCredits&&poor.encode()==unchanged);
 Frontend340 front;const unsigned sizes[]={38,25,4},treeSizes[]={38,25,4};
 auto preview=[&](const char* name){Hud26 hud;front.garage(hud,e,VehicleCatalog320::get(e.selected));assert(hud.count<Hud26::MaxQuads);std::ofstream f(temp/(std::string("preview_")+name+".bin"),std::ios::binary);uint32_t n=hud.count;f.write(reinterpret_cast<const char*>(&n),4);f.write(reinterpret_cast<const char*>(hud.v.data()),n*4*sizeof(TankVertex));};
 for(unsigned nation=4;nation<=6;++nation){front.show(Frontend340::Fleet,StickInput{});front.nation=nation;auto fleet=front.items(e);assert(fleet.size()==sizes[nation-4]);for(unsigned v:fleet)assert(VehicleCatalog320::nation(v)==nation);
  unsigned vehicle=VehicleCatalog320::root(nation);auto tree=ResearchView352::nodes(false,vehicle);assert(tree.size()==treeSizes[nation-4]);unsigned start=ResearchView352::index(tree,vehicle);std::set<unsigned> reached{start};
  for(unsigned pass=0;pass<tree.size();++pass){auto current=reached;for(unsigned i:current)for(auto d:std::vector<std::pair<int,int>>{{1,0},{-1,0},{0,1},{0,-1}})reached.insert(ResearchView352::move(tree,i,d.first,d.second));}assert(reached.size()==tree.size());
  if(nation==6){unsigned count=99;ResearchLayout352::segments(count,6);assert(count==0);}
  e.selected=vehicle;front.show(Frontend340::Research,StickInput{});front.researchVehicle=front.cursor=vehicle;front.nation=nation;preview(nation==4?"france_tree":nation==5?"uk_tree":"china_catalogue");
  auto before=e.encode();StickInput cross;cross.cross=true;front.update(cross,false,e,save,.033f);assert(front.tab==1&&e.encode()==before);preview(nation==4?"france_modules":nation==5?"uk_modules":"china_modules");
 }
 front.window=Frontend340::None;e.selected=251;preview("china_gold_garage");
 front.show(Frontend340::Research,StickInput{});front.researchVehicle=front.cursor=249;auto press=[&](StickInput p){front.update(StickInput{},false,e,save,.033f);front.update(p,false,e,save,.033f);};StickInput right;right.r1=true;press(right);assert(front.researchVehicle==13);StickInput left;left.l1=true;press(left);assert(front.researchVehicle==249);
 bool seen[7]={};for(unsigned player:{13u,0u,127u,187u,224u,249u})for(unsigned seed=1;seed<=10;++seed){BattlePlan350 plan;plan.prepare(player,10,false,seed*355+player);assert(plan.count()==20);for(unsigned row=1;row<plan.count();++row)seen[VehicleCatalog320::nation(plan.roster[row].vehicle)]=true;}for(unsigned n=1;n<=6;++n)assert(seen[n]);
 for(unsigned i=0;i<253;++i){const auto& spec=VehicleCatalog320::get(i);auto live=UiAtlas316::cell(VehicleIcons320::get(&spec)),dead=UiAtlas316::cell(VehicleIcons320::get(&spec,true));assert(live.x==dead.x&&live.y==dead.y&&live.w==dead.w&&live.pw==dead.pw&&live.effect==0&&dead.effect==7);Hud26 h;h.sprite(VehicleIcons320::get(&spec,true),10,10,dead.w,dead.h,true);assert(h.count==1);for(unsigned k=0;k<4;++k)assert(h.v[k].z==7);}
 assert(UiFont316::index(0xe9)==167&&UiFont316::index(0xfb)==168);
 std::cout<<"PASS nations355 UI/play: France38 UK25 China4, original reachable FR/UK trees, Chinese premium catalogue without invented edges/free premiums, purchases, country wrap, mixed bots across all six countries, 253 shared dead contour quads and seven previews\n";
}
