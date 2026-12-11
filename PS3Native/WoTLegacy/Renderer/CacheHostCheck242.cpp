// Host mock: actual cache logic, simulated allocations, files and fences.
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdio>
#include <algorithm>
#define WOT_STREAM242 1
#define WOT_CACHE_HOST_TEST 1
using u32=uint32_t;
struct Image{std::shared_ptr<std::vector<unsigned char>> owner;unsigned char* pixels=nullptr;};
struct RsxScene{struct Batch{int kind;std::string texture;int tx,tz;};std::vector<Batch>batches;};
static int ctx=0, fences=0, reads=0;static bool broken=false;
static double now(){static double t=0;return t+=.001;}
static void rsxFinish(int,u32){++fences;}
static bool allocateImage(int w,int h,Image& im){im.owner=std::make_shared<std::vector<unsigned char>>(w*h*4);im.pixels=im.owner->data();return true;}
static bool uploadImage(const std::string&,Image& im){return allocateImage(64,64,im);}
static bool validImage(const std::vector<unsigned char>&,unsigned,unsigned){return false;}
static void copyImage(const std::vector<unsigned char>&,Image&){}
static bool read(const std::string& file,std::vector<unsigned char>& out){++reads;assert(file.substr(file.size()-5)==".hbar");int w=file.find("_128.")!=std::string::npos?128:file.find("_256.")!=std::string::npos?256:512;out.assign(8+w*w*4,77);std::memcpy(out.data(),"HBAR",4);out[4]=out[6]=w>>8;out[5]=out[7]=w&255;if(broken)out.pop_back();return true;}
#include "TextureCache22.hpp"
int main(){RsxScene scene;for(int x=-5;x<5;x++)for(int z=-5;z<5;z++)scene.batches.push_back({0,std::to_string(x)+"x"+std::to_string(z)+".hbtx",x,z});std::map<std::string,Image> base;TextureCache22 c;unsigned progress=0;assert(c.init("dir",scene,base,[&](unsigned done,unsigned total){assert(total==149&&done==progress+1);progress=done;}));assert(progress==149);assert(c.slots.size()==49&&base.size()==100);for(int i=0;i<60;i++)c.update("dir",0,0);assert(c.uploads==49&&reads==49&&c.replans==1&&c.complete&&fences==0);for(auto&s:c.slots){assert(!s.key.empty());assert(s.image.pixels[0]==77);assert(s.image.pixels[s.size*s.size*4-1]==77);}c.update("dir",0,0);assert(reads==49&&c.replans==1);broken=true;c.update("dir",400,400);assert(c.failures==1&&c.uploads==49);broken=false;for(int i=0;i<60;i++)c.update("dir",400,400);assert(c.complete&&c.replans==2&&c.uploads>49&&fences==int(c.uploads-49));for(auto&r:c.desired){assert(std::any_of(c.slots.begin(),c.slots.end(),[&](auto&s){return r.key==s.key&&r.size==s.size;}));}auto up=c.uploads;c.resetStats();c.update("dir",400,400);assert(c.uploads==up&&c.replans==0&&c.intervalUploads==0);puts("cache mock passed: 100 tiles, 49 slots, initial fill, stationary, movement, corrupt input retry, fence, stats");}
