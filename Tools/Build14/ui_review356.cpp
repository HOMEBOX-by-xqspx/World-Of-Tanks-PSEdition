// Review-only host exporter. Calls the current runtime UI, writes no game saves.
#include "Frontend340.hpp"
#include "SettingsMenu311.hpp"
#include "BattleUi316.hpp"
#include "BotChat350.hpp"
#include "Loading30.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cassert>

int main(int argc,char** argv){
 assert(argc==2);std::filesystem::path out=argv[1];std::filesystem::create_directories(out);
 std::ofstream manifest(out/"screens.tsv",std::ios::binary);Hud26 hud;unsigned serial=0;
 auto dump=[&](const char* category,const std::string& title,const char* background="ui",unsigned map=0){assert(hud.count&&hud.count<Hud26::MaxQuads);std::string name="screen_"+std::to_string(++serial)+".bin";std::ofstream f(out/name,std::ios::binary);uint32_t n=hud.count;f.write((const char*)&n,4);f.write((const char*)hud.v.data(),n*4*sizeof(TankVertex));manifest<<name<<'\t'<<category<<'\t'<<title<<'\t'<<background<<'\t'<<map<<'\n';};
 Economy340 economy;economy.selected=0;economy.career.v[Progress316::Credits]=48500;economy.career.v[Progress316::XP]=6000;economy.gold=250;economy.grantVehicle(13);economy.grantVehicle(0);
 for(unsigned nation=2;nation<=5;++nation)economy.grantVehicle(VehicleCatalog320::root(nation));
 economy.vehicleXP[0]=2400;Frontend340 front;
 auto garage=[&](const std::string& title){if(front.window!=Frontend340::None)front.top=front.window==Frontend340::Shop?2:front.window==Frontend340::Warehouse?1:front.window==Frontend340::Research?4:front.window==Frontend340::BattleSetup?3:front.window==Frontend340::ExitConfirm?6:0;front.garage(hud,economy,VehicleCatalog320::get(economy.selected));dump("01_Ангар_и_окна",title);};
 front.window=Frontend340::None;garage(u8"Ангар — главный экран");
 front.garage(hud,economy,VehicleCatalog320::get(economy.selected),true);dump("01_Ангар_и_окна",u8"Ангар — ошибка сохранения");
 for(unsigned i=0;i<7;++i){front.top=i;garage(std::string(u8"Верхнее меню — ")+front.topName(i));}
 for(unsigned nation=1;nation<=6;++nation){front.show(Frontend340::Fleet,{});front.nation=nation;garage(std::string(u8"Выбор техники — ")+front.country(nation));}
 for(auto window:{Frontend340::Shop,Frontend340::Warehouse})for(unsigned tab=0;tab<2;++tab){front.show(window,{});front.tab=tab;garage(std::string(window==Frontend340::Shop?u8"Магазин — ":u8"Склад — ")+(tab?u8"модули":u8"техника"));}
 for(unsigned status=0;status<=unsigned(Economy340::WriteFailed);++status){front.show(Frontend340::Shop,{});front.status=Economy340::Result(status);front.statusTime=4;garage(std::string(u8"Сообщение операции — ")+Economy340::message(front.status));}
 for(unsigned selection=0;selection<2;++selection){front.show(Frontend340::ExitConfirm,{});front.confirmNo=selection==0;garage(selection?u8"Выход — Да":u8"Выход — Нет");}
 for(unsigned nation=1;nation<=6;++nation){unsigned vehicle=VehicleCatalog320::root(nation);economy.selected=vehicle;front.show(Frontend340::Research,{});front.top=4;front.researchVehicle=front.cursor=vehicle;front.nation=nation;
  front.garage(hud,economy,VehicleCatalog320::get(vehicle));dump("02_Исследования",std::string(u8"Дерево — ")+front.country(nation));
  unsigned last=vehicle;for(unsigned i=0;i<VehicleCatalog320::Count;++i)if(VehicleCatalog320::nation(i)==nation&&VehicleCatalog320::get(i).tier>VehicleCatalog320::get(last).tier)last=i;
  front.cursor=last;front.garage(hud,economy,VehicleCatalog320::get(vehicle));dump("02_Исследования",std::string(u8"Дерево — верхние уровни — ")+front.country(nation));
  front.tab=1;front.cursor=0;front.garage(hud,economy,VehicleCatalog320::get(vehicle));dump("02_Исследования",std::string(u8"Модули стартовой техники — ")+front.country(nation));
 }
 for(unsigned vehicle:{0u,104u,150u,220u,235u,251u}){economy.selected=vehicle;front.show(Frontend340::Research,{});front.top=4;front.researchVehicle=vehicle;front.cursor=0;front.tab=1;front.garage(hud,economy,VehicleCatalog320::get(vehicle));dump("02_Исследования",std::string(u8"Модули — ")+VehicleCatalog320::get(vehicle).name);}
 economy.selected=0;front.show(Frontend340::BattleSetup,{});front.top=3;front.randomBattle=false;front.teamSize=10;
 for(unsigned choice=0;choice<=MapData356::Count;++choice){front.mapChoice=choice;front.garage(hud,economy,VehicleCatalog320::get(0));dump("03_Выбор_и_загрузка",std::string(u8"Настройка 10×10 — ")+(choice?MapData356::get(choice-1).name:u8"Случайная карта"),"map_setup",choice?choice-1:0);}
 front.randomBattle=true;front.teamSize=3;front.garage(hud,economy,VehicleCatalog320::get(0));dump("03_Выбор_и_загрузка",u8"Настройка — случайный бой");
 front.randomBattle=false;front.teamSize=3;front.garage(hud,economy,VehicleCatalog320::get(0));dump("03_Выбор_и_загрузка",u8"Настройка — 3×3","map_setup",front.mapChoice?front.mapChoice-1:0);
 for(unsigned map=0;map<MapData356::Count;++map){BattlePlan350 plan;plan.prepare(0,10,false,356,map+1);Loading30 loading;loading.roster=&plan;loading.begin(false);loading.set(63,u8"ТЕКСТУРЫ МЕСТНОСТИ");loading.compose(hud,true);dump("03_Выбор_и_загрузка",std::string(u8"Загрузка 10×10 — ")+MapData356::get(map).name,"loading",map);
  if(map==0){plan.prepare(0,3,false,356,1);loading.compose(hud,true);dump("03_Выбор_и_загрузка",u8"Загрузка — 3×3","loading",map);loading.compose(hud,true,true);dump("03_Выбор_и_загрузка",u8"Ошибка загрузки","loading",map);}
 }
 Loading30 loading;loading.begin(true);loading.set(48,u8"ОСВЕЩЕНИЕ АНГАРА");loading.compose(hud,true);dump("03_Выбор_и_загрузка",u8"Загрузка ангара","loading_hangar");
 front.show(Frontend340::None,{});front.top=5;
 for(unsigned tab=0;tab<3;++tab){SettingsMenu311 settings;settings.show(Settings311{},{});settings.tab=tab;front.garage(hud,economy,VehicleCatalog320::get(0));settings.compose(hud);dump("04_Настройки",std::string(u8"Настройки — ")+(tab==0?u8"графика":tab==1?u8"звук":u8"управление"));
  settings.row=settings.rows();settings.error=true;front.garage(hud,economy,VehicleCatalog320::get(0));settings.compose(hud);dump("04_Настройки",std::string(u8"Ошибка применения — ")+(tab==0?u8"графика":tab==1?u8"звук":u8"управление"));
 }
 BattlePlan350 plan;plan.prepare(0,10,false,356,1);RsxScene scene;scene.vehicle=&plan.spec(0);scene.body.spec=scene.vehicle;scene.body.y=.08f;scene.yaw=.2f;
 RBatch barrel;barrel.kind=3;barrel.tankSpec=scene.vehicle;barrel.vertices={{0,1.4f,0,0,0},{0,1.4f,5,0,0}};scene.batches.push_back(barrel);RBatch world;world.kind=8;auto matrix=scene.matrix(world,16.f/9);
 Bots25 bots;bots.configure(plan);bots.playerHP=int(scene.vehicle->hp);bots.vehicle=scene.vehicle;
 for(unsigned i=0;i<19;++i){auto& b=bots.bots[i];b.spawned=true;b.ally=plan.roster[i+1].ally;b.nameIndex=plan.roster[i+1].name;b.body.spec=&plan.spec(i+1);b.hp=b.maxHP=int(b.body.spec->hp);b.body.x=float(int(i%5)-2)*65;b.body.z=-60-float(i/5)*60;b.spot.visibleFor=10;}
 // Keep the full roster, with three visible world labels spaced for review.
 bots.bots[0].body.x=-12;bots.bots[0].body.z=55;bots.bots[9].body.x=0;bots.bots[9].body.z=35;bots.bots[12].body.x=45;bots.bots[12].body.z=90;
 Session27 session;session.mode=Session27::Battle;session.elapsed=91;Round316 round;Ammo316 ammo;ammo.configure(*scene.vehicle);Combat24 gun;gun.reloadSeconds=scene.vehicle->reload;
 auto battle=[&](const std::string& title,bool chat=false){matrix=scene.matrix(world,16.f/9);BattleUi316::battle(hud,session,scene,bots,gun,round,matrix,ammo);if(chat){BotChat350 c;const char* lines[]={u8"Союзник: Прикрою, перезаряжайся!",u8"Противник: Попробуй меня пробить!",u8"Союзник: Обходим справа, вместе атакуем дальнюю цель за укрытием.",u8"Противник: Отхожу, у меня мало прочности."};for(unsigned i=0;i<4;++i){c.messages[i].age=0;c.messages[i].ally=i%2==0;std::snprintf(c.messages[i].text.data(),c.messages[i].text.size(),"%s",lines[i]);}c.compose(hud,BattleUi316::DamagePanelTop);}dump("05_Бой",title,"battle",MapSpace356::active);};
 battle(u8"Бой — полный HUD 10×10");session.grace=10;battle(u8"Бой — отсчёт 10 секунд");session.grace=1;battle(u8"Бой — отсчёт 1 секунда");session.grace=0;
 battle(u8"Чат — союзники и противники, короткие и длинные реплики",true);
 for(unsigned state=0;state<4;++state){bots.playerHP=state==0?int(scene.vehicle->hp):state==1?int(scene.vehicle->hp/2):state==2?100:0;battle(state==0?u8"Прочность — полная":state==1?u8"Прочность — половина":state==2?u8"Прочность — критическая":u8"Танк уничтожен");}
 bots.playerHP=int(scene.vehicle->hp);
 for(unsigned type=0;type<4;++type){bots.playerModules={};if(type==0)bots.playerModules.engine=4;if(type==1)bots.playerModules.gun=4;if(type==2)bots.playerModules.track=4;if(type==3)bots.playerModules.crew=4;battle(type==0?u8"Повреждён двигатель":type==1?u8"Повреждено орудие":type==2?u8"Повреждена гусеница":u8"Ранен экипаж");}
 bots.playerModules.track=bots.playerModules.engine=bots.playerModules.gun=bots.playerModules.crew=4;scene.turret=.7f;bots.playerHP=100;gun.reload=gun.reloadSeconds*.5f;battle(u8"Все повреждения, поворот башни, мало HP и перезарядка",true);scene.turret=0;bots.playerModules={};bots.playerHP=int(scene.vehicle->hp);
 for(unsigned phase=0;phase<3;++phase){gun.reload=phase==0?gun.reloadSeconds:phase==1?gun.reloadSeconds*.5f:0;battle(phase==0?u8"Перезарядка — начало":phase==1?u8"Перезарядка — половина":u8"Перезарядка — готов");}
 for(unsigned type=0;type<3;++type){ammo.selected=type;battle(type==0?u8"Боеприпасы — выбран ББ":type==1?u8"Боеприпасы — выбран БП":u8"Боеприпасы — выбран ОФ");}ammo.shells[1].kind=3;ammo.selected=1;battle(u8"Боеприпасы — кумулятивный");ammo.count={0,0,0};battle(u8"Боеприпасы закончились");ammo.configure(*scene.vehicle);
 bots.playerDetected=true;battle(u8"Танк обнаружен");bots.playerDetected=false;
 for(auto result:{Armor291::Penetration,Armor291::Blocked,Armor291::Ricochet}){bots.outgoing.timer=2;bots.outgoing.last={result,Armor291::Front,result==Armor291::Penetration?390:0,0};battle(result==Armor291::Penetration?u8"Попадание — пробитие и урон":result==Armor291::Blocked?u8"Попадание — броня не пробита":u8"Попадание — рикошет");}bots.outgoing.timer=0;bots.incoming.timer=2;bots.incoming.last.damage=250;battle(u8"Получен урон");bots.incoming.timer=0;
 scene.sniper=true;battle(u8"Прицельный режим");scene.sniper=false;
 for(unsigned map=0;map<MapData356::Count;++map){MapSpace356::active=map;battle(std::string(u8"Мини-карта в бою — ")+MapSpace356::current().name);}MapSpace356::active=0;
 for(unsigned i=0;i<3;++i){BattleUi316::pause(hud,false,i);dump("06_Пауза_и_результаты",std::string(u8"Пауза — ")+(i==0?u8"Продолжить":i==1?u8"Настройки":u8"В ангар"));}BattleUi316::pause(hud,true,2);dump("06_Пауза_и_результаты",u8"Пауза — ошибка сохранения");
 round.damage=2340;round.kills=3;round.shots=12;round.hits=9;round.penetrations=7;round.credits=11020;round.xp=768;round.settled=true;
 for(auto outcome:{Round316::Victory,Round316::Defeat,Round316::Draw}){round.outcome=outcome;BattleUi316::results(hud,round,economy.career);dump("06_Пауза_и_результаты",outcome==Round316::Victory?u8"Результаты — победа":outcome==Round316::Defeat?u8"Результаты — поражение":u8"Результаты — ничья");}
 round.settled=false;BattleUi316::results(hud,round,economy.career);dump("06_Пауза_и_результаты",u8"Результаты — ошибка сохранения");
 front.show(Frontend340::None,{});front.top=0;economy.selected=0;front.garage(hud,economy,VehicleCatalog320::get(0));hud.rect(24,84,142,28,Hud26::GarageDark);hud.text(32,88,"FPS 30.0",1);dump("01_Ангар_и_окна",u8"Ангар — счётчик FPS");
 BattleUi316::battle(hud,session,scene,bots,gun,round,matrix,ammo);hud.rect(800,4,142,28,Hud26::GarageDark);hud.text(808,8,"FPS 30.0",1);dump("05_Бой",u8"Бой — счётчик FPS","battle");
 round.settled=true;round.outcome=Round316::Victory;BattleUi316::results(hud,round,economy.career);BotChat350 chat;chat.messages[0].age=0;chat.messages[0].ally=true;std::snprintf(chat.messages[0].text.data(),chat.messages[0].text.size(),"%s",u8"Союзник: Отличный бой! Победа!");chat.compose(hud,BattleUi316::DamagePanelTop);dump("06_Пауза_и_результаты",u8"Результаты — последнее сообщение чата");
 bots.bots[0].hp=0;bots.bots[9].hp=0;bots.dead=1;battle(u8"Счёт и ромбики — живые и уничтоженные танки");
 std::cout<<"UI review native compositions: "<<serial<<"\n";
}
