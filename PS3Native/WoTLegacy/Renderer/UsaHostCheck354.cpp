#include "Frontend340.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <set>

static std::vector<unsigned char> bytes(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
int main(int argc,char** argv){
 assert(argc==2);auto temp=std::filesystem::path(argv[1]),root=temp.parent_path().parent_path();
 assert(VehicleCatalog320::Count==253&&ResearchData340::Count==1670);
 assert(UiFont316::index(0xe4)==164&&UiFont316::index(0xf6)==165&&UiFont316::index(0x2116)==166);
 const auto* utf=reinterpret_cast<const unsigned char*>(u8"\u00e4\u00f6\u2116");assert(Hud26::codepoint(utf)==0xe4&&Hud26::codepoint(utf)==0xf6&&Hud26::codepoint(utf)==0x2116&&!*utf);
 for(unsigned i=0;i<VehicleCatalog320::Count;++i){auto id=VehicleIcons320::get(&VehicleCatalog320::get(i));auto c=UiAtlas316::cell(id);Hud26 h;
  h.sprite(id,100,100,c.w,c.h);assert(h.count==1);assert(std::abs((h.v[0].x+1)*640-(100+c.ox))<.001f&&std::abs((1-h.v[0].y)*360-(100+c.oy))<.001f);
  assert(std::abs(h.v[0].u-c.x/2048)<.00001f);h.count=0;h.sprite(id,100,100,c.w,c.h,true);assert(h.count==1&&std::abs((h.v[0].x+1)*640-(100+c.w-c.ox-c.pw))<.001f&&h.v[0].u>h.v[1].u);
 }
 for(const char* name:{"economy340_test.dat","frontend350_test.dat","migration340_124.dat"}){
  auto original=root/"Temp/usa354_fixtures"/name;auto raw=bytes(original);assert(raw.size()==8192);
  auto word=[&](unsigned p){return uint32_t(raw[p])<<24|uint32_t(raw[p+1])<<16|uint32_t(raw[p+2])<<8|raw[p+3];};
  auto path=temp/(std::string("u354_")+name);for(const char* suffix:{"",".bak",".v1",".tmp",".bak.tmp"})std::filesystem::remove(path.string()+suffix);
  std::filesystem::copy_file(original,path);Economy340 e;assert(e.load(path.string(),Progress316{},VehicleChoice320{}));assert(e.valid()&&e.owns(127));
  unsigned p=8;for(unsigned i=0;i<Progress316::Count;++i,p+=4)assert(e.career.v[i]==word(p));assert(e.gold==word(p));p+=4;assert(e.selected==word(p));p+=4;
  for(unsigned n=0;n<817;++n){unsigned mapped=n<125?n:n+VehicleCatalog320::Count-125;assert(e.known(mapped)==bool(word(p+(n/32)*4)&(uint32_t(1)<<(n%32))));}
  p+=26*4;for(unsigned n=0;n<817;++n,p+=4)assert(e.quantity[n<125?n:n+VehicleCatalog320::Count-125]==word(p));
  for(unsigned n=0;n<125;++n,p+=4)assert(e.vehicleXP[n]==word(p));
  for(unsigned v=0;v<125;++v)for(unsigned slot=0;slot<5;++slot,p+=4){unsigned n=word(p);assert(e.equipped[v][slot]==(n<125?n:n+VehicleCatalog320::Count-125));}
  assert(bytes(path.string()+".v2")==raw&&bytes(original)==raw);assert(bytes(path).size()==16384);
  auto expected=e.encode();Economy340 again;assert(again.load(path.string(),Progress316{},VehicleChoice320{})&&again.encode()==expected);
  {std::ofstream f(path,std::ios::binary);f<<"bad";}assert(again.load(path.string(),Progress316{},VehicleChoice320{})&&again.encode()==expected);
  auto corrupt=raw;corrupt[200]^=1;Economy340::LegacyBytes2 record{};std::copy(corrupt.begin(),corrupt.end(),record.begin());assert(!Economy340::decodeLegacy2(record,again));
 }
 std::cout<<"PASS usa354 migration: three pre-USA v2 records, every wallet/unlock/inventory/XP/equipment field, untouched v2 copy, idempotent v3 reload, corrupt-primary backup and checksum rejection\n";
 Economy340 e;e.grantVehicle(13);e.grantVehicle(127);e.selected=127;e.career.v[Progress316::Credits]=500000;e.career.v[Progress316::XP]=100000;
 auto path=(temp/"u354_operations.dat").string();std::filesystem::remove(path);std::filesystem::remove(path+".bak");assert(LocalStore316::write(path+".bak",e)&&LocalStore316::save(path,e));
 unsigned count=0;auto* edges=ResearchData340::edges(count);const ResearchData340::Edge* first=nullptr;
 for(unsigned i=0;i<count;++i)if(edges[i].vehicle==127&&!e.known(edges[i].to)&&e.known(edges[i].from)){first=&edges[i];break;}assert(first);
 auto before=e;assert(e.research(path,first->to,13)==Economy340::Locked&&e.encode()==before.encode());assert(e.research(path,first->to,127)==Economy340::OK);assert(e.buy(path,first->to)==Economy340::OK);
 for(unsigned i=0;i<count;++i)if(edges[i].vehicle==127&&!e.known(edges[i].to)&&e.known(edges[i].from)&&Economy340::researchCost(edges[i])){auto poor=e;poor.vehicleXP[127]=0;poor.career.v[Progress316::XP]=0;auto saved=poor.encode();assert(poor.research(path,edges[i].to,127)==Economy340::NoExperience&&poor.encode()==saved);break;}
 auto saved=e.encode();assert(e.select((temp/"missing353"/"economy.dat").string(),127)==Economy340::WriteFailed&&e.encode()==saved);
 Frontend340 front;front.show(Frontend340::Fleet,StickInput{});front.nation=3;auto fleet=front.items(e);assert(fleet.size()==61);for(unsigned id:fleet)assert(id>=125&&id<186);
 auto tree=ResearchView352::nodes(false,127);assert(tree.size()==58);unsigned start=ResearchView352::index(tree,127);assert(tree[start].id==127);
 std::set<unsigned> reached{start};for(unsigned pass=0;pass<tree.size();++pass){auto current=reached;for(unsigned i:current)for(auto d:std::vector<std::pair<int,int>>{{1,0},{-1,0},{0,1},{0,-1}})reached.insert(ResearchView352::move(tree,i,d.first,d.second));}assert(reached.size()==58);
 front.show(Frontend340::Research,StickInput{});front.cursor=front.researchVehicle=127;front.nation=3;auto press=[&](StickInput p){front.update(StickInput{},false,e,path,.033f);return front.update(p,false,e,path,.033f);};
 auto untouched=e.encode();StickInput cross;cross.cross=true;press(cross);assert(front.tab==1&&front.researchVehicle==127&&e.encode()==untouched);StickInput back;back.triangle=true;press(back);assert(front.tab==0&&front.cursor==127);StickInput country;country.l1=true;press(country);assert(front.researchVehicle==77&&front.cursor==77);
 auto preview=[&](const char* name){Hud26 hud;front.garage(hud,e,VehicleCatalog320::get(e.selected));assert(hud.count<Hud26::MaxQuads);std::ofstream f(temp/(std::string("preview_")+name+".bin"),std::ios::binary);uint32_t n=hud.count;f.write(reinterpret_cast<const char*>(&n),4);f.write(reinterpret_cast<const char*>(hud.v.data()),n*4*sizeof(TankVertex));};
 country.l1=false;country.r1=true;press(country);preview("usa_tree");press(cross);preview("usa_modules");front.window=Frontend340::None;preview("usa_garage");
 bool germanInBattle=false;for(unsigned selected:{13u,0u,77u,65u,104u})for(unsigned team:{3u,10u}){BattlePlan350 plan;plan.prepare(selected,team,false,353+selected);assert(plan.ready&&plan.count()==team*2);for(unsigned i=1;i<plan.count();++i){assert(VehicleCatalog320::battleEligible(plan.roster[i].vehicle));germanInBattle|=VehicleCatalog320::nation(plan.roster[i].vehicle)==3;}}assert(germanInBattle);
 std::cout<<"PASS usa354 play/UI: 61 USA fleet entries, 58 reachable original tree nodes, country switching, non-spending view, contextual research/purchase, failure isolation, three previews and mixed-country battles\n";
}
