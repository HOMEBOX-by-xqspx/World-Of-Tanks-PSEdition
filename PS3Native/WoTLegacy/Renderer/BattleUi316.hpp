#pragma once
#include "Session27.hpp"
#include "Progress316.hpp"
#include "Ammo316.hpp"
#if WOT_BLOCK316
#include "UiDamage316.hpp"
#if WOT_USSR320
#include "VehicleIcons320.hpp"
#endif
struct BattleUi316 {
 static constexpr float DamagePanelTop=490;
 static UiAtlas316::Id contour(const VehicleSpec320* v,bool dead){
#if WOT_USSR320
 return VehicleIcons320::get(v,dead);
#else
 (void)v;return dead?UiAtlas316::TankContourDead:UiAtlas316::TankContour;
#endif
 }
 static void label(Hud26& h,float x,float y,const char* name,unsigned value,float scale=1){char s[128];std::snprintf(s,sizeof s,u8"%s %u",name,value);h.brightText(x,y,s,scale);}
 static void button(Hud26& h,float x,float y,float w,const char* text,bool focused=false){h.nineSlice(focused?UiAtlas316::ButtonOver:UiAtlas316::ButtonSkin,x,y,w,22);h.centeredText(x+w*.5f,y+1,text,1,2);if(focused)h.focus(x,y,w,22);}
 static void garage(Hud26& h,const Progress316& p,bool error,unsigned selection=0,const VehicleSpec320* vehicle=nullptr){
  using U=UiAtlas316;h.count=0;char s[128];const char* name=vehicle?vehicle->name:u8"ИС";const char* tier=vehicle?vehicle->tierName():"VII";
  h.nineSlice(U::HeaderSkin,0,0,1280,120);h.sprite(U::HeaderLogo,12,8,131,31);
  h.nineSlice(selection==0?U::RedButtonOver:U::RedButton,530,24,220,46);h.centeredText(640,35,u8"В бой!",1.5f,2);if(selection==0)h.focus(530,24,220,46);
  button(h,822,35,145,u8"Настройки",selection==1);button(h,985,35,110,u8"Выход",selection==2);
  std::snprintf(s,sizeof s,Language363::tr(u8"Кредиты: %u"),p.v[Progress316::Credits]);h.brightText(1112,7,s,.9f);std::snprintf(s,sizeof s,Language363::tr(u8"Опыт: %u"),p.v[Progress316::XP]);h.brightText(1112,27,s,.9f);
  h.titleText(230,93,u8"Ангар",1.1f);h.brightText(12,47,name,1.1f);std::snprintf(s,sizeof s,"%s  %s",tier,vehicle?vehicle->className():u8"Тяжёлый танк");h.localText(12,68,s,.9f);
  // Param rows follow the original hangar Param widget's 27px row spacing.
  h.titleText(1040,160,name,1.3f);const char* names[]={u8"Прочность",u8"Макс. скорость",u8"Урон снаряда",u8"Перезарядка"};const char* values[]={"1000",u8"34 км/ч","160",u8"3.0 с"};
  char stats[4][48];if(vehicle){std::snprintf(stats[0],48,"%u",vehicle->hp);std::snprintf(stats[1],48,Language363::tr(u8"%.0f км/ч"),vehicle->forward*3.6f);std::snprintf(stats[2],48,"%u",vehicle->ammo[vehicle->firstShell()].damage);std::snprintf(stats[3],48,Language363::tr(u8"%.1f с"),vehicle->reload);for(unsigned i=0;i<4;++i)values[i]=stats[i];}
  for(unsigned i=0;i<4;++i){float y=197+i*27;h.nineSlice(U::ResultsBack,1022,y-1,244,26);h.localText(1032,y+2,names[i],.9f);h.brightText(1180,y+2,values[i],.9f);}
  h.nineSlice(U::ResultsBack,0,598,1280,122);h.sprite(U::CarouselSelected,8,608,160,100);if(!vehicle||!std::strcmp(vehicle->id,"IS"))h.sprite(U::TankCard,9,609,158,98);if(vehicle){auto icon=contour(vehicle,false);auto cell=U::cell(icon);h.sprite(icon,50,655,cell.w,cell.h);}std::snprintf(s,sizeof s,"%s  %s",tier,name);h.titleText(20,612,s,.9f);h.localText(188,615,name,1);std::snprintf(s,sizeof s,Language363::tr(u8"Боёв: %u    Побед: %u"),p.v[Progress316::Battles],p.v[Progress316::Wins]);h.localText(188,641,s,.9f);h.hint(U::PS3Dpad,188,677,u8"Выбор");h.hint(U::PS3Cross,320,677,u8"Подтвердить");h.hint(U::PS3RightStick,508,677,u8"Обзор");h.localText(655,681,u8"START: настройки",.85f);if(vehicle)h.hint(U::PS3Square,860,677,u8"Техника СССР");
  if(error){h.nineSlice(U::ResultsBack,340,538,600,40);h.centeredText(640,548,u8"Ошибка сохранения. Повторите действие.",1);}
 }
 static void damagePanel(Hud26& h,const RsxScene& scene,const Bots25& bots){
  unsigned count=0;auto* commands=UiDamage316::commands(count);const float x=0,y=DamagePanelTop;float cosine=std::cos(scene.turret),sine=std::sin(scene.turret);
  for(unsigned i=0;i<count;++i){auto c=commands[i];unsigned state=0;if(c.group){float timer=c.group==1?bots.playerModules.engine:c.group==2?bots.playerModules.gun:c.group==3?bots.playerModules.track:bots.playerModules.crew;state=bots.playerHP<=0?2:timer>0?(c.group>=3?2:1):0;}if(c.state!=state)continue;
   unsigned first=h.count;h.sprite(c.id,x+c.x,y+c.y,c.w,c.h,c.flip);
   if(c.turret&&h.count>first)for(unsigned j=0;j<4;++j){auto& v=h.v[first*4+j];float px=(v.x+1)*640-(x+115),py=(1-v.y)*360-(y+125);v.x=(x+115+px*cosine-py*sine)/640-1;v.y=1-(y+125+px*sine+py*cosine)/360;}
  }
  h.nineSlice(UiAtlas316::LoadingBack,x+1,y+20,227,23);float hp=std::clamp(bots.playerHP/float(scene.vehicle?scene.vehicle->hp:1000),0.f,1.f);auto fill=UiAtlas316::cell(UiAtlas316::LoadingFill);if(hp>0)h.spritePart(UiAtlas316::LoadingFill,x+5,y+24,219*hp,13,0,0,fill.w*hp,fill.h);
  char s[64];std::snprintf(s,sizeof s,"%d / %u",bots.playerHP,scene.vehicle?scene.vehicle->hp:1000);h.centeredText(x+116,y+23,s,.9f,1);h.localText(x+3,y+2,scene.vehicle?scene.vehicle->name:u8"ИС",.85f);std::snprintf(s,sizeof s,Language363::tr(u8"%.0f км/ч"),scene.body.speed*3.6f);h.centeredText(x+116,y+184,s,.85f,1);
 }
 static void dpad(Hud26& h,float x,float y,unsigned direction){const UiAtlas316::Id icons[]={UiAtlas316::PS3DpadLeft,UiAtlas316::PS3DpadUp,UiAtlas316::PS3DpadRight};h.sprite(icons[direction],x,y,22,22);}
 static void ammunition(Hud26& h,const Ammo316& ammo,const Combat24& gun){using U=UiAtlas316;const U::Id live[]={U::AP,U::APCR,U::HE},empty[]={U::NoAP,U::NoAPCR,U::NoHE};
  for(unsigned i=0;i<3;++i){float x=547+i*62;h.sprite(i==ammo.selected?U::ShellSelected:U::ShellSlot,x,649,57,57);unsigned kind=ammo.shells[i].kind;unsigned icon=kind==2?2:kind==1?1:0;h.sprite(kind==3?(ammo.count[i]?U::HEAT:U::NoHEAT):ammo.count[i]?live[icon]:empty[icon],x+7,656,43,43);dpad(h,x+3,652,i);char s[16];std::snprintf(s,sizeof s,"%u",ammo.count[i]);h.brightText(x+51-Hud26::textWidth(s,.85f),688,s,.85f);}
  h.nineSlice(U::LoadingBack,547,618,181,23);float ready=1-std::clamp(gun.reload/std::max(.01f,gun.reloadSeconds),0.f,1.f);auto c=U::cell(U::LoadingFill);if(ready>0)h.spritePart(U::LoadingFill,551,622,173*ready,13,0,0,c.w*ready,c.h);char s[64];if(gun.reload>0)std::snprintf(s,sizeof s,Language363::tr(u8"Перезарядка: %.1f с"),gun.reload);else std::snprintf(s,sizeof s,u8"%s",ammo.available()?u8"Готов":u8"Нет снарядов");h.centeredText(638,622,s,.9f,1);
 }
 static void roster(Hud26& h,const Bots25& bots){
  char text[160];h.rect(8,42,240,1,Hud26::Green);h.rect(1032,42,240,1,Hud26::Red);
  std::snprintf(text,sizeof text,Language363::tr(u8"Союзники: %u / %u"),bots.living(true),bots.total(true));h.brightText(12,24,text,.85f);std::snprintf(text,sizeof text,Language363::tr(u8"Противники: %u / %u"),bots.living(false),bots.total(false));h.rightText(1268,24,text,.85f);
  auto row=[&](bool ally,unsigned index,const char* nick,const VehicleSpec320* spec,int hp){float y=51+index*22;bool dead=hp<=0;std::snprintf(text,sizeof text,"%s / %s",nick,spec?spec->name:u8"ИС");float scale=std::min(.68f,137.f/std::max(1.f,Hud26::textWidth(text)));if(ally)h.styledText(12,y,text,scale,dead?3:1);else h.rightText(1268,y,text,scale,dead?3:1);h.sprite(contour(spec,dead),ally?177:1034,y-1,64,22,!ally);h.styledText(ally?151:1104,y,spec?spec->tierName():"VII",.76f,dead?3:1);};
  row(true,0,u8"Игрок",bots.vehicle,bots.playerHP);unsigned left=1,right=0;for(const auto& b:bots.bots)if(b.spawned)row(b.ally,b.ally?left++:right++,Bots25::nickname(b),b.body.spec,b.hp);
 }
 static void teamMarkers(Hud26& h,const Bots25& bots){bool allies[10]{},enemies[10]{};unsigned na=1,ne=0;allies[0]=bots.playerHP>0;for(const auto& b:bots.bots)if(b.spawned){if(b.ally&&na<10)allies[na++]=b.hp>0;else if(!b.ally&&ne<10)enemies[ne++]=b.hp>0;}
  for(unsigned i=0;i<na;++i){h.diamond(610-float(na-1-i)*13,14,4.5f,Hud26::BrightGreen,allies[i]);}
  for(unsigned i=0;i<ne;++i){h.diamond(670+i*13,14,4.5f,Hud26::BrightRed,enemies[i]);}
 }
 static void battle(Hud26& h,const Session27& session,const RsxScene& scene,const Bots25& bots,const Combat24& gun,const Round316&,const RMat& matrix,const Ammo316& ammo=Ammo316{}){
  using U=UiAtlas316;using C=Hud26;h.count=0;char s[128];damagePanel(h,scene,bots);ammunition(h,ammo,gun);roster(h,bots);teamMarkers(h,bots);
  std::snprintf(s,sizeof s,"%u : %u",bots.dead,bots.total(true)-bots.living(true));h.centeredText(640,3,s,1.2f,2);unsigned left=unsigned(std::ceil(std::max(0.f,900.f-session.elapsed)));std::snprintf(s,sizeof s,"%02u:%02u",left/60,left%60);h.centeredText(640,27,s,1,1);
  h.nineSlice(U::ResultsBack,1056,496,224,224);h.quad(C::MapLeft,C::MapTop,C::MapPixels,C::MapPixels,.5f/512,.5f/512,255.5f/512,255.5f/512);for(int i=1;i<10;++i){h.rect(C::MapLeft+i*C::MapPixels/10,C::MapTop,1,C::MapPixels,C::Border);h.rect(C::MapLeft,C::MapTop+i*C::MapPixels/10,C::MapPixels,1,C::Border);}h.marker(scene.x,scene.z,C::Green);
  for(const auto& b:bots.bots)if(b.spawned&&b.hp>0&&(b.ally||b.spot.visible()||scene.observing)){h.marker(b.body.x,b.body.z,b.ally?C::Green:C::Red);float x=0,y=0;if(C::project(matrix,{b.body.x,b.body.y+3.8f,b.body.z},x,y)&&x>65&&x<1215&&y>65&&y<410){h.rect(x-32,y,64,5,C::Track);h.rect(x-32,y,64*b.hp/float(b.maxHP),5,b.ally?C::BrightGreen:C::BrightRed);std::snprintf(s,sizeof s,"%s %s",b.body.spec?b.body.spec->tierName():"VII",b.body.spec?b.body.spec->name:u8"ИС");h.centeredText(x,y-37,s,.85f,1);h.centeredText(x,y-21,Bots25::nickname(b),.8f,1);std::snprintf(s,sizeof s,"%d/%d",b.hp,b.maxHP);h.centeredText(x,y-2,s,.65f,1);}}
  float px=0,py=0;if(C::mapPoint(scene.x,scene.z,px,py))h.rect(std::clamp(px+std::sin(scene.yaw+scene.turret)*9-1,C::MapLeft,C::MapLeft+C::MapPixels-2),std::clamp(py-std::cos(scene.yaw+scene.turret)*9-1,C::MapTop,C::MapTop+C::MapPixels-2),2,2,C::Yellow);
  if(bots.playerDetected){h.sprite(U::CrewAlert,620,74,30,30);h.centeredText(635,107,u8"Обнаружен",.9f,1);}
  if(bots.outgoing.timer>0){const auto& hit=bots.outgoing.last;h.centeredText(640,430,hit.outcome==Armor291::Penetration?u8"Пробитие!":hit.outcome==Armor291::Ricochet?u8"Рикошет":u8"Броня не пробита",1,1);if(hit.damage){std::snprintf(s,sizeof s,"-%d",hit.damage);h.centeredText(640,450,s,1.2f,2);}}
  if(bots.incoming.timer>0&&bots.incoming.last.damage){std::snprintf(s,sizeof s,Language363::tr(u8"Получен урон: %d"),bots.incoming.last.damage);h.brightText(12,456,s,.9f);}
  if(bots.playerHP>0){RVec p{},d{};float x=0,y=0;if(scene.muzzle(p,d)&&C::project(matrix,{p.x+d.x*100,p.y+d.y*100,p.z+d.z*100},x,y)){float xx=std::clamp(x,3.f,1277.f),yy=std::clamp(y,3.f,717.f);h.rect(xx-3,yy-3,6,6,C::Border);h.rect(xx-1,yy-1,2,2,C::White);float r=std::clamp(bots.aimState.spread*(scene.sniper?1584.f:560.f),5.f,52.f);for(int i=0;i<16;++i){float a=i*.39269908f,sx=x+std::cos(a)*r,sy=y+std::sin(a)*r;if(sx>=1&&sx<=1279&&sy>=1&&sy<=719)h.rect(sx-1,sy-1,2,2,C::White);}}}
  if(bots.playerHP>0){h.hint(U::PS3L2,240,681,u8"Прицел");h.hint(U::PS3R2,800,681,u8"Огонь");h.hint(U::PS3LeftStick,240,645,u8"Движение");}
  else {h.hint(U::PS3L1,240,681,u8"Предыдущий танк");h.hint(U::PS3R1,800,681,u8"Следующий танк");h.hint(U::PS3RightStick,240,645,u8"Обзор");h.centeredText(640,92,u8"Наблюдение за боем",1,2);}
  h.localText(800,649,u8"START: меню",.85f);
  if(session.grace>0){h.centeredText(640,222,u8"До начала боя осталось",1.3f,2);std::snprintf(s,sizeof s,"%u",unsigned(std::ceil(session.grace)));h.centeredText(640,257,s,2.8f,2);}
 }
 static void pause(Hud26& h,bool error,unsigned selection=0){h.count=0;h.nineSlice(UiAtlas316::WindowSkin,480,203,320,290);h.centeredText(640,222,u8"Меню",1.2f,2);button(h,500,272,280,u8"Продолжить",selection==0);button(h,500,310,280,u8"Настройки",selection==1);button(h,500,348,280,u8"Выйти в ангар",selection==2);const Hud26::Hint row[]={{UiAtlas316::PS3Dpad,u8"Навигация"},{UiAtlas316::PS3Cross,u8"Принять"}};h.hintRow(640,382,row,2,.8f,18);if(error)h.centeredText(640,432,u8"Ошибка записи. Повторите выход.",.85f,1);}
 static void results(Hud26& h,const Round316& r,const Progress316& p,unsigned selection=0){h.count=0;h.nineSlice(UiAtlas316::WindowSkin,175,112,930,495);h.centeredText(640,132,r.outcome==Round316::Victory?u8"Победа!":r.outcome==Round316::Draw?u8"Ничья":u8"Поражение",1.5f,2);h.nineSlice(UiAtlas316::ResultsBack,192,175,896,353);h.titleText(214,185,u8"Личный результат",1.1f);
  const char* names[]={u8"Нанесено урона",u8"Уничтожено",u8"Выстрелы",u8"Попадания",u8"Пробития"};const unsigned vals[]={r.damage,r.kills,r.shots,r.hits,r.penetrations};char s[128];for(unsigned i=0;i<5;++i){h.localText(238,230+i*29,names[i]);std::snprintf(s,sizeof s,"%u",vals[i]);h.brightText(495,230+i*29,s);}
  label(h,700,230,u8"Кредиты:",r.credits,1.1f);label(h,700,264,u8"Опыт:",r.xp,1.1f);label(h,700,322,u8"Всего кредитов:",p.v[Progress316::Credits],.95f);label(h,700,349,u8"Всего опыта:",p.v[Progress316::XP],.95f);
  if(r.settled){button(h,630,549,210,u8"Повторить бой",selection==0);button(h,860,549,210,u8"В ангар",selection==1);h.hint(UiAtlas316::PS3Dpad,238,548,u8"Выбор");h.hint(UiAtlas316::PS3Cross,388,548,u8"Подтвердить");h.localText(238,466,u8"Результат сохранён",1);}else{h.brightText(238,454,u8"Не удалось сохранить результат");button(h,630,549,440,u8"Повторить сохранение",true);h.hint(UiAtlas316::PS3Square,238,548,u8"Повторить запись");}
 }
};
#endif
