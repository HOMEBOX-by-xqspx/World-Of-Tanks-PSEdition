#pragma once
#include "Hud26.hpp"
#if WOT_TEAMS350
#include "BattlePlan350.hpp"
#include "VehicleIcons320.hpp"
#endif
#include <algorithm>
#include <cstdio>
// No world data or allocations. Progress is weighted completed work, not elapsed time.
struct Loading30 {
#if WOT_TEAMS350
 const BattlePlan350* roster=nullptr;
#endif
 bool garage=true; unsigned percent=0; const char* label=u8"ПОДГОТОВКА";
 void begin(bool targetGarage){garage=targetGarage;percent=0;label=u8"ПОДГОТОВКА";}
 void set(unsigned p,const char* stage){percent=std::max(percent,std::min(p,100u));label=stage;}
 static unsigned span(unsigned low,unsigned high,unsigned done,unsigned total){return total?low+unsigned((high-low)*double(std::min(done,total))/total):high;}
 void compose(Hud26& h,bool background,bool failed=false)const{
#if WOT_BLOCK316
  using U=UiAtlas316;h.count=0;if(background)h.quad(0,0,1280,720,0,0,1,1,false);
  const char* mapName=MapSpace356::current().name;
#if WOT_TEAMS350
  if(roster&&roster->ready)mapName=MapData356::get(roster->map).name;
#endif
  h.centeredText(640,45,garage?u8"Загрузка ангара":mapName,1.7f,2);h.centeredText(640,78,garage?u8"World of Tanks":u8"Тренировочный бой",1,1);
  if(!garage){
#if WOT_TEAMS350
   if(roster&&roster->ready){h.nineSlice(U::ResultsBack,82,141,1116,62+roster->teamSize*26);h.titleText(106,153,u8"СОЮЗНИКИ",1);h.rightText(1174,153,u8"ПРОТИВНИКИ",1,2);h.rect(638,150,2,45+roster->teamSize*26,Hud26::GarageBorder);
    for(unsigned row=0;row<roster->teamSize;++row){float y=188+row*26;h.rect(100,y+23,1080,1,Hud26::GarageBorder);for(unsigned side=0;side<2;++side){unsigned slot=side?roster->teamSize+row:row;const auto& spec=roster->spec(slot);auto icon=VehicleIcons320::get(&spec);auto cell=U::cell(icon);if(!side&&row==0)h.nineSlice(U::ButtonOver,98,y-2,526,24);if(side)h.rightText(1174,y+2,roster->nickname(slot),.82f,5);else h.styledText(106,y+2,roster->nickname(slot),.82f,4);h.sprite(icon,side?657:552,y,cell.w,cell.h,side!=0);char name[112];std::snprintf(name,sizeof name,"%s %s",spec.tierName(),spec.name);if(side)h.rightText(954,y+2,name,.78f);else h.brightText(352,y+2,name,.78f);}}

   }else
#endif
   {h.nineSlice(U::ResultsBack,95,180,400,128);h.nineSlice(U::ResultsBack,785,180,400,128);h.centeredText(295,191,u8"Ваша команда",1,2);h.centeredText(985,191,u8"Команда противника",1,2);h.brightText(120,226,u8"ИС",1);for(int i=0;i<3;++i){char row[32];std::snprintf(row,sizeof row,Language363::tr(u8"ИС  -  бот %d"),i+1);h.brightText(810,226+i*23,row,1);}}
  }
  h.centeredText(640,625,failed?u8"Ошибка загрузки":label,.95f,1);h.nineSlice(U::LoadingBack,320,650,640,23);auto fill=U::cell(failed?U::HealthBad:U::LoadingFill);float fraction=percent/100.f;if(fraction>0)h.spritePart(failed?U::HealthBad:U::LoadingFill,324,654,632*fraction,13,0,0,fill.w*fraction,fill.h);char value[16];std::snprintf(value,sizeof value,"%u%%",percent);h.centeredText(640,654,value,.9f,1);if(failed)h.centeredText(640,683,u8"Подробности: Log/rsx316.log",.9f,1);return;
#endif
  using C=Hud26;h.count=0;
  if(background)h.quad(0,0,1280,720,0,0,1,1,false);
  h.rect(0,0,1280,87,C::GarageDark);h.rect(0,85,1280,2,C::Gold);
  h.localText(40,16,garage?u8"АНГАР":u8"МУРОВАНКА",2.0f);
  h.localText(40,54,garage?u8"ЗАГРУЗКА АНГАРА":u8"ТРЕНИРОВОЧНЫЙ БОЙ",1.1f);
  h.text(1010,25,"WORLD OF TANKS",1.4f);h.text(1010,51,"LEGACY 0.8.2",1.1f);
  if(!garage){h.rect(40,109,310,99,C::GarageDark);h.localText(55,123,u8"ВАШ ТАНК: VII ИС",1.15f);h.localText(55,151,u8"3 ПРОТИВНИКА",1.05f);h.localText(55,177,u8"РЕЖИМ: ОФЛАЙН",1.05f);}
  h.rect(0,572,1280,148,C::GarageDark);h.rect(0,572,1280,2,C::GarageBorder);
  h.localText(40,590,failed?u8"ОШИБКА ЗАГРУЗКИ":label,1.35f);
  char s[16];std::snprintf(s,sizeof s,"%u%%",percent);h.text(1160,589,s,1.5f);
  h.rect(40,626,1200,16,C::GarageBorder);h.rect(42,628,1196,12,C::GaragePanel);h.rect(42,628,1196*percent/100.f,12,failed?C::Red:C::Gold);
  h.localText(40,659,failed?u8"ПРОВЕРЬТЕ ЖУРНАЛ RSX300.LOG":garage?u8"ПОДГОТОВКА ТЕХНИКИ И АНГАРА":u8"ПОДГОТОВКА КАРТЫ И ПРОТИВНИКОВ",1.05f);
 }
};
