#pragma once
#include "AudioMixer282.hpp"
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
 struct BotSound{float gain=0,pan=0,speed=0;};
 struct Cmd{int mode=-1;float speed=0;unsigned round=0;bool mute=false;std::array<BotSound,3> bots{};float burning=0;bool playerAlive=true;};
 std::array<float,3> volumes{{1,1,1}};
 void setVolumes(float music,float effects,float voice){std::lock_guard<std::mutex> g(lock);volumes={{std::clamp(music,0.f,1.f),std::clamp(effects,0.f,1.f),std::clamp(voice,0.f,1.f)}};}
 struct Event{M::Id id;float gain,pan;};
 M mixer;Cmd cmd;std::mutex lock;std::array<Event,32> events{};unsigned eventCount=0;
 std::thread worker;std::atomic<bool> stop{false},enabled{false};std::atomic<unsigned> blocks{0},errors{0},missed{0},played{0},dropped{0},speech{0},voiceSkipped{0};
 uint32_t port=0;sys_event_queue_t queue=0;sys_ipc_key_t key=0;CellAudioPortConfig cfg{};bool init=false,opened=false,created=false,registered=false,started=false;int rc=0;
 bool start(const std::string& dir){if(!mixer.load(dir)){rc=-1;return false;}if((rc=cellAudioInit()))return false;init=true;CellAudioPortParam p{};p.nChannel=CELL_AUDIO_PORT_2CH;p.nBlock=CELL_AUDIO_BLOCK_16;p.attr=CELL_AUDIO_PORTATTR_INITLEVEL;p.level=1.f;
  if((rc=cellAudioPortOpen(&p,&port)))return false;opened=true;if((rc=cellAudioGetPortConfig(port,&cfg)))return false;
  if(cfg.nBlock!=16||cfg.nChannel!=2||!cfg.readIndexAddr||!cfg.portAddr||cfg.portSize<16*512*sizeof(float)){rc=-2;return false;}
  if((rc=cellAudioCreateNotifyEventQueue(&queue,&key)))return false;created=true;if((rc=cellAudioSetNotifyEventQueue(key)))return false;registered=true;sysEventQueueDrain(queue);std::memset((void*)(uintptr_t)cfg.portAddr,0,cfg.portSize);
  if((rc=cellAudioPortStart(port)))return false;started=true;try{worker=std::thread([this]{run();});}catch(...){rc=-3;return false;}enabled=true;return true;}
 void update(int mode,unsigned round,float speed,bool mute,const std::array<BotSound,3>& bots,float burning=0,bool playerAlive=true){if(!enabled)return;std::lock_guard<std::mutex> g(lock);cmd={mode,speed,round,mute,bots,burning,playerAlive};}
 void update(int mode,unsigned round,float speed,bool mute){update(mode,round,speed,mute,std::array<BotSound,3>{});}
 void event(M::Id id,float gain,float pan=0){if(!enabled)return;std::lock_guard<std::mutex> g(lock);if(eventCount<events.size())events[eventCount++]={id,gain,pan};else ++dropped;}
 void run(){auto* index=(volatile uint64_t*)(uintptr_t)cfg.readIndexAddr;auto* ring=(float*)(uintptr_t)cfg.portAddr;uint64_t last=~uint64_t(0);int old=-2;unsigned oldRound=0,fxTimer=0;bool oldMute=false;alignas(16) float block[M::N*2];
  while(!stop){sys_event_t ev{};int r=sysEventQueueReceive(queue,&ev,20000);if(stop)break; // Timeout is harmless: the read head is authoritative.
   uint64_t ri=*index%16;if(ri==last){if(r)usleep(1000);continue;}if(last!=~uint64_t(0)){unsigned delta=unsigned((ri+16-last)%16);if(delta>1)missed+=delta-1;}last=ri;
   Cmd c;std::array<Event,32> pending{};unsigned n;{std::lock_guard<std::mutex> g(lock);c=cmd;n=eventCount;std::copy_n(events.begin(),n,pending.begin());eventCount=0;mixer.musicVolume=volumes[0];mixer.effectsVolume=volumes[1];mixer.voiceVolume=volumes[2];}
   if(c.mode!=old||c.round!=oldRound||c.mute!=oldMute){mixer.clear();old=c.mode;oldRound=c.round;oldMute=c.mute;fxTimer=0;}
   if(!c.mute){if(c.mode==0){mixer.loop(0,M::Hangar,.48f);mixer.loop(4,M::LobbyMusic,.24f);if(fxTimer++%2000==1000)mixer.shot(M::HangarFx,.28f);}else if(c.mode==1){float s=std::min(1.f,std::abs(c.speed)/9.f);mixer.loop(0,M::Forest,.16f);mixer.loop(1,M::Idle,c.playerAlive?.36f*(1-s):0);mixer.loop(2,M::Run,c.playerAlive?.46f*s:0,.8f+.4f*s);mixer.loop(3,M::Tracks,c.playerAlive?.23f*s:0,.7f+.5f*s);mixer.loop(4,M::BattleMusic,.16f);for(unsigned j=0;j<c.bots.size();++j){auto b=c.bots[j];float v=std::min(1.f,std::abs(b.speed)/9.f);mixer.loop(5+j,v>.12f?M::Run:M::Idle,b.gain,.8f+.4f*v,b.pan);}} 
#if WOT_BLOCK316
 if(c.mode==1||c.mode==3)mixer.loop(9,M::Burning,c.burning);
#endif
 for(unsigned i=0;i<n;i++){if(mixer.shot(pending[i].id,pending[i].gain,pending[i].pan)){++played;if(M::isSpeech(pending[i].id))++speech;}else if(M::isSpeech(pending[i].id))++voiceSkipped;else ++dropped;}}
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
