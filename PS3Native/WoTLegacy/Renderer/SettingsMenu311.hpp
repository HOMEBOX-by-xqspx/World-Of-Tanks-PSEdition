#pragma once
#include "Settings311.hpp"
#include "Hud26.hpp"
#include "StickInput.hpp"
#include "LanguageMenu363.hpp"

// No additional session mode: closing settings returns to the same scene/pause.
struct SettingsMenu311 {
 LanguageMenu363 languages;
 static constexpr unsigned TabCount=WOT_BLOCK316?4:3;
 bool open=false,error=false;unsigned tab=0,row=0;Settings311 draft;StickInput previous;
 void show(const Settings311& current,const StickInput& pad){draft=current;open=true;error=false;languages.open=false;tab=row=0;previous=pad;}
 unsigned rows()const{return tab==3?1:tab==2?4:3;}
 // Applied settings are changed only after the durable write succeeds.
 bool update(const StickInput& p,bool blocked,Settings311& applied,const std::string& path){
  if(languages.open){languages.update(p,blocked);previous=p;return false;}
  bool up=p.up&&!previous.up,down=p.down&&!previous.down,left=p.left&&!previous.left,right=p.right&&!previous.right,cross=p.cross&&!previous.cross,back=p.triangle&&!previous.triangle,l1=p.l1&&!previous.l1,r1=p.r1&&!previous.r1;previous=p;
  if(!open||blocked)return false;
  if(back){open=false;return false;}
  if(l1||r1){tab=(tab+(r1?1:TabCount-1))%TabCount;row=0;}
  if(up)row=(row+rows()+2)%(rows()+3);
  if(down)row=(row+1)%(rows()+3);
  if(WOT_BLOCK316&&row>=rows()&&(left||right)){unsigned order[]={rows()+1,rows(),rows()+2};int i=0;while(i<2&&order[i]!=row)++i;i=std::clamp(i+(right?1:-1),0,2);row=order[i];}
  if(tab==3&&row==0&&(left||right||cross)){languages.show(p,false);return false;}
  if(row<rows()&&(left||right||cross)){
   int delta=left?-5:5;
   if(tab==0){if(row==0)draft.shadows=!draft.shadows;else if(row==1)draft.treeDetail=!draft.treeDetail;else draft.showFPS=!draft.showFPS;}
   else if(tab==1){int* value=row==0?&draft.music:row==1?&draft.effects:&draft.voice;*value=std::clamp(*value+delta,0,100);}
   else if(row<2){int& value=row==0?draft.sensitivityX:draft.sensitivityY;value=std::clamp(value+delta,25,200);}else if(row==2)draft.invertX=!draft.invertX;else draft.invertY=!draft.invertY;
  }
  if(cross&&row==rows()){if(draft.save(path)){applied=draft;open=false;error=false;return true;}error=true;}
  else if(cross&&row==rows()+1){draft=Settings311{};error=false;}
  else if(cross&&row==rows()+2)open=false;
  return false;
 }
#if WOT_BLOCK316
 void compose340(Hud26& h)const{
  if(languages.open){languages.compose(h);return;}
  using U=UiAtlas316;h.nineSlice(U::WindowSkin,102,90,1076,465);h.titleText(126,102,u8"НАСТРОЙКИ",1.15f);const char* tabs[]={u8"Графика",u8"Звук",u8"Управление",u8"Язык"};for(unsigned i=0;i<TabCount;++i){float x=232+i*208;h.nineSlice(i==tab?U::ButtonOver:U::ButtonSkin,x,132,198,30);h.centeredText(x+99,137,tabs[i],1,2);if(i==tab)h.focus(x,132,198,30);}
  const char* graphics[]={u8"Тени танков",u8"Детализация деревьев",u8"Показывать FPS"},*sound[]={u8"Громкость музыки",u8"Громкость эффектов",u8"Громкость голосов"},*controls[]={u8"Чувствительность по горизонтали",u8"Чувствительность по вертикали",u8"Инверсия горизонтальной оси",u8"Инверсия вертикальной оси"};
  for(unsigned i=0;i<rows();++i){float y=188+i*49;if(row==i){h.nineSlice(U::ButtonOver,130,y-2,865,32);h.focus(130,y-2,865,32);}h.localText(145,y+4,tab==3?u8"Изменить язык":tab==0?graphics[i]:tab==1?sound[i]:controls[i],.95f);if(tab==3){h.brightText(700,y+4,Language363::current==Language363::English?"English":u8"Русский",.95f);h.localText(145,250,u8"Язык сохраняется сразу после выбора",.85f);continue;}if(tab==1||(tab==2&&i<2)){int value=tab==1?(i==0?draft.music:i==1?draft.effects:draft.voice):(i==0?draft.sensitivityX:draft.sensitivityY);float fraction=tab==1?value/100.f:(value-25)/175.f;h.sprite(U::SliderRail,700,y+7,160,16);if(fraction>0)h.sprite(U::SliderFill,704,y+12,152*fraction,5);h.sprite(U::SliderThumb,695+152*fraction,y,20,28);char number[24];std::snprintf(number,sizeof number,"%d%%",value);h.brightText(899,y+4,number,.95f);}else {bool value=tab==0?(i==0?draft.shadows:i==1?draft.treeDetail:draft.showFPS):(i==2?draft.invertX:draft.invertY);h.sprite(value?U::CheckOn:U::CheckOff,700,y+4,20,20);}}
  const float xs[]={535,135,805};const char* labels[]={u8"ПРИМЕНИТЬ",u8"ПО УМОЛЧАНИЮ",u8"ОТМЕНА"};for(unsigned i=0;i<3;++i){h.nineSlice(row==rows()+i?U::ButtonOver:U::ButtonSkin,xs[i],493,190,35);h.centeredText(xs[i]+95,500,labels[i],.92f,2);if(row==rows()+i)h.focus(xs[i],493,190,35);}h.sprite(U::PS3L1,188,134,26,26);h.sprite(U::PS3R1,1066,134,26,26);if(error)h.centeredText(600,456,u8"Ошибка записи. Повторите или отмените.",.85f,5);
 }
#endif
 void compose(Hud26& h)const{
  if(languages.open){languages.compose(h);return;}
#if WOT_BLOCK316
  if(WOT_FRONTEND340){compose340(h);return;}
#endif
#if WOT_BLOCK316
  {using U=UiAtlas316;h.count=0;h.nineSlice(U::WindowSkin,227,45,826,630);h.titleText(245,56,u8"Настройки",1.15f);h.localText(970,57,"30 FPS",.85f);
  const char* tabs[]={u8"Графика",u8"Звук",u8"Управление",u8"Язык"};for(unsigned i=0;i<TabCount;++i){h.nineSlice(i==tab?U::ButtonOver:U::ButtonSkin,241+i*204,84,198,22);h.centeredText(340+i*204,86,tabs[i],1,2);if(i==tab)h.focus(241+i*204,84,198,22);}
  h.nineSlice(U::ResultsBack,238,111,804,480);
  const char* graphics[]={u8"Тени танков",u8"Полная детализация деревьев",u8"Показывать FPS"},*sound[]={u8"Громкость музыки",u8"Громкость эффектов",u8"Громкость голосов"},*controls[]={u8"Чувствительность по горизонтали",u8"Чувствительность по вертикали",u8"Инверсия горизонтальной оси",u8"Инверсия вертикальной оси"};
  for(unsigned i=0;i<rows();++i){float y=145+i*36;if(row==i){h.nineSlice(U::ButtonOver,250,y-1,760,26);h.focus(250,y-1,760,26);}h.localText(260,y+1,tab==3?u8"Изменить язык":tab==0?graphics[i]:tab==1?sound[i]:controls[i],.95f);
   if(tab==3){h.text(680,y+1,Language363::current==Language363::English?"English":u8"Русский",.95f);continue;}
   if(tab==1||(tab==2&&i<2)){int value=tab==1?(i==0?draft.music:i==1?draft.effects:draft.voice):(i==0?draft.sensitivityX:draft.sensitivityY);float fraction=tab==1?value/100.f:(value-25)/175.f;h.sprite(U::SliderRail,680,y+4,160,16);if(fraction>0)h.sprite(U::SliderFill,684,y+9,152*fraction,5);h.sprite(U::SliderThumb,675+152*fraction,y-3,20,28);char s[16];std::snprintf(s,sizeof s,"%d%%",value);h.brightText(868,y+1,s,.95f);}
   else {bool value=tab==0?(i==0?draft.shadows:i==1?draft.treeDetail:draft.showFPS):(i==2?draft.invertX:draft.invertY);h.sprite(value?U::CheckOn:U::CheckOff,680,y,20,20);}
  }
  const float x[]={837,250,941},width[]={100,160,100};const char* text[]={u8"Применить",u8"По умолчанию",u8"Отмена"};for(unsigned i=0;i<3;++i){h.nineSlice(row==rows()+i?U::ButtonOver:U::ButtonSkin,x[i],635,width[i],22);h.centeredText(x[i]+width[i]*.5f,636,text[i],.95f,2);if(row==rows()+i)h.focus(x[i],635,width[i],22);}
  if(error){h.localText(250,566,u8"Ошибка записи. Повторите применение или отмените изменения.",.8f);}
  h.hint(U::PS3L1,250,596,"");h.hint(U::PS3R1,279,596,u8"Вкладки");h.hint(U::PS3Dpad,420,596,u8"Выбор");h.hint(U::PS3Cross,540,596,u8"Подтвердить");h.hint(U::PS3Triangle,750,596,u8"Отмена");return;}
#endif
  using C=Hud26;h.count=0;h.rect(200,86,880,548,C::GarageDark);h.rect(200,86,880,2,C::Gold);
  h.quad(230,110,24,20,96.f/512,320.f/512,120.f/512,340.f/512);h.localText(270,106,u8"НАСТРОЙКИ",1.6f);
  if(WOT_BLOCK316)h.text(934,110,"30 FPS",1.1f);
  const char* tabs[]={u8"ГРАФИКА",u8"ЗВУК",u8"УПРАВЛЕНИЕ",u8"ЯЗЫК"};
  for(unsigned i=0;i<3;++i){h.rect(226+i*276,156,268,36,i==tab?C::GarageBorder:C::GaragePanel);h.localText(240+i*276,163,tabs[i],1.1f);}
  const char* graphics[]={u8"ТЕНИ ТАНКОВ",u8"ДЕТАЛИЗАЦИЯ ДЕРЕВЬЕВ",u8"ПОКАЗЫВАТЬ FPS"};
  const char* sound[]={u8"МУЗЫКА",u8"ЭФФЕКТЫ",u8"ГОЛОС"};
  const char* controls[]={u8"ЧУВСТВИТЕЛЬНОСТЬ X",u8"ЧУВСТВИТЕЛЬНОСТЬ Y",u8"ИНВЕРСИЯ X",u8"ИНВЕРСИЯ Y"};
  for(unsigned i=0;i<rows();++i){float y=210+i*44;h.rect(226,y,828,38,row==i?C::GarageBorder:C::GaragePanel);h.localText(242,y+9,tab==3?u8"Изменить язык":tab==0?graphics[i]:tab==1?sound[i]:controls[i],1.05f);char value[32];
   if(tab==3){h.text(680,y+1,Language363::current==Language363::English?"English":u8"Русский",.95f);continue;}
   if(tab==1|| (tab==2&&i<2)){int v=tab==1?(i==0?draft.music:i==1?draft.effects:draft.voice):(i==0?draft.sensitivityX:draft.sensitivityY);std::snprintf(value,sizeof value,"< %d%% >",v);h.text(875,y+9,value,1.05f);
#if WOT_BLOCK316
    float fraction=tab==1?v/100.f:(v-25)/175.f;h.sprite(UiAtlas316::SliderRail,684,y+12,160,16);if(fraction>0)h.sprite(UiAtlas316::SliderFill,686,y+17,156*fraction,5);h.sprite(UiAtlas316::SliderThumb,680+156*fraction,y+5,20,28);
#endif
   }
   else {bool v=tab==0?(i==0?draft.shadows:i==1?draft.treeDetail:draft.showFPS):(i==2?draft.invertX:draft.invertY);h.localText(884,y+9,tab==0&&i==1?(v?u8"ОБЫЧНО":u8"НИЖЕ"):(v?u8"ВКЛ":u8"ВЫКЛ"),1.05f);}
  }
  const char* buttons[]={u8"ПРИМЕНИТЬ",u8"ПО УМОЛЧАНИЮ",u8"ОТМЕНА"};
  for(unsigned i=0;i<3;++i){h.rect(226,394+i*40,828,34,row==rows()+i?C::Gold:C::GarageBorder);h.rect(229,397+i*40,822,28,C::GaragePanel);h.localText(250,402+i*40,buttons[i],1);}
  h.localText(230,530,error?u8"ОШИБКА СОХРАНЕНИЯ. ПОВТОРИТЕ ИЛИ ОТМЕНИТЕ.":u8"ИЗМЕНЕНИЯ ДЕЙСТВУЮТ ПОСЛЕ ПРИМЕНЕНИЯ",.95f);
  h.text(230,564,"L1 / R1: ",.9f);h.localText(320,564,u8"ВКЛАДКИ   D-PAD: ВЫБОР И ЗНАЧЕНИЕ",.9f);
  h.localText(230,592,u8"X: ВЫБРАТЬ   ТРЕУГОЛЬНИК: ОТМЕНА",.95f);
 }
};
