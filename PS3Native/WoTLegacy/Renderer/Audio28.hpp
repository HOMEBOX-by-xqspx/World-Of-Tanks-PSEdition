#pragma once
#include "AudioMixer28.hpp"
#include <cell/audio.h>
#include <sys/event_queue.h>
#include <thread>
#include <mutex>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <unistd.h>
struct Audio28 {
 using M=AudioMixer28;
 struct Cmd{int mode=-1;float speed=0;unsigned round=0;bool mute=false;};
 struct Event{M::Id id;float gain,pan;};
 M mixer;Cmd cmd;std::mutex lock;std::array<Event,32> events{};unsigned eventCount=0;
 std::thread worker;std::atomic<bool> stop{false},enabled{false};std::atomic<unsigned> blocks{0},errors{0},missed{0},played{0},dropped{0};
 uint32_t port=0;sys_event_queue_t queue=0;sys_ipc_key_t key=0;CellAudioPortConfig cfg{};bool init=false,opened=false,created=false,registered=false,started=false;int rc=0;
 bool start(const std::string& dir){if(!mixer.load(dir)){rc=-1;return false;}if((rc=cellAudioInit()))return false;init=true;CellAudioPortParam p{};p.nChannel=CELL_AUDIO_PORT_2CH;p.nBlock=CELL_AUDIO_BLOCK_16;p.attr=CELL_AUDIO_PORTATTR_INITLEVEL;p.level=1.f;
  if((rc=cellAudioPortOpen(&p,&port)))return false;opened=true;if((rc=cellAudioGetPortConfig(port,&cfg)))return false;
  if(cfg.nBlock!=16||cfg.nChannel!=2||!cfg.readIndexAddr||!cfg.portAddr||cfg.portSize<16*512*sizeof(float)){rc=-2;return false;}
  if((rc=cellAudioCreateNotifyEventQueue(&queue,&key)))return false;created=true;if((rc=cellAudioSetNotifyEventQueue(key)))return false;registered=true;sysEventQueueDrain(queue);std::memset((void*)(uintptr_t)cfg.portAddr,0,cfg.portSize);
  if((rc=cellAudioPortStart(port)))return false;started=true;try{worker=std::thread([this]{run();});}catch(...){rc=-3;return false;}enabled=true;return true;}
 void update(int mode,unsigned round,float speed,bool mute){if(!enabled)return;std::lock_guard<std::mutex> g(lock);cmd={mode,speed,round,mute};}
 void event(M::Id id,float gain,float pan=0){if(!enabled)return;std::lock_guard<std::mutex> g(lock);if(eventCount<events.size())events[eventCount++]={id,gain,pan};else ++dropped;}
 void run(){auto* index=(volatile uint64_t*)(uintptr_t)cfg.readIndexAddr;auto* ring=(float*)(uintptr_t)cfg.portAddr;uint64_t last=~uint64_t(0);int old=-2;unsigned oldRound=0,fxTimer=0;bool oldMute=false;alignas(16) float block[M::N*2];
  while(!stop){sys_event_t ev{};int r=sysEventQueueReceive(queue,&ev,20000);if(stop)break; // Timeout is harmless: the read head is authoritative.
   uint64_t ri=*index%16;if(ri==last){if(r)usleep(1000);continue;}if(last!=~uint64_t(0)){unsigned delta=unsigned((ri+16-last)%16);if(delta>1)missed+=delta-1;}last=ri;
   Cmd c;std::array<Event,32> pending{};unsigned n;{std::lock_guard<std::mutex> g(lock);c=cmd;n=eventCount;std::copy_n(events.begin(),n,pending.begin());eventCount=0;}
   if(c.mode!=old||c.round!=oldRound||c.mute!=oldMute){mixer.clear();old=c.mode;oldRound=c.round;oldMute=c.mute;fxTimer=0;}
   if(!c.mute){if(c.mode==0){mixer.loop(0,M::Hangar,.55f);if(fxTimer++%2000==1000)mixer.shot(M::HangarFx,.28f);}else if(c.mode==1){float s=std::min(1.f,std::abs(c.speed)/9.f);mixer.loop(0,M::Forest,.16f);mixer.loop(1,M::Idle,.36f*(1-s));mixer.loop(2,M::Run,.46f*s,.8f+.4f*s);mixer.loop(3,M::Tracks,.23f*s,.7f+.5f*s);}for(unsigned i=0;i<n;i++){mixer.shot(pending[i].id,pending[i].gain,pending[i].pan);++played;}}
   mixer.mix(block);std::memcpy(ring+((ri+8)%16)*M::N*2,block,sizeof block);
#if defined(__powerpc__) || defined(__powerpc64__) || defined(__PPC__)
   asm volatile("sync" ::: "memory");
#else
   std::atomic_thread_fence(std::memory_order_seq_cst);
#endif
   ++blocks;
  }}
 void close(){enabled=false;stop=true;if(worker.joinable())worker.join();if(started){if(cellAudioPortStop(port))++errors;started=false;}if(registered){if(cellAudioRemoveNotifyEventQueue(key))++errors;registered=false;}if(created){if(sysEventQueueDestroy(queue,0))++errors;created=false;}if(opened){if(cellAudioPortClose(port))++errors;opened=false;}if(init){if(cellAudioQuit())++errors;init=false;}}
 ~Audio28(){close();}
};
