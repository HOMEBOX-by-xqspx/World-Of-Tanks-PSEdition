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
 for(const char* name:{"economy340_test.dat","frontend350_test.dat","migration340_64.dat"}){
  auto original=root/"Temp/germany353_fixtures"/name;auto raw=bytes(original);assert(raw.size()==4096);
  auto word=[&](unsigned p){return uint32_t(raw[p])<<24|uint32_t(raw[p+1])<<16|uint32_t(raw[p+2])<<8|raw[p+3];};
  auto path=temp/(std::string("g353_")+name);for(const char* suffix:{"",".bak",".v1",".tmp",".bak.tmp"})std::filesystem::remove(path.string()+suffix);
  std::filesystem::copy_file(original,path);Economy340 e;assert(e.load(path.string(),Progress316{},VehicleChoice320{}));assert(e.valid()&&e.owns(77));
  unsigned p=8;for(unsigned i=0;i<Progress316::Count;++i,p+=4)assert(e.career.v[i]==word(p));assert(e.gold==word(p));p+=4;assert(e.selected==word(p));p+=4;
  for(unsigned n=0;n<442;++n){unsigned mapped=n<65?n:n+VehicleCatalog320::Count-65;assert(e.known(mapped)==bool(word(p+(n/32)*4)&(uint32_t(1)<<(n%32))));}
  p+=14*4;for(unsigned n=0;n<442;++n,p+=4)assert(e.quantity[n<65?n:n+VehicleCatalog320::Count-65]==word(p));
  for(unsigned n=0;n<65;++n,p+=4)assert(e.vehicleXP[n]==word(p));
  for(unsigned v=0;v<65;++v)for(unsigned slot=0;slot<5;++slot,p+=4){unsigned n=word(p);assert(e.equipped[v][slot]==(n<65?n:n+VehicleCatalog320::Count-65));}
  assert(bytes(path.string()+".v1")==raw&&bytes(original)==raw);assert(bytes(path).size()==16384);
  auto expected=e.encode();Economy340 again;assert(again.load(path.string(),Progress316{},VehicleChoice320{})&&again.encode()==expected);
  {std::ofstream f(path,std::ios::binary);f<<"bad";}assert(again.load(path.string(),Progress316{},VehicleChoice320{})&&again.encode()==expected);
  auto corrupt=raw;corrupt[200]^=1;Economy340::LegacyBytes record{};std::copy(corrupt.begin(),corrupt.end(),record.begin());assert(!Economy340::decodeLegacy(record,again));
 }
 std::cout<<"PASS germany353 migration: three pre-expansion v1 records, every wallet/unlock/inventory/XP/equipment field, untouched v1 copy, idempotent v2 reload, corrupt-primary backup and checksum rejection\n";
 Economy340 e;e.grantVehicle(13);e.grantVehicle(77);e.selected=77;e.career.v[Progress316::Credits]=500000;e.career.v[Progress316::XP]=100000;
 auto path=(temp/"g353_operations.dat").string();std::filesystem::remove(path);std::filesystem::remove(path+".bak");assert(LocalStore316::write(path+".bak",e)&&LocalStore316::save(path,e));
 unsigned count=0;auto* edges=ResearchData340::edges(count);const ResearchData340::Edge* first=nullptr;
 for(unsigned i=0;i<count;++i)if(edges[i].vehicle==77&&!e.known(edges[i].to)&&e.known(edges[i].from)){first=&edges[i];break;}assert(first);
 auto before=e;assert(e.research(path,first->to,13)==Economy340::Locked&&e.encode()==before.encode());assert(e.research(path,first->to,77)==Economy340::OK);assert(e.buy(path,first->to)==Economy340::OK);
 for(unsigned i=0;i<count;++i)if(edges[i].vehicle==77&&!e.known(edges[i].to)&&e.known(edges[i].from)&&Economy340::researchCost(edges[i])){auto poor=e;poor.vehicleXP[77]=0;poor.career.v[Progress316::XP]=0;auto saved=poor.encode();assert(poor.research(path,edges[i].to,77)==Economy340::NoExperience&&poor.encode()==saved);break;}
 auto saved=e.encode();assert(e.select((temp/"missing353"/"economy.dat").string(),77)==Economy340::WriteFailed&&e.encode()==saved);
 Frontend340 front;front.show(Frontend340::Fleet,StickInput{});front.nation=2;auto fleet=front.items(e);assert(fleet.size()==60);for(unsigned id:fleet)assert(id>=65&&id<125);
 auto tree=ResearchView352::nodes(false,77);assert(tree.size()==54);unsigned start=ResearchView352::index(tree,77);assert(tree[start].id==77);
 std::set<unsigned> reached{start};for(unsigned pass=0;pass<tree.size();++pass){auto current=reached;for(unsigned i:current)for(auto d:std::vector<std::pair<int,int>>{{1,0},{-1,0},{0,1},{0,-1}})reached.insert(ResearchView352::move(tree,i,d.first,d.second));}assert(reached.size()==54);
 front.show(Frontend340::Research,StickInput{});front.cursor=front.researchVehicle=77;front.nation=2;auto press=[&](StickInput p){front.update(StickInput{},false,e,path,.033f);return front.update(p,false,e,path,.033f);};
 auto untouched=e.encode();StickInput cross;cross.cross=true;press(cross);assert(front.tab==1&&front.researchVehicle==77&&e.encode()==untouched);StickInput back;back.triangle=true;press(back);assert(front.tab==0&&front.cursor==77);StickInput country;country.l1=true;press(country);assert(front.researchVehicle==13&&front.cursor==13);
 auto preview=[&](const char* name){Hud26 hud;front.garage(hud,e,VehicleCatalog320::get(e.selected));assert(hud.count<Hud26::MaxQuads);std::ofstream f(temp/(std::string("preview_")+name+".bin"),std::ios::binary);uint32_t n=hud.count;f.write(reinterpret_cast<const char*>(&n),4);f.write(reinterpret_cast<const char*>(hud.v.data()),n*4*sizeof(TankVertex));};
 country.l1=false;country.r1=true;press(country);preview("germany_tree");press(cross);preview("germany_modules");front.window=Frontend340::None;preview("germany_garage");
 bool germanInBattle=false;for(unsigned selected:{13u,0u,77u,65u,104u})for(unsigned team:{3u,10u}){BattlePlan350 plan;plan.prepare(selected,team,false,353+selected);assert(plan.ready&&plan.count()==team*2);for(unsigned i=1;i<plan.count();++i)germanInBattle|=VehicleCatalog320::nation(plan.roster[i].vehicle)==2;}assert(germanInBattle);
 std::cout<<"PASS germany353 play/UI: 60 German fleet entries, 54 reachable original tree nodes, country switching, non-spending view, contextual research/purchase, failure isolation, three previews and mixed-country battles\n";
}
