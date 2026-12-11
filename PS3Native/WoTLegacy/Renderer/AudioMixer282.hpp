#pragma once
#include "AssetPaths316.hpp"
#ifndef WOT_BLOCK316
#define WOT_BLOCK316 0
#endif
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>
#include <fstream>
#include <vector>
struct AudioMixer28 {
 enum Id {Hangar,HangarFx,Forest,Idle,Run,Tracks,Gun,Far,Ground,Armor,Death,UI,Play,LobbyMusic,BattleMusic,Start1,Start2,Hit1,Hit2,Kill1,Kill2,Victory,Defeat,
#if WOT_BLOCK316
 Gun85,Ricochet,Blocked,Collision,TrackHit,Burning,TrackBroken,TrackRepaired,NotPierced,
#endif
 Count};
 static constexpr unsigned N=256;
 struct Clip {unsigned channels=0,frames=0;std::vector<int16_t> pcm;};
 struct Voice {int id=-1;float pos=0,gain=0,pan=0,rate=1;bool loop=false;};
 std::array<Clip,Count> clips{};std::array<Voice,24> voices{};size_t bytes=0;
 float musicVolume=1,effectsVolume=1,voiceVolume=1;
 static bool isSpeech(int id){return (id>=Start1&&id<=Defeat)
#if WOT_BLOCK316
  ||id==TrackBroken||id==TrackRepaired||id==NotPierced
#endif
  ;}
 static constexpr unsigned EffectFirst=WOT_BLOCK316?10:9;
 float categoryVolume(int id)const{return id==LobbyMusic||id==BattleMusic?musicVolume:isSpeech(id)?voiceVolume:effectsVolume;}
 bool load(const std::string& dir){const char* names[]={"hangar","hangarfx","forest","idle","run","tracks","gun","far","ground","armor","death","ui","play","lobbymusic","battlemusic","start1","start2","hit1","hit2","kill1","kill2","victory","defeat"
#if WOT_BLOCK316
 ,"gun85","ricochet","blocked","collision","trackhit","burning","trackbroken","trackrepaired","notpierced"
#endif
 };
  for(unsigned i=0;i<Count;++i){std::ifstream f(assetFile316(dir+(i>unsigned(Defeat)?"/a316_":"/a28_")+names[i]+".hba"),std::ios::binary);unsigned char h[16];if(!f.read((char*)h,16))return false;
   auto u=[&](int j){return (uint32_t(h[j])<<24)|(uint32_t(h[j+1])<<16)|(uint32_t(h[j+2])<<8)|h[j+3];};unsigned ch=u(8),n=u(12);if(u(0)!=0x48424138||u(4)!=24000||(ch!=1&&ch!=2)||n<2||n>24000*120||bytes+size_t(n)*ch*2>28*1024*1024)return false;
   auto& c=clips[i];c.channels=ch;c.frames=n;c.pcm.resize(size_t(n)*ch);std::array<unsigned char,8192> raw{};for(size_t off=0;off<c.pcm.size();){size_t n=std::min(raw.size()/2,c.pcm.size()-off);if(!f.read((char*)raw.data(),n*2))return false;for(size_t k=0;k<n;++k){uint32_t v=unsigned(raw[k*2])*256+raw[k*2+1];c.pcm[off+k]=int16_t(v>=32768?int(v)-65536:int(v));}off+=n;}if(f.peek()!=std::char_traits<char>::eof())return false;bytes+=c.pcm.size()*2;
  }return true;}
 void clear(){for(auto& v:voices)v=Voice{};}
 void loop(unsigned slot,Id id,float gain,float rate=1,float pan=0){if(slot>=8&&!(WOT_BLOCK316&&slot==9))return;auto& v=voices[slot];if(v.id!=id)v={id,0,0,0,1,true};v.gain=std::clamp(gain,0.f,1.f);v.rate=std::clamp(rate,.5f,2.f);v.pan=std::clamp(pan,-1.f,1.f);}
 bool shot(Id id,float gain,float pan=0){if(isSpeech(id)){auto& v=voices[8];if(v.id>=Kill1&&v.id<=Defeat&&id!=Victory&&id!=Defeat)return false;v={id,0,gain,0,1,false};return true;}for(unsigned j=EffectFirst;j<voices.size();j++)if(voices[j].id<0){voices[j]={id,0,gain,std::clamp(pan,-1.f,1.f),1,false};return true;}return false;}
 void mix(float* out){std::fill(out,out+N*2,0.f);bool speaking=voices[8].id>=0;for(auto& v:voices){if(v.id<0||v.gain<=0.f)continue;auto& c=clips[v.id];if(c.frames<2){v.id=-1;continue;}for(unsigned k=0;k<N;++k){if(v.pos>=c.frames){if(!v.loop){v.id=-1;break;}v.pos=std::fmod(v.pos,float(c.frames));}unsigned a=unsigned(v.pos),b=a+1<c.frames?a+1:(v.loop?0:a);float t=v.pos-a;for(unsigned j=0;j<2;++j){unsigned ch=c.channels==2?j:0;float x=c.pcm[a*c.channels+ch],y=c.pcm[b*c.channels+ch];out[k*2+j]+=(x+(y-x)*t)*(v.gain*categoryVolume(v.id)/32768.f)*((speaking&&(v.id==LobbyMusic||v.id==BattleMusic))?.35f:1.f)*(j==0?1.f-std::max(0.f,v.pan):1.f+std::min(0.f,v.pan));}v.pos+=.5f*v.rate;}}for(unsigned j=0;j<N*2;j++)out[j]=std::clamp(out[j],-1.f,1.f);}
};
