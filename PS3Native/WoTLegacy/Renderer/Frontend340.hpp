#pragma once
#include "Economy340.hpp"
#include "BattlePlan350.hpp"
#include "VehicleIcons320.hpp"
#include "ResearchView352.hpp"
#include <vector>

struct Frontend340 {
 enum Window {None,Fleet,Warehouse,Shop,Research,BattleSetup,ExitConfirm};
 enum Action {Nothing,VehicleChanged,Settings,Exit,StartBattle};
 Window window=None;
 unsigned top=3,cursor=0,nation=0,tab=0,setupRow=0,teamSize=3,mapChoice=0;
 unsigned researchVehicle=0;
 int branchParent=-1;
 bool randomBattle=true,confirmNo=true,mapPreviewReady=true;
 StickInput previous;
 Economy340::Result status=Economy340::OK;
 float statusTime=0;
 static constexpr float ButtonWidth=168,ButtonHeight=42,ButtonLeft=22,ButtonGap=10,ButtonTop=18;
 static const char* topName(unsigned i){static const char* const names[]={u8"АНГАР",u8"СКЛАД",u8"МАГАЗИН",u8"В БОЙ",u8"ИССЛЕДОВАНИЯ",u8"НАСТРОЙКИ",u8"ВЫХОД"};
 return names[i<7?i:0];
 }
 static UiAtlas316::Id flag(unsigned i){static const UiAtlas316::Id ids[]={UiAtlas316::NationAll,UiAtlas316::NationUssr,UiAtlas316::NationGermany,UiAtlas316::NationUsa,UiAtlas316::NationFrance,UiAtlas316::NationUk,UiAtlas316::NationChina};
 return ids[i<7?i:0];
 }
 static const char* country(unsigned i){static const char* const names[]={u8"Все страны",u8"СССР",u8"Германия",u8"США",u8"Франция",u8"Великобритания",u8"Китай"};
 return names[i<7?i:0];
 }
 std::vector<unsigned> items(const Economy340& e)const{
  std::vector<unsigned> result;
  if(window==Fleet&&nation>VehicleCatalog320::NationCount)return result;
  if(window==Fleet||!tab){for(unsigned i=0;i<VehicleCatalog320::Count;++i)if((window!=Shop||VehicleCatalog320::battleEligible(i))&&(window!=Fleet||!nation||VehicleCatalog320::nation(i)==nation)&&(window!=Warehouse||e.owns(i)))result.push_back(i);
  return result;
  }
  for(unsigned i=VehicleCatalog320::Count;i<ResearchData340::Count;++i)if(ResearchData340::fits(i,window==Research?researchVehicle:e.selected)&&(window!=Warehouse||e.quantity[i]))result.push_back(i);
  return result;
 }
 void show(Window next,const StickInput& pad){window=next;
 cursor=0;
 if(next==Research)nation=1;
 branchParent=-1;
 tab=0;
 previous=pad;
 statusTime=0;
 confirmNo=true;
 setupRow=0;
 }
 bool modal()const{return window!=None;
 }
 Action update(const StickInput& pad,bool blocked,Economy340& economy,const std::string& path,float dt){
  bool left=pad.left&&!previous.left,right=pad.right&&!previous.right,up=pad.up&&!previous.up,down=pad.down&&!previous.down,cross=pad.cross&&!previous.cross,back=pad.triangle&&!previous.triangle,square=pad.square&&!previous.square,l1=pad.l1&&!previous.l1,r1=pad.r1&&!previous.r1,start=pad.start&&!previous.start,l2=pad.l2&&!previous.l2,r2=pad.r2&&!previous.r2;
  previous=pad;
  statusTime=std::max(0.f,statusTime-std::clamp(dt,0.f,.1f));
  if(blocked)return Nothing;
  auto operation=[&](Economy340::Result result){status=result;
  statusTime=4;
  };
  if(window==None){
   if(left)top=top?top-1:6;
   if(right)top=(top+1)%7;
   if(start)return Settings;
   if(square){show(Fleet,pad);
   return Nothing;
   }
   if(cross){switch(top){case 0:window=None;
   break;
   case 1:show(Warehouse,pad);
   break;
   case 2:show(Shop,pad);
   break;
   case 3:show(BattleSetup,pad);
   break;
   case 4:show(Research,pad);
   cursor=researchVehicle=economy.selected;
   nation=VehicleCatalog320::nation(economy.selected);
   {auto tree=ResearchView352::nodes(false,researchVehicle);if(tree[ResearchView352::index(tree,cursor)].id!=cursor){tab=1;cursor=0;}}
   break;
   case 5:return Settings;
   case 6:show(ExitConfirm,pad);
   break;
   }}
   return Nothing;
  }
  if(window==Research){
   if(!tab&&(l1||r1)){nation=unsigned((int(VehicleCatalog320::nation(researchVehicle))-1+(r1?1:VehicleCatalog320::NationCount-1))%VehicleCatalog320::NationCount)+1;cursor=researchVehicle=VehicleCatalog320::root(nation);return Nothing;}
   if(back||l2){if(tab){tab=0;cursor=researchVehicle;}else window=None;return Nothing;}
   auto a=ResearchView352::nodes(tab!=0,researchVehicle);
   unsigned focus=tab?std::min(cursor,unsigned(a.size()-1)):ResearchView352::index(a,cursor);
   if(left||right||up||down||l1||r1)focus=ResearchView352::move(a,focus,(right||r1)?1:(left||l1)?-1:0,down?1:up?-1:0);
   cursor=tab?focus:a[focus].id;unsigned n=a[focus].id;
   if((!tab&&(cross||r2))||(tab&&square&&n<VehicleCatalog320::Count&&n!=researchVehicle)){researchVehicle=n;tab=1;cursor=0;return Nothing;}
   if((tab&&cross)||(!tab&&square)){
    if(!economy.known(n)&&!(n<VehicleCatalog320::Count&&ResearchData340::node(n).gold))operation(economy.research(path,n,tab?researchVehicle:VehicleCatalog320::Count));
    else if(!economy.quantity[n])operation(economy.buy(path,n));
    else {auto result=n<VehicleCatalog320::Count?economy.select(path,n):economy.equip(path,researchVehicle,n);operation(result);if(result==Economy340::OK&&(n<VehicleCatalog320::Count||researchVehicle==economy.selected)){if(n<VehicleCatalog320::Count)window=None;return VehicleChanged;}}
   }return Nothing;
  }
  if(back){window=None;
  return Nothing;
  }
  if(window==ExitConfirm){if(left||right)confirmNo=!confirmNo;
  if(cross){if(!confirmNo)return Exit;
  window=None;
  }return Nothing;
  }
  if(window==BattleSetup){
   if(up)setupRow=setupRow?setupRow-1:3;
   if(down)setupRow=(setupRow+1)%4;
   if(left||right){if(setupRow==0)randomBattle=!randomBattle;
   else if(setupRow==1){mapChoice=unsigned((int(mapChoice)+(right?1:int(MapData356::Count)))%int(MapData356::Count+1));
   randomBattle=false;
   }else if(setupRow==2){teamSize=unsigned(std::clamp(int(teamSize)+(right?1:-1),3,10));
   randomBattle=false;
   }}
   if(cross&&setupRow==3){window=None;
   return StartBattle;
   }return Nothing;
  }
  if(window==Fleet){if(l1)nation=nation?nation-1:6;
  if(r1)nation=(nation+1)%7;
  if(l1||r1)cursor=0;
  }
  else if(l1||r1){tab^=1;
  cursor=window==Research&&!tab?economy.selected:0;
  }
  auto list=items(economy);
  if(list.empty())return Nothing;
  cursor=std::min(cursor,unsigned(list.size()-1));
  if(up)cursor=cursor?cursor-1:unsigned(list.size()-1);
  if(down)cursor=(cursor+1)%unsigned(list.size());
  if(left)cursor=cursor>=8?cursor-8:0;
  if(right)cursor=std::min(unsigned(list.size()-1),cursor+8);
  unsigned n=list[cursor];
  if(window==Fleet&&cross){auto result=economy.select(path,n);
  operation(result);
  if(result==Economy340::OK){window=None;
  return VehicleChanged;
  }}
  else if(window==Shop&&cross)operation(economy.buy(path,n));
  else if(window==Warehouse){if(square)operation(economy.sell(path,n));
  if(cross){auto result=n<VehicleCatalog320::Count?economy.select(path,n):economy.equip(path,economy.selected,n);
  operation(result);
  if(result==Economy340::OK){window=None;
  return VehicleChanged;
  }}}
  return Nothing;
 }
 static void button(Hud26& h,float x,float y,float w,float height,const char* label,bool focus,bool red=false){using U=UiAtlas316;
 unsigned first=h.count;h.nineSlice(red?(focus?U::RedButtonOver:U::RedButton):(focus?U::ButtonOver:U::ButtonSkin),x,y,w,height+(red?7:0));if(red)h.clip(first,x,y,x+w,y+height); // Original red skin has a seven-pixel lower tail.
 h.centeredText(x+w*.5f,y+(height-20)*.5f,label,1,2);
 if(focus)h.focus(x,y,w,height);
 }
 static void iconValue(Hud26& h,UiAtlas316::Id icon,float x,float y,const char* title,unsigned value){h.sprite(icon,x,y,24,24);
 h.localText(x+30,y,title,.8f);
 char s[48];
 std::snprintf(s,sizeof s,"%u",value);
 h.brightText(x+30,y+17,s,.95f);
 }
 void garage(Hud26& h,const Economy340& e,const VehicleSpec320& v,bool saveError=false)const{
  using U=UiAtlas316;
  h.count=0;
  h.nineSlice(U::HeaderSkin,0,0,1280,77);
  for(unsigned i=0;i<7;++i)button(h,ButtonLeft+i*(ButtonWidth+ButtonGap),ButtonTop,ButtonWidth,ButtonHeight,topName(i),i==top,i==3);
  h.nineSlice(U::ResultsBack,0,568,1280,152);
  h.nineSlice(U::CarouselSelected,12,579,220,129);
  h.sprite(flag(VehicleCatalog320::nation(e.selected)),24,590,40,24);
  char text[160];
  std::snprintf(text,sizeof text,"%s  %s",v.tierName(),v.name);
  h.titleText(74,590,text,.95f);
  auto icon=VehicleIcons320::get(&v);
  auto cell=U::cell(icon);
  h.sprite(icon,38,629,cell.w*1.4f,cell.h*1.4f);
  h.localText(24,680,v.className(),.82f);
  h.titleText(254,582,u8"ХАРАКТЕРИСТИКИ",.95f);
  const char* labels[]={u8"Прочность",u8"Скорость",u8"Урон",u8"Перезарядка"};
  char values[4][40];
  std::snprintf(values[0],40,"%u HP",v.hp);
  std::snprintf(values[1],40,Language363::tr(u8"%.0f км/ч"),v.forward*3.6f);
  std::snprintf(values[2],40,"%u",v.ammo[v.firstShell()].damage);
  std::snprintf(values[3],40,Language363::tr(u8"%.1f с"),v.reload);
  for(unsigned i=0;i<4;++i){float y=609+i*23;
  h.localText(254,y,labels[i],.85f);
  h.brightText(423,y,values[i],.9f);
  }
  iconValue(h,U::Credits,600,585,u8"Кредиты",e.career.v[Progress316::Credits]);
  iconValue(h,U::Experience,802,585,u8"Опыт танка",e.vehicleXP[e.selected]);
  iconValue(h,U::FreeExperience,600,631,u8"Свободный опыт",e.career.v[Progress316::XP]);
  iconValue(h,U::Gold,802,631,u8"Золото",e.gold);
  std::snprintf(text,sizeof text,Language363::tr(u8"За бой: +%u кредитов  +%u опыта"),e.career.v[Progress316::LastCredits],e.career.v[Progress316::LastXP]);
  h.localText(600,686,VehicleCatalog320::appearanceFallback(e.selected)?u8"Type 59 G: стандартный облик Type 59":VehicleCatalog320::battleEligible(e.selected)?text:u8"Архивная T23: пулемёт 12,7 мм; тренировка",.8f);
  h.rightHint(U::PS3Dpad,1230,578,u8"Меню");
  h.rightHint(U::PS3Cross,1230,611,u8"Открыть");
  h.rightHint(U::PS3Square,1230,644,u8"Техника");
  h.rightHint(U::PS3RightStick,1230,677,u8"Обзор");
  if(saveError){h.nineSlice(U::ResultsBack,355,506,570,40);
  h.centeredText(640,517,u8"Ошибка сохранения. Повторите действие.",.95f,1);
  }
  if(window!=None)composeWindow(h,e);
 }
 static const char* researchAction(const Economy340& e,unsigned n){if(!e.known(n)&&!(n<VehicleCatalog320::Count&&ResearchData340::node(n).gold))return u8"Исследовать";if(!e.quantity[n])return u8"Купить";return n<VehicleCatalog320::Count?u8"В ангар":u8"Установить";}
 void hints(Hud26& h,const Economy340* e=nullptr,unsigned node=0)const{using U=UiAtlas316;
 Hud26::Hint row[8];unsigned n=0;row[n++]={U::PS3Dpad,u8"Выбор"};row[n++]={U::PS3Cross,window==Shop?u8"Купить":window==Research?(e?researchAction(*e,node):u8"Действие"):window==Warehouse?u8"Установить":window==BattleSetup?u8"Начать":u8"Выбрать"};
 if(window==Research||window==Warehouse)row[n++]={U::PS3Square,window==Research?u8"Купить":u8"Продать"};
 if(window!=ExitConfirm&&window!=BattleSetup){row[n++]={U::PS3L1,window==Fleet?u8"Страна":u8"Раздел"};row[n++]={U::PS3R1,window==Fleet?u8"Страна":u8"Раздел"};}
 if(window==Research){row[n++]={U::PS3L2,u8"Техника"};row[n++]={U::PS3R2,u8"Модули"};}
 if(window!=ExitConfirm){row[n++]={U::PS3Triangle,u8"Назад"};}
 h.hintRow(640,508,row,n,.78f,30);
 }
 static void requirement(Hud26& h,const Economy340& e,unsigned node){
  if(e.known(node))return;
  auto* link=e.requirement(node);
  if(!link)return;
  char text[240];std::snprintf(text,sizeof text,Language363::tr(u8"Требуется: %s / %s; %u опыта"),VehicleCatalog320::get(link->vehicle).name,ResearchData340::node(link->from).name,Economy340::researchCost(*link));h.centeredText(570,486,text,std::min(.8f,870.f/std::max(1.f,Hud26::textWidth(text))),1);
 }
 void composeWindow(Hud26& h,const Economy340& e)const{
  using U=UiAtlas316;
  if(window==Research){ResearchView352::compose(h,e,tab!=0,researchVehicle,cursor,status,statusTime);return;}
  char text[240];
  h.nineSlice(U::WindowSkin,102,90,1076,465);
  const char* title=window==Fleet?u8"ВЫБОР ТЕХНИКИ":window==Warehouse?u8"СКЛАД":window==Shop?u8"МАГАЗИН":window==Research?u8"ИССЛЕДОВАНИЯ":window==BattleSetup?u8"В БОЙ":u8"ВЫХОД";
  h.titleText(124,102,title,1.15f);
  if(window==ExitConfirm){h.centeredText(640,228,u8"Выйти из игры?",1.25f,1);
  button(h,410,315,210,42,u8"ВЫЙТИ",!confirmNo);
  button(h,660,315,210,42,u8"ОСТАТЬСЯ",confirmNo);
  hints(h);
  return;
  }
  if(window==BattleSetup){
   h.nineSlice(U::ResultsBack,164,165,296,252);unsigned choice=randomBattle?0:mapChoice;
   if(choice&&mapPreviewReady)h.quad(172,173,280,175,0,0,256.f/2048,160.f/1024,false);else h.centeredText(312,214,"?",4,2);
   h.centeredText(312,373,choice?MapData356::get(choice-1).name:u8"Случайная карта",.95f,1);
   const char* names[]={u8"Подбор боя",u8"Карта",u8"Команды",u8"НАЧАТЬ БОЙ"};
   for(unsigned i=0;i<4;++i){float y=165+i*69;button(h,492,y,620,45,i==3?names[i]:"",setupRow==i,i==3);
    if(i<3){h.titleText(512,y+12,names[i],.95f);const char* value=i==0?(randomBattle?u8"Случайный бой":u8"По настройкам"):i==1?(choice?MapData356::get(choice-1).name:u8"Случайная карта"):nullptr;
     if(i==2){if(randomBattle)std::snprintf(text,sizeof text,u8"Случайно");else std::snprintf(text,sizeof text,"%u x %u",teamSize,teamSize);value=text;}
     h.rightText(1092,y+12,value,.95f);
    }
   }hints(h);return;
  }
  if(window==Fleet){for(unsigned i=0;i<7;++i){float x=265+i*96;
  h.sprite(flag(i),x,130,40,24);
  if(i==nation)h.focus(x-4,126,48,32);
  }h.localText(124,137,country(nation),.95f);
  }
  else {button(h,300,130,220,28,u8"Техника",!tab);
  button(h,540,130,220,28,u8"Модули",tab!=0);
  h.localText(804,135,VehicleCatalog320::get(window==Research?(tab?researchVehicle:std::min(cursor,VehicleCatalog320::Count-1)):e.selected).name,.9f);
  }
  auto list=items(e);
  if(list.empty()){h.centeredText(640,275,u8"Техника страны пока недоступна",1.1f,1);
  hints(h);
  return;
  }
  unsigned chosen=std::min(cursor,unsigned(list.size()-1)),first=chosen/8*8;

  for(unsigned row=first;row<std::min(first+8,unsigned(list.size()));++row){unsigned n=list[row];
  const auto& node=ResearchData340::node(n);
  float y=174+(row-first)*34;
  if(row==chosen){h.nineSlice(U::ButtonOver,121,y-2,888,30);
  h.focus(121,y-2,888,30);
  }
   if(n<VehicleCatalog320::Count){auto icon=VehicleIcons320::get(&VehicleCatalog320::get(n));
   auto cell=U::cell(icon);
   h.sprite(icon,131,y,cell.w,cell.h);
   std::snprintf(text,sizeof text,"%s  %s%s",VehicleCatalog320::get(n).tierName(),node.name,VehicleCatalog320::appearanceFallback(n)?u8" [стандартный облик]":VehicleCatalog320::battleEligible(n)?"":u8" [архив]");
   }else std::snprintf(text,sizeof text,"%s",node.name);
   h.brightText(n<VehicleCatalog320::Count?218:135,y+3,text,.88f);
   const char* state=e.quantity[n]?u8"Куплено":e.known(n)?u8"Исследовано":u8"Не исследовано";
   h.localText(625,y+3,state,.85f);
   if(window==Warehouse){std::snprintf(text,sizeof text,Language363::tr(u8"%u шт. / установлено %u"),e.quantity[n],n<VehicleCatalog320::Count?0:e.mounted(n));
   h.brightText(825,y+3,text,.82f);
   }else {auto* route=e.route(n);
   if(window==Research&&!e.known(n)){std::snprintf(text,sizeof text,route?Language363::tr(u8"%u опыта"):u8"Недоступно",route?Economy340::researchCost(*route):0);
   h.sprite(U::Experience,850,y,21,21);
   }else {std::snprintf(text,sizeof text,"%u",Economy340::price(n));
   h.sprite(U::Credits,850,y,21,21);
   }h.brightText(880,y+3,text,.88f);
   }
  }
  requirement(h,e,list[chosen]);
  std::snprintf(text,sizeof text,Language363::tr(u8"Страница %u / %u"),chosen/8+1,unsigned((list.size()+7)/8));
  h.centeredText(640,461,text,.85f,1);
  hints(h,&e,list[chosen]);
  if(statusTime>0)h.centeredText(640,439,Economy340::message(status),.85f,status==Economy340::OK?4:5);
 }
};
