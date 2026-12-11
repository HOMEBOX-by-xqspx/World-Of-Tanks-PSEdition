#pragma once
#include "LanguageSave363.hpp"
#include "Hud26.hpp"
#include "StickInput.hpp"

struct LanguageMenu363 {
 bool open=false,required=false,error=false;unsigned selected=0;StickInput previous;
 void show(const StickInput& p,bool first){open=true;required=first;error=false;selected=unsigned(Language363::current);previous=p;}
 bool update(const StickInput& p,bool blocked){bool change=(p.up&&!previous.up)||(p.down&&!previous.down)||(p.left&&!previous.left)||(p.right&&!previous.right);bool accept=p.cross&&!previous.cross,cancel=p.triangle&&!previous.triangle;previous=p;if(!open||blocked)return false;
  if(change){selected=1-selected;error=false;}
  if(cancel&&!required){open=false;return false;}
  if(accept){LanguageSave363 record;record.code=selected;if(record.save(Language363::savePath)){Language363::current=static_cast<Language363::Code>(selected);open=false;error=false;return true;}error=true;}
  return false;
 }
 void compose(Hud26& h)const{
#if WOT_BLOCK316
  using U=UiAtlas316;h.count=0;h.nineSlice(U::WindowSkin,280,160,720,360);
  h.centeredText(640,181,u8"Выберите язык",1.2f,2);if(required)h.centeredText(640,211,"Choose your language",.9f,1);
  const char* names[]={u8"Русский / Russian",u8"English / Английский"};
  for(unsigned i=0;i<2;++i){float y=263+i*62;h.nineSlice(i==selected?U::ButtonOver:U::ButtonSkin,350,y,580,44);h.centeredText(640,y+10,names[i],1.15f,2);if(i==selected)h.focus(350,y,580,44);}
  if(error)h.centeredText(640,398,required&&selected==Language363::English?"Could not save the language. Please try again.":u8"Ошибка сохранения языка. Повторите выбор.",.8f,5);
  else h.centeredText(640,398,u8"Настройка языка будет сохранена",.85f,1);
  h.hint(U::PS3Dpad,346,461,u8"Выбор");h.hint(U::PS3Cross,520,461,u8"Сохранить выбор");if(!required)h.hint(U::PS3Triangle,794,461,u8"Назад");
#else
  (void)h;
#endif
 }
};
