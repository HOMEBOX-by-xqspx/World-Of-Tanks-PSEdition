#pragma once
// One bounded CPU staging buffer. Only the render thread accesses RSX.
#include <atomic>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <utility>
#include <vector>
#include <string>
#include <exception>
struct TerrainReader243 {
 enum {Idle,Pending,Ready};
 std::atomic<int> state{Idle};
 std::atomic<bool> stopping{false};
 std::thread worker;
 std::mutex wakeMutex;
 std::condition_variable wake;
 std::string key,file;
 int size=0;
 std::vector<unsigned char> bytes;
 bool ok=false;
 double elapsed=0;
 bool enabled=false;
 bool start(){
  try{worker=std::thread([this]{run();});enabled=true;}catch(const std::exception&){enabled=false;}
  return enabled;
 }
 void run(){
  for(;;){
   {std::unique_lock<std::mutex> lock(wakeMutex);wake.wait(lock,[this]{return stopping.load()||state.load()==Pending;});}
   if(stopping.load())return;
   double begin=now();
   try{ok=read(file,bytes)&&validPacked242(bytes,size,size);}catch(const std::exception&){ok=false;}
   elapsed=now()-begin;
   state.store(Ready,std::memory_order_release);
  }
 }
 bool queue(const std::string& k,int s,const std::string& p){
  if(!enabled||state.load(std::memory_order_acquire)!=Idle)return false;
  // Only main thread writes job fields, before publishing Pending.
  key=k;size=s;file=p;
  {std::lock_guard<std::mutex> lock(wakeMutex);state.store(Pending,std::memory_order_release);}
  wake.notify_one();return true;
 }
 bool ready()const{return state.load(std::memory_order_acquire)==Ready;}
 bool idle()const{return state.load(std::memory_order_acquire)==Idle;}
 void release(){state.store(Idle,std::memory_order_release);}
 void stop(){
  if(worker.joinable()){
   {std::lock_guard<std::mutex> lock(wakeMutex);stopping.store(true);}
   wake.notify_one();worker.join();
  }
  enabled=false;
 }
 ~TerrainReader243(){stop();}
};
