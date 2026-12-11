#pragma once
#include "VehicleCatalog320.hpp"
#include "VehicleIcons320.hpp"
#include "LocalStore316.hpp"
#include "Hud26.hpp"
#include "StickInput.hpp"

// Legacy availability bits remain a wire-format marker; catalogue owns roster size.
// Independent versioned roster record leaves the existing v1 career/reward save intact.
struct VehicleChoice320 {
 unsigned selected=0;std::array<uint32_t,3> available{{0xffffffffu,0xffffffffu,1u}};
 using Bytes=std::array<unsigned char,28>;
 bool valid()const{return selected<VehicleCatalog320::Count&&available[0]==0xffffffffu&&available[1]==0xffffffffu&&available[2]==1;}
 Bytes encode()const{Bytes b{};b[0]='W';b[1]='T';b[2]='V';b[3]='1';b[7]=1;uint32_t v[]={selected,available[0],available[1],available[2]};for(unsigned i=0;i<4;++i)for(unsigned k=0;k<4;++k)b[8+i*4+k]=(v[i]>>(24-k*8))&255;uint32_t h=2166136261u;for(unsigned i=0;i<24;++i)h=(h^b[i])*16777619u;for(unsigned k=0;k<4;++k)b[24+k]=(h>>(24-k*8))&255;return b;}
 static bool decode(const Bytes& b,VehicleChoice320& out){if(b[0]!='W'||b[1]!='T'||b[2]!='V'||b[3]!='1'||b[4]||b[5]||b[6]||b[7]!=1)return false;VehicleChoice320 v;auto word=[&](unsigned p){return uint32_t(b[p])<<24|uint32_t(b[p+1])<<16|uint32_t(b[p+2])<<8|b[p+3];};v.selected=word(8);for(unsigned i=0;i<3;++i)v.available[i]=word(12+i*4);if(!v.valid()||v.encode()!=b)return false;out=v;return true;}
 void load(const std::string& path){VehicleChoice320 v;if(LocalStore316::read(path,v)||LocalStore316::read(path+".bak",v))*this=v;else *this=VehicleChoice320{};}
};

struct VehicleMenu320 {
 bool open=false,error=false;unsigned cursor=0;StickInput previous;
 void show(unsigned selected,const StickInput& pad){cursor=selected;previous=pad;open=true;error=false;}
 bool update(const StickInput& p,bool blocked,VehicleChoice320& applied,const std::string& path){
  bool up=p.up&&!previous.up,down=p.down&&!previous.down,left=(p.left&&!previous.left)||(p.l1&&!previous.l1),right=(p.right&&!previous.right)||(p.r1&&!previous.r1),cross=p.cross&&!previous.cross,back=p.triangle&&!previous.triangle;previous=p;
  if(!open||blocked){return false;}
  if(back){open=false;return false;}
  if(up){cursor=cursor?cursor-1:VehicleCatalog320::Count-1;}
  if(down)cursor=(cursor+1)%VehicleCatalog320::Count;
  if(left){cursor=cursor>=8?cursor-8:0;}
  if(right)cursor=std::min(VehicleCatalog320::Count-1,cursor+8);
  if(cross){if(cursor==applied.selected){open=false;return false;}auto next=applied;next.selected=cursor;if(!LocalStore316::save(path,next)){error=true;return false;}applied=next;open=false;return true;}return false;
 }
 void compose(Hud26& h)const{
  using U=UiAtlas316;h.count=0;h.nineSlice(U::WindowSkin,225,72,830,565);h.titleText(249,86,u8"Техника шести стран / 253 машины",1.15f);unsigned first=cursor/8*8;char text[160];
  for(unsigned i=first;i<std::min(first+8,VehicleCatalog320::Count);++i){const auto& v=VehicleCatalog320::get(i);float y=141+(i-first)*48;if(i==cursor){h.nineSlice(U::ButtonOver,248,y-2,780,38);h.focus(248,y-2,780,38);}std::snprintf(text,sizeof text,"%s  %s",v.tierName(),v.name);h.brightText(262,y+4,text,1);auto icon=VehicleIcons320::get(&v);auto cell=U::cell(icon);h.sprite(icon,515,y+2,cell.w,cell.h);h.localText(610,y+5,v.className(),.9f);std::snprintf(text,sizeof text,u8"%u HP",v.hp);h.brightText(926,y+5,text,.9f);}
  std::snprintf(text,sizeof text,Language363::tr(u8"Страница %u / %u"),cursor/8+1,(VehicleCatalog320::Count+7)/8);h.centeredText(640,538,text,.9f,1);
  h.hint(U::PS3Dpad,250,571,u8"Выбор");h.hint(U::PS3Cross,405,571,u8"Выбрать");h.hint(U::PS3Triangle,570,571,u8"Отмена");h.hint(U::PS3L1,745,571,u8"Назад");h.hint(U::PS3R1,895,571,u8"Далее");
  if(error)h.centeredText(640,611,u8"Ошибка записи выбора. Повторите или отмените.",.85f,1);
 }
};
