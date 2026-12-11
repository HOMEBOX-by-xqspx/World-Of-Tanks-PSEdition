#pragma once
#include "WorldLod.hpp"
#include <functional>
#include "PackedTerrain242.hpp"
#ifndef WOT_ASYNC243
#define WOT_ASYNC243 0
#endif
#if WOT_ASYNC243
#include "TerrainReader243.hpp"
#endif
// Same PPC barrier as Stage 24.1. Host-only mock does not access RSX.
inline void terrainSync242(){
#ifndef WOT_CACHE_HOST_TEST
 asm volatile("sync" ::: "memory");
#endif
}
// Uses fixed RSX slots, not allocate/free on every tile transition.
struct TextureCache22 {
 struct Slot {int size;std::string key;Image image;};
 std::vector<Slot> slots;std::vector<LodTile> tiles;std::vector<LodRequest> desired;
 unsigned uploads=0,failures=0;u32 fence=100;
 double planTime=0,readTime=0,fenceTime=0,copyTime=0;unsigned replans=0,intervalUploads=0;
 bool planned=false,complete=false;float planX=0,planZ=0;std::vector<unsigned char> staging;
 #if WOT_ASYNC243
 TerrainReader243 reader;double workerTime=0;unsigned queued=0,discarded=0,busyFrames=0,completedReads=0;
#endif
 void resetStats(){planTime=readTime=fenceTime=copyTime=0;replans=intervalUploads=0;
#if WOT_ASYNC243
 workerTime=0;queued=discarded=busyFrames=completedReads=0;
#endif
 }
 static std::string path(const std::string& dir,const std::string& key,int size){return dir+"/"+(size==512?key:key.substr(0,key.size()-5)+"_"+std::to_string(size)+".hbtx");}
 bool init(const std::string& dir,const RsxScene& scene,std::map<std::string,Image>& base,const std::function<void(unsigned,unsigned)>& progress={}){
  unsigned done=0,total=49;for(const auto& b:scene.batches)if(b.kind==0)++total;
  for(auto& b:scene.batches)if(b.kind==0){tiles.push_back({b.texture,b.tx,b.tz});Image im;if(!uploadImage(path(dir,b.texture,64),im))return false;base.emplace(b.texture,im);if(progress)progress(++done,total);}
  for(int size:{512,256,128})for(int i=0;i<(size==512?9:size==256?16:24);i++){Slot slot{size,"",{}};if(!allocateImage(size,size,slot.image))return false;slots.push_back(slot);if(progress)progress(++done,total);}
#if WOT_ASYNC243
 reader.start();
#endif
 return true;
 }
#if WOT_ASYNC243
 bool wanted(const std::string& key,int size)const{for(const auto& d:desired)if(d.size==size&&d.key==key)return true;return false;}
 bool resident(const std::string& key,int size)const{for(const auto& s:slots)if(s.size==size&&s.key==key)return true;return false;}
 Slot* victim(int size){for(auto& s:slots)if(s.size==size&&!wanted(s.key,size))return &s;return nullptr;}
 void updateAsync(const std::string& dir){
  if(reader.ready()){
   workerTime+=reader.elapsed;++completedReads;
   if(!wanted(reader.key,reader.size)||resident(reader.key,reader.size)){++discarded;}
   else if(!reader.ok){++failures;}
   else if(auto* s=victim(reader.size)){
    double start=now();if(!s->key.empty())rsxFinish(ctx,++fence);fenceTime+=now()-start;
    start=now();std::memcpy(s->image.pixels,reader.bytes.data()+8,reader.bytes.size()-8);terrainSync242();copyTime+=now()-start;
    s->key=reader.key;++uploads;++intervalUploads;
   }else ++discarded;
   reader.release();
  }
  if(!reader.idle()){++busyFrames;return;}
  for(const auto& r:desired)if(!resident(r.key,r.size)&&victim(r.size)){
   auto file=path(dir,r.key,r.size);file.replace(file.size()-5,5,".hbar");
   if(reader.queue(r.key,r.size,file))++queued;
   return;
  }
  complete=true;
 }
#endif
 void update(const std::string& dir,float x,float z){
  if(WOT_STREAM242){
   // Same exact position -> same sorted LOD requests. Finish pending uploads first.
   if(!planned||x!=planX||z!=planZ){double start=now();desired=planLod(tiles,x,z);planX=x;planZ=z;planned=true;complete=false;++replans;planTime+=now()-start;}
   if(complete)return;
#if WOT_ASYNC243
   if(reader.enabled){updateAsync(dir);return;}
#endif
  }else desired=planLod(tiles,x,z);
  for(const auto& r:desired){bool have=false;for(auto& s:slots)if(s.size==r.size&&s.key==r.key){have=true;break;}if(have)continue;
   for(auto& s:slots){if(s.size!=r.size)continue;bool keep=false;for(auto& d:desired)if(d.size==s.size&&d.key==s.key){keep=true;break;}if(keep)continue;
    auto file=path(dir,r.key,r.size);
    if(WOT_STREAM242){file.replace(file.size()-5,5,".hbar");double start=now();bool ok=read(file,staging)&&validPacked242(staging,r.size,r.size);readTime+=now()-start;if(!ok){++failures;return;}
     // Retain original synchronization before overwriting live RSX memory.
     start=now();if(!s.key.empty())rsxFinish(ctx,++fence);fenceTime+=now()-start;
     start=now();std::memcpy(s.image.pixels,staging.data()+8,staging.size()-8);terrainSync242();copyTime+=now()-start;++intervalUploads;
    }else{std::vector<unsigned char> b;if(!read(file,b)||!validImage(b,r.size,r.size)){++failures;return;}
     if(!s.key.empty())rsxFinish(ctx,++fence);copyImage(b,s.image);terrainSync242();}
    s.key=r.key;++uploads;return;
   }
  }
  if(WOT_STREAM242)complete=true;
 }
 const Image& choose(const std::string& key,const std::map<std::string,Image>& base)const{const Slot* best=nullptr;for(auto& s:slots)if(s.key==key&&(!best||s.size>best->size))best=&s;return best?best->image:base.at(key);}
};
