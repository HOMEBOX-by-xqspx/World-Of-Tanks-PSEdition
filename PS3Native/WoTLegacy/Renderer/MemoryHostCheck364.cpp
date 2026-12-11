#include "Frontend340.hpp"
#include "Tree224.hpp"
#include "Outline316.hpp"
#include "BattleVisual316.hpp"
#include "GeometryMemory364.hpp"
#include "ImageStream364.hpp"
#include "Hangar27.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <cstdlib>
#include <new>
#include <cstddef>

// Test-only accounting of requested C++ allocation sizes, including headers.
// It excludes libc/driver/audio allocations and is NOT a PS3 heap measurement.
namespace Probe364 {
 struct alignas(std::max_align_t) Header {size_t size;};
 static size_t live=0,peak=0,limit=size_t(-1);
 static void* allocate(size_t size){size_t total=(size?size:1)+sizeof(Header);if(total>limit||live>limit-total)throw std::bad_alloc();auto* p=static_cast<Header*>(std::malloc(total));if(!p)throw std::bad_alloc();p->size=total;live+=total;peak=std::max(peak,live);return p+1;}
 static void release(void* ptr){if(ptr){auto* p=static_cast<Header*>(ptr)-1;live-=p->size;std::free(p);}}
}
void* operator new(size_t n){return Probe364::allocate(n);}
void* operator new[](size_t n){return Probe364::allocate(n);}
void operator delete(void* p)noexcept{Probe364::release(p);}
void operator delete[](void* p)noexcept{Probe364::release(p);}
void operator delete(void* p,size_t)noexcept{Probe364::release(p);}
void operator delete[](void* p,size_t)noexcept{Probe364::release(p);}

