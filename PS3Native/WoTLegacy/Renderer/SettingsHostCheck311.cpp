#include "SettingsMenu311.hpp"
#include "Session27.hpp"
#include "AudioMixer282.hpp"
#include <cassert>
#include <iostream>

static void raw(const std::string& path,const Settings311::Bytes& bytes,int length=20){FILE* f=std::fopen(path.c_str(),"wb");assert(f);assert(std::fwrite(bytes.data(),1,length,f)==unsigned(length));assert(!std::fclose(f));}
static void checkLayout(const SettingsMenu311& menu){Hud26 h;menu.compose(h);assert(h.count>50&&h.count<Hud26::MaxQuads);for(unsigned i=0;i<h.count*4;++i){auto v=h.v[i];assert(std::isfinite(v.x)&&std::isfinite(v.y)&&v.x>=-1&&v.x<=1&&v.y>=-1&&v.y<=1&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);}}
int main(int argc,char** argv){
 assert(argc==2);std::string path=std::string(argv[1])+"/settings.dat";for(auto suffix:{"",".bak",".tmp",".bak.tmp"})std::remove((path+suffix).c_str());
 Settings311 s;assert(s.load(path)==Settings311::Defaults&&s.music==100&&s.treeDetail&&s.shadows&&!s.showFPS);assert(s.aimX(.5f)==.5f&&s.aimY(-.3f)==-.3f);
 s.music=25;s.effects=0;s.voice=65;s.sensitivityX=200;s.sensitivityY=25;s.invertX=true;s.invertY=true;s.shadows=false;s.treeDetail=false;s.showFPS=true;
 assert(s.aimX(.5f)==-1&&s.aimY(-1)==.25f&&s.treeLod(0)==1&&s.treeLod(2)==2);
 auto bytes=s.encode();assert(bytes[8]==25&&bytes[11]==200);Settings311 decoded;assert(Settings311::decode(bytes,decoded)&&decoded.encode()==bytes);
 for(unsigned i=0;i<20;++i){auto bad=bytes;bad[i]^=1;assert(!Settings311::decode(bad,decoded));}
 auto bad=bytes;bad[11]=0;auto hash=Settings311::checksum(bad);for(int i=0;i<4;++i)bad[16+i]=(hash>>(24-i*8))&255;assert(!Settings311::decode(bad,decoded));
 assert(s.save(path));Settings311 loaded,backup;assert(Settings311::readFile(path+".bak",backup)&&backup.encode()==Settings311{}.encode());assert(loaded.load(path)==Settings311::Primary&&loaded.encode()==s.encode());auto first=s.encode();s.music=90;assert(s.save(path));assert(Settings311::readFile(path+".bak",backup)&&backup.encode()==first);
 raw(path,bytes,7);assert(loaded.load(path)==Settings311::Backup&&loaded.encode()==first);assert(loaded.save(path));assert(Settings311::readFile(path+".bak",backup)&&backup.encode()==first);
 {FILE* f=std::fopen(path.c_str(),"ab");assert(f);std::fputc(0,f);std::fclose(f);}assert(loaded.load(path)==Settings311::Backup);
 raw(path+".bak",bytes,0);assert(loaded.load(path)==Settings311::Defaults);assert(!s.save(std::string(argv[1])+"/missing/settings.dat"));s.music=101;assert(!s.save(path));s.music=90;
 std::cout<<"PASS settings endian layout, ranges, checksum, truncation/trailing bytes, backup recovery and write failures\n";

 SettingsMenu311 menu;StickInput p;p.cross=true;Settings311 applied;menu.show(applied,p);assert(!menu.update(p,false,applied,path)&&menu.open);auto press=[&](StickInput key,const std::string& dest){menu.update(StickInput{},false,applied,dest);return menu.update(key,false,applied,dest);};
 p={};p.right=true;press(p,path);assert(!menu.draft.shadows&&applied.shadows);p={};p.triangle=true;press(p,path);assert(!menu.open&&applied.shadows);
 menu.show(applied,StickInput{});menu.draft.music=35;menu.row=menu.rows();p={};p.cross=true;assert(!press(p,std::string(argv[1])+"/missing/settings.dat")&&menu.error&&menu.open&&applied.music==100);checkLayout(menu);assert(press(p,path)&&!menu.open&&applied.music==35);
 assert(loaded.load(path)==Settings311::Primary&&loaded.music==35);
 for(unsigned tab=0;tab<3;++tab){menu.show(applied,StickInput{});menu.tab=tab;for(unsigned row=0;row<menu.rows()+3;++row){menu.row=row;checkLayout(menu);}menu.row=menu.rows()+1;press(p,path);assert(menu.open&&menu.draft.music==100&&applied.music==35);}
 menu.tab=2;menu.row=0;menu.draft.sensitivityX=200;p={};p.right=true;press(p,path);assert(menu.draft.sensitivityX==200);menu.draft.sensitivityX=25;p={};p.left=true;press(p,path);assert(menu.draft.sensitivityX==25);
 menu.row=0;p={};p.down=true;menu.update(p,true,applied,path);menu.update(p,false,applied,path);assert(menu.row==0);p={};p.r1=true;press(p,path);assert(menu.tab==0&&menu.row==0);
 std::cout<<"PASS menu edge input, cancel, durable apply, save error, defaults, tabs, limits, blocked input and all vertex bounds\n";

 Session27 session;p={};p.start=true;assert(session.update(p,false)==Session27::ShowSettings&&session.mode==Session27::Hangar);session.update({},false);session.selection=2;p={};p.cross=true;assert(session.update(p,false)==Session27::ShowSettings);session.mode=Session27::Pause;session.update({},false);p={};p.square=true;assert(session.update(p,false)==Session27::ShowSettings&&session.mode==Session27::Pause);p={};p.cross=true;assert(session.update(p,true)==Session27::None&&session.mode==Session27::Pause);assert(session.update(p,false)==Session27::None&&session.mode==Session27::Pause);
 std::cout<<"PASS settings entry from garage/pause and consumed confirmation without resume\n";

 using M=AudioMixer28;M m;for(auto& clip:m.clips){clip.channels=1;clip.frames=64;clip.pcm.assign(64,8000);}float out[512];
 for(int category=0;category<3;++category){m.clear();m.musicVolume=m.effectsVolume=m.voiceVolume=1;auto id=category==0?M::LobbyMusic:category==1?M::Run:M::Hit1;if(category<2)m.loop(0,id,.5f);else assert(m.shot(id,.5f));m.mix(out);assert(out[0]>0);
  m.clear();if(category==0)m.musicVolume=0;if(category==1)m.effectsVolume=0;if(category==2)m.voiceVolume=0;if(category<2)m.loop(0,id,.5f);else assert(m.shot(id,.5f));m.mix(out);for(float v:out)assert(v==0);if(category==2)assert(m.voices[8].id==-1);else assert(m.voices[0].pos>0);
 }
 m.clear();m.musicVolume=0;m.effectsVolume=1;m.voiceVolume=0;m.loop(0,M::LobbyMusic,.5f);m.loop(1,M::Run,.5f);m.mix(out);assert(out[0]>0);
 std::cout<<"PASS independent music/effects/voice mute and silent playback advancement\n";
}
