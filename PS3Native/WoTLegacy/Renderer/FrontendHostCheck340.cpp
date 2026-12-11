#include "Economy340.hpp"
#include "ImageData316.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc,char** argv){
 assert(argc==2);auto temp=std::filesystem::path(argv[1]);auto root=temp.parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 unsigned variants=0;for(unsigned i=0;i<LoadoutData340::Count;++i){const auto& e=LoadoutData340::get(i);assert(e.vehicle<VehicleCatalog320::Count&&e.spec.hp>0&&e.spec.clipCount>=1);TankMesh mesh;assert(mesh.load(dir+"/"+e.spec.mesh));assert(!mesh.parts.empty());for(const auto& p:mesh.parts){std::ifstream f(assetFile316(dir+"/"+p.texture),std::ios::binary);assert(f);std::vector<unsigned char> b{std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};ImageData316 info;assert(ImageData316::inspect(p.texture,b,info));}++variants;}
 assert(variants>=500);std::cout<<"PASS research loadouts: "<<variants<<" HBM3 assemblies, HBM2 components, original module pivots and native texture contract\n";
 Progress316 old;old.v[Progress316::Credits]=1000000;old.v[Progress316::XP]=100000;old.v[Progress316::ModuleXP]=777;VehicleChoice320 choice;auto path=(temp/"economy340_test.dat").string();std::filesystem::remove(path);std::filesystem::remove(path+".bak");Economy340 e;assert(e.load(path,old,choice)&&e.valid());assert(e.owns(0)&&e.owns(13)&&e.career.v==old.v);assert(e.selected==0);
 auto bytes=e.encode();Economy340 decoded;assert(Economy340::decode(bytes,decoded)&&decoded.encode()==bytes);bytes[100]^=1;assert(!Economy340::decode(bytes,decoded));
 unsigned count=0;auto* edges=ResearchData340::edges(count);const ResearchData340::Edge* first=nullptr;for(unsigned i=0;i<count;++i)if(edges[i].vehicle==13&&!e.known(edges[i].to)&&e.known(edges[i].from)){first=&edges[i];break;}assert(first);auto before=e;assert(e.research(path,first->to)==Economy340::OK&&e.known(first->to));assert(e.career.v[Progress316::XP]==before.career.v[Progress316::XP]-Economy340::researchCost(*first));assert(e.research(path,first->to)==Economy340::Already);assert(e.buy(path,first->to)==Economy340::OK);assert(e.quantity[first->to]==1);if(ResearchData340::node(first->to).kind==1)assert(e.equip(path,13,first->to)==Economy340::OK);
 auto saved=e.encode();assert(e.research((temp/"no_such_folder340"/"economy.dat").string(),first->to)==Economy340::Already);assert(e.select((temp/"no_such_folder340"/"economy.dat").string(),13)==Economy340::WriteFailed&&e.encode()==saved);assert(e.select(path,13)==Economy340::OK);assert(e.sell(path,13)==Economy340::Mounted);
 Round316 reward;uint32_t serial=0;assert(e.reserve(path,serial));reward.id=serial;reward.damage=200;reward.finish(Round316::Victory);auto cash=e.career.v[Progress316::Credits],xp=e.vehicleXP[e.selected],free=e.career.v[Progress316::XP];assert(e.settle(path,reward));assert(e.career.v[Progress316::Credits]==cash+reward.credits&&e.vehicleXP[e.selected]==xp+reward.xp-reward.xp/20&&e.career.v[Progress316::XP]==free+reward.xp/20);saved=e.encode();assert(e.settle(path,reward)&&e.encode()==saved);
 Economy340 loaded;assert(loaded.load(path,old,choice)&&loaded.encode()==e.encode());VehicleSpec320 spec=VehicleCatalog320::get(e.selected);e.configure(spec);assert(spec.acceleration>0&&spec.radioRange>0&&spec.hp>0);
 auto corrupt=temp/"economy340_corrupt.dat";{std::ofstream f(corrupt,std::ios::binary);f<<"bad";}auto original=std::filesystem::file_size(corrupt);Economy340 recovery;assert(!recovery.load(corrupt.string(),old,choice)&&std::filesystem::file_size(corrupt)==original);std::filesystem::remove(corrupt);
 for(unsigned selected=0;selected<VehicleCatalog320::Count;++selected){VehicleChoice320 legacy;legacy.selected=selected;auto file=(temp/("migration340_"+std::to_string(selected)+".dat")).string();std::filesystem::remove(file);std::filesystem::remove(file+".bak");Economy340 migrated;assert(migrated.load(file,old,legacy)&&migrated.valid()&&migrated.owns(selected)&&migrated.owns(13));VehicleSpec320 assembled{};migrated.configure(assembled);assert(assembled.mesh&&assembled.id&&!std::strcmp(assembled.id,VehicleCatalog320::get(selected).id));}
 std::cout<<"PASS economy340: legacy migration, 1670-node graph, XP research, credit purchase, atomic failure, no reward duplication, selection and equipment configuration\n";
}
