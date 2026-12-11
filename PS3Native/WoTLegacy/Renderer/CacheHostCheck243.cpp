#include <vector>
#include <string>
#include <map>
#include <memory>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <atomic>
#include <thread>
#include <chrono>
#define WOT_STREAM242 1
#define WOT_ASYNC243 1
#define WOT_CACHE_HOST_TEST 1
using u32=uint32_t;
struct Image{std::shared_ptr<std::vector<unsigned char>> owner;unsigned char* pixels=nullptr;};
struct RsxScene{struct Batch{int kind;std::string texture;int tx,tz;};std::vector<Batch>batches;};
static int ctx=0,fences=0;
static std::atomic<int> reads{0};
static std::atomic<bool> blocked{false},broken{false},entered{false};
static auto mainId=std::this_thread::get_id();
static double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static void rsxFinish(int,u32){assert(std::this_thread::get_id()==mainId);++fences;}
static bool allocateImage(int w,int h,Image& im){im.owner=std::make_shared<std::vector<unsigned char>>(w*h*4);im.pixels=im.owner->data();return true;}
static bool uploadImage(const std::string&,Image& im){return allocateImage(64,64,im);}
static bool validImage(const std::vector<unsigned char>&,unsigned,unsigned){return false;}
static void copyImage(const std::vector<unsigned char>&,Image&){}
static bool read(const std::string& file,std::vector<unsigned char>& out){++reads;entered=true;while(blocked)std::this_thread::sleep_for(std::chrono::milliseconds(1));assert(file.substr(file.size()-5)==".hbar");int w=file.find("_128.")!=std::string::npos?128:file.find("_256.")!=std::string::npos?256:512;out.assign(8+w*w*4,77);std::memcpy(out.data(),"HBAR",4);out[4]=out[6]=w>>8;out[5]=out[7]=w&255;if(broken)out.pop_back();return true;}
#include "TextureCache22.hpp"
template<class F> static void until(F fn){auto deadline=now()+10;while(!fn()){assert(now()<deadline);std::this_thread::sleep_for(std::chrono::milliseconds(1));}}
int main(){RsxScene scene;for(int x=-5;x<5;x++)for(int z=-5;z<5;z++)scene.batches.push_back({0,std::to_string(x)+"x"+std::to_string(z)+".hbtx",x,z});std::map<std::string,Image> base;TextureCache22 c;assert(c.init("dir",scene,base)&&c.reader.enabled);assert(c.slots.size()==49&&base.size()==100);
 blocked=true;c.update("dir",0,0);until([]{return entered.load();});for(int i=0;i<100;i++)c.update("dir",0,0);assert(c.uploads==0&&c.busyFrames>=100&&reads==1);assert(&c.choose(c.desired.front().key,base)==&base.at(c.desired.front().key));
 // Teleport while old request is blocked. Must drop obsolete result.
 c.update("dir",440,440);blocked=false;until([&]{return c.reader.ready();});c.update("dir",440,440);assert(c.discarded==1&&c.uploads==0);
 until([&]{c.update("dir",440,440);return c.complete;});assert(c.uploads==49&&fences==0);for(auto&s:c.slots){assert(!s.key.empty()&&s.image.pixels[0]==77&&s.image.pixels[s.size*s.size*4-1]==77);}auto n=reads.load();for(int i=0;i<100;i++)c.update("dir",440,440);assert(reads==n);
 broken=true;c.update("dir",-440,-440);until([&]{return c.reader.ready();});c.update("dir",-440,-440);assert(c.failures==1&&c.uploads==49);broken=false;
 until([&]{c.update("dir",-440,-440);return c.complete;});assert(c.uploads>49&&fences==int(c.uploads-49));for(auto&r:c.desired)assert(c.resident(r.key,r.size));
 c.resetStats();c.update("dir",-440,-440);assert(c.replans==0&&c.intervalUploads==0&&c.queued==0);c.reader.stop();assert(!c.reader.enabled&&!c.reader.worker.joinable());
 // Regression: synchronous fallback with identical texture format.
 c.update("dir",0,0);assert(c.intervalUploads==1);for(int i=0;i<60;i++)c.update("dir",0,0);assert(c.complete);puts("async cache mock passed: nonblocking reads, stale discard, base fallback, 49 slots, stationary, corrupt retry, RSX fences, shutdown, synchronous fallback");}