static uint64_t hashBytes(const void* ptr,size_t n){const auto* p=static_cast<const unsigned char*>(ptr);uint64_t h=1469598103934665603ull;for(size_t i=0;i<n;++i){h^=p[i];h*=1099511628211ull;}return h;}
template<class T> static uint64_t hashVector(const std::vector<T>& v){return hashBytes(v.data(),v.size()*sizeof(T));}
struct Snapshot364 {int kind,tx,tz;std::string texture;Bounds241 bounds;size_t nv,ni;uint64_t vh,ih;};
static Snapshot364 snapshot(const RBatch& b){return {b.kind,b.tx,b.tz,b.texture,b.bounds,b.vertices.size(),b.indices.size(),hashVector(b.vertices),hashVector(b.indices)};}
static void checkBounds(const Bounds241& a,const Bounds241& b){assert(a.valid==b.valid);for(unsigned i=0;i<3;++i){assert(a.center[i]==b.center[i]);assert(a.extent[i]==b.extent[i]);}}
static std::vector<RVec> oldNormals(const RBatch& b){
 using Key=std::array<int,3>;auto key=[](const TankVertex& p){return Key{{int(std::lround(p.x*10000)),int(std::lround(p.y*10000)),int(std::lround(p.z*10000))}};};
 std::map<Key,RVec> sums;double volume=0;
 for(size_t i=0;i+2<b.indices.size();i+=3){const auto& a=b.vertices[b.indices[i]];const auto& c=b.vertices[b.indices[i+1]];const auto& d=b.vertices[b.indices[i+2]];RVec u{c.x-a.x,c.y-a.y,c.z-a.z},v{d.x-a.x,d.y-a.y,d.z-a.z},n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};volume+=double(a.x)*n.x+double(a.y)*n.y+double(a.z)*n.z;for(unsigned j=0;j<3;++j){auto& s=sums[key(b.vertices[b.indices[i+j]])];s.x+=n.x;s.y+=n.y;s.z+=n.z;}}
 std::vector<RVec> result;float sign=volume<0?-1.f:1.f;for(const auto& p:b.vertices){auto n=sums[key(p)];float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);if(len<1e-7f)n={0,1,0};else n={n.x*sign/len,n.y*sign/len,n.z*sign/len};result.push_back(n);}return result;
}
static void checkStream(const std::filesystem::path& path,ImageStream364::Workspace& workspace){
 std::ifstream f(path,std::ios::binary|std::ios::ate);assert(f);size_t n=size_t(f.tellg());f.seekg(0);std::vector<unsigned char> bytes(n);assert(f.read(reinterpret_cast<char*>(bytes.data()),n));ImageData316 old;assert(ImageData316::inspect(path.generic_string(),bytes,old));
 ImageStream364 stream;assert(stream.open(path.generic_string(),path.generic_string()));assert(stream.info.width==old.width&&stream.info.height==old.height&&stream.info.alphaRef==old.alphaRef&&stream.info.rgba==old.rgba);
 std::vector<uint32_t> pixels(size_t(old.width)*old.height);assert(stream.decode(pixels.data(),pixels.size(),workspace));for(size_t i=0;i<pixels.size();++i)assert(pixels[i]==old.pixel(bytes.data(),i));
}
int main(int argc,char** argv){
 assert(argc==2);auto tmp=std::filesystem::path(argv[1]);auto root=tmp.parent_path().parent_path();auto dir=(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Runtime").generic_string();
 ImageStream364::Workspace workspace;unsigned textures=0;std::set<std::string> seen;
 // Exercise every installed texture, including shared vehicle hashes, six map
 // namespaces, transparent RGB/RGBA, non-square images and the 2048x1024 HUD.
 for(const auto& entry:std::filesystem::recursive_directory_iterator(root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Texture"))if(entry.path().extension()==".hbtx"){checkStream(entry.path(),workspace);++textures;}
 auto broken=tmp/"broken_a128.hbtx";{std::ofstream f(broken,std::ios::binary);f.write("HBA4\0\1\0\1",8);f.put(0);}ImageStream364 bad;assert(!bad.open(broken.generic_string(),broken.generic_string()));
 {std::ofstream f(broken,std::ios::binary|std::ios::trunc);f.write("HBA4\0\1\0\1",8);f.write("abcd",4);}assert(!bad.open(broken.generic_string(),"invalid.hbtx"));assert(bad.open(broken.generic_string(),broken.generic_string()));uint32_t pixel=0;assert(!bad.decode(&pixel,2,workspace));assert(bad.decode(&pixel,1,workspace)&&pixel==0x64616263u);
 std::cout<<"PASS memory364 streamed pixels identical for "<<textures<<" textures; malformed files/alpha/size rejected; fixed workspace="<<sizeof workspace<<"\n"<<std::flush;
 {
  MapSpace356::active=0;const size_t live=Probe364::live;unsigned visited=0;
  {RsxScene failed;assert(!failed.load(dir,{},nullptr,[&](RBatch&,size_t){return ++visited<3;}));assert(visited==3&&failed.batches.empty());}
  assert(Probe364::live==live);visited=0;
  try{RsxScene failed;failed.load(dir,{},nullptr,[&](RBatch&,size_t)->bool{if(++visited==3)throw std::bad_alloc();return true;});assert(false);}catch(const std::bad_alloc&){assert(visited==3);}
  assert(Probe364::live==live);
 }
 std::cout<<"PASS memory364 interrupted world upload: false/bad_alloc leave no committed partial scene or C++ allocation residue\n"<<std::flush;
 // Compare the bounded normal workspace with the previous algorithm for every
 // stock vehicle, independent of which random rosters are selected below.
 unsigned normalParts=0;size_t maxOutline=0;
 {Outline316::Workspace scratch;for(unsigned v=0;v<VehicleCatalog320::Count;++v){TankMesh mesh;assert(mesh.load(dir+"/"+VehicleCatalog320::get(v).mesh));for(const auto& p:mesh.parts){RBatch b;b.vertices=p.vertices;b.indices=p.indices;auto reference=oldNormals(b);const auto& bounded=Outline316::normals(b,scratch);assert(reference.size()==bounded.size());for(size_t i=0;i<reference.size();++i){assert(reference[i].x==bounded[i].x&&reference[i].y==bounded[i].y&&reference[i].z==bounded[i].z);}++normalParts;maxOutline=std::max(maxOutline,scratch.bytes());}}}
 std::cout<<"PASS memory364 outline normals bit-identical: 253 stock vehicles, parts="<<normalParts<<" workspace_max="<<maxOutline<<"\n"<<std::flush;
 unsigned scenarios=0;size_t peakNew=0,maxBefore=0,maxRetained=0;std::array<unsigned,10> players{};
 for(unsigned v=0;v<VehicleCatalog320::Count;++v){const auto& spec=VehicleCatalog320::get(v);if(VehicleCatalog320::battleEligible(v)&&spec.tier>=1&&spec.tier<=10)players[spec.tier-1]=v;}
 for(unsigned map:{0u,1u,2u,3u,4u,5u,2u,0u})for(unsigned player:players)for(unsigned team:{3u,10u}){
  MapSpace356::active=map;BattlePlan350 plan;plan.prepare(player,team,false,3640+map*31+player+team,map+1);std::vector<const VehicleSpec320*> models;for(unsigned i=1;i<plan.count();++i)models.push_back(&plan.spec(i));std::vector<Snapshot364> expected;size_t oldGeometry=0;RVec muzzle{},direction{};TurretDebris316 oldDebris;
  {RsxScene old;assert(old.load(dir,{},&plan.spec(0)));assert(old.addTankModels(dir,models));Trees224 trees;assert(trees.load(dir+"/trees224.htr",old.batches));assert(old.enablePhysics(dir));for(const auto& b:old.batches)expected.push_back(snapshot(b));oldGeometry=GeometryMemory364::bytes(old);assert(old.muzzle(muzzle,direction));oldDebris.begin(old,old.body,0,0);}
  // A deliberately bounded host C++ allocation budget. Mock GPU index arrays
  // are included here, making this stricter than CPU-only geometry accounting.
  Probe364::limit=64*1024*1024;Probe364::peak=Probe364::live;const size_t liveBefore=Probe364::live;
  {
   // Reserve additional pressure for resident game systems; this is a synthetic
   // stress allowance, not a reconstruction of actual PS3 audio/libc memory.
   std::vector<unsigned char> residentPressure(32*1024*1024,0);
   RsxScene scene;std::vector<std::vector<uint16_t>> gpuIndices;size_t streamed=0;
   auto upload=[&](RBatch& b,size_t j){assert(j<expected.size());const auto& e=expected[j];assert(e.vh==hashVector(b.vertices)&&e.ih==hashVector(b.indices));checkBounds(e.bounds,b.bounds);if(gpuIndices.size()<=j)gpuIndices.resize(j+1);gpuIndices[j]=b.indices;streamed+=b.vertices.capacity()*sizeof(TankVertex);std::vector<TankVertex>().swap(b.vertices);return true;};
   assert(scene.load(dir,{},&plan.spec(0),upload));assert(scene.addTankModels(dir,models));Trees224 trees;assert(trees.load(dir+"/trees224.htr",scene.batches));assert(scene.enablePhysics(dir));
   unsigned envBase=0;while(envBase<scene.batches.size()&&scene.batches[envBase].kind<4)++envBase;Combat24 combat;assert(combat.load(dir+"/damage24.hds",scene,envBase,scene.batches.size(),trees.instances.size()));auto keep=GeometryMemory364::retainedIndices(scene.batches.size(),combat.spans);gpuIndices.resize(scene.batches.size());
   const auto before=GeometryMemory364::bytes(scene)+streamed;assert(before==oldGeometry);assert(scene.batches.size()==expected.size());
   {Outline316::Workspace scratch;for(unsigned pass=0;pass<2;++pass)for(size_t j=0;j<scene.batches.size();++j){auto& b=scene.batches[j];bool tank=b.kind>=1&&b.kind<=3;if(tank!=(pass==1))continue;const auto& e=expected[j];assert(b.kind==e.kind&&b.texture==e.texture&&b.tx==e.tx&&b.tz==e.tz);assert(b.indices.size()==e.ni&&hashVector(b.indices)==e.ih);if(!b.vertices.empty())assert(hashVector(b.vertices)==e.vh);if(!b.bounds.valid)b.bounds=Bounds241::from(b.vertices);if(e.bounds.valid)checkBounds(e.bounds,b.bounds);if(gpuIndices[j].empty())gpuIndices[j]=b.indices;if(tank)Outline316::normals(b,scratch);GeometryMemory364::release(b,keep[j]!=0);}}
   const size_t retained=GeometryMemory364::bytes(scene);assert(retained<oldGeometry/2);maxBefore=std::max(maxBefore,oldGeometry);maxRetained=std::max(maxRetained,retained);
   // Destroy every destructible owner, then restore: the GPU index ranges must
   // still be recoverable byte-for-byte from retained CPU data.
   auto writer=[&](const DamageSpan24& s,bool show){auto* dst=gpuIndices[s.batch].data()+s.first;if(show)std::copy_n(scene.batches[s.batch].indices.data()+s.first,s.count,dst);else std::fill_n(dst,s.count,uint16_t(0));};
   auto verify=[&](){for(const auto& s:combat.spans){bool show=(scene.collision.destroyed[s.owner]!=0)==(s.variant!=0);for(unsigned i=0;i<s.count;++i)assert(gpuIndices[s.batch][s.first+i]==(show?scene.batches[s.batch].indices[s.first+i]:0));}};
   combat.apply(scene,writer,true);verify();for(size_t i=0;i<scene.collision.destroyed.size();++i)if(scene.collision.types[i])scene.collision.destroyed[i]=1;combat.apply(scene,writer);verify();std::fill(scene.collision.destroyed.begin(),scene.collision.destroyed.end(),0);combat.apply(scene,writer);verify();
   RVec p{},d{};assert(scene.muzzle(p,d));assert(p.x==muzzle.x&&p.y==muzzle.y&&p.z==muzzle.z&&d.x==direction.x&&d.y==direction.y&&d.z==direction.z);
   TurretDebris316 debris;debris.begin(scene,scene.body,0,0);assert(debris.active==oldDebris.active);if(debris.active){assert(debris.contactCount==oldDebris.contactCount);for(unsigned i=0;i<debris.contactCount;++i){assert(debris.contacts[i].x==oldDebris.contacts[i].x&&debris.contacts[i].y==oldDebris.contacts[i].y&&debris.contacts[i].z==oldDebris.contacts[i].z);}for(unsigned i=0;i<300;++i)debris.step(scene,1.f/30);assert(std::isfinite(debris.position.y));}
   auto height=[&](float x,float z,float& h){return scene.renderHeight(x,z,h);};Bots25 bots;bots.configure(plan);assert(bots.spawn(height,scene.collision,scene.body,true)==plan.count()-1);assert(bots.prepareNavigation(height,scene.collision));
   for(unsigned frame=0;frame<90;++frame){bots.step(height,scene.collision,scene.body,1.f/30,[&](const Bot25& bot,RVec& mp,RVec& md){return scene.tankMuzzle(bot.body,bot.aim,bot.elevation,mp,md);});bots.tickBattle(height,scene.collision,scene.body,1.f/30,0);assert(bots.navigation.lastExpanded<=96&&bots.maxVisionChecks<=8);}
   peakNew=std::max(peakNew,Probe364::peak);++scenarios;
   std::cout<<"PASS memory364 map="<<map<<" player="<<player<<" team="<<team<<" before="<<oldGeometry<<" retained="<<retained<<" streamed_vertices="<<streamed<<" host_cpp_requested_peak="<<Probe364::peak<<"\n"<<std::flush;
  }
  assert(Probe364::live==liveBefore);Probe364::limit=size_t(-1);
 }
 MapSpace356::active=0;std::cout<<"PASS memory364 scenarios="<<scenarios<<" max_geometry_before="<<maxBefore<<" max_retained="<<maxRetained<<" max_host_cpp_requested="<<peakNew<<" budget=67108864 resident_pressure=33554432 repeated_cleanup=PASS; host only, not PS3 heap/FPS\n";
}
