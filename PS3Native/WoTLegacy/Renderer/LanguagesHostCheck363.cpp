#define WOT_LOCALE_CAPTURE363 1
#include "SettingsMenu311.hpp"
#include "Frontend340.hpp"
#include "BattleUi316.hpp"
#include "BotChat350.hpp"
#include "Loading30.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

int main(int argc,char** argv){
 assert(argc==2);auto tmp=std::filesystem::path(argv[1]);auto path=(tmp/"language363.dat").string();
 for(const auto& suffix:{"",".bak",".tmp",".bak.tmp"})std::filesystem::remove(path+suffix);
 Language363::savePath=path;LanguageSave363 record;assert(!record.load(path));Settings311 original;auto settingsBytes=original.encode();
 StickInput pad;LanguageMenu363 picker;pad.cross=true;picker.show(pad,true);picker.update(pad,false);assert(picker.open);pad.clear();picker.update(pad,false);pad.triangle=true;picker.update(pad,false);assert(picker.open);pad.clear();picker.update(pad,false);pad.down=true;picker.update(pad,false);assert(picker.selected==Language363::English);pad.clear();picker.update(pad,false);pad.cross=true;assert(picker.update(pad,false));assert(!picker.open&&Language363::current==Language363::English);
 LanguageSave363 first,backup;assert(LocalStore316::read(path,first)&&LocalStore316::read(path+".bak",backup)&&first.code==1&&backup.code==1);assert(first.encode().size()==12&&first.encode()[5]==1);Language363::current=Language363::Russian;assert(record.load(path)&&Language363::current==Language363::English);
 {std::ofstream f(path,std::ios::binary);f<<"corrupted";}assert(record.load(path)&&record.code==1);{std::ofstream f(path+".bak",std::ios::binary);f<<"corrupted";}assert(!record.load(path)&&Language363::current==Language363::Russian);
 Language363::savePath=(tmp/"missing_folder/language363.dat").string();pad.clear();picker.show(pad,true);pad.down=true;picker.update(pad,false);pad.clear();picker.update(pad,false);pad.cross=true;assert(!picker.update(pad,false)&&picker.open&&picker.error&&Language363::current==Language363::Russian);
 Language363::savePath=(tmp/"language_retry363.dat").string();pad.clear();picker.update(pad,false);pad.cross=true;assert(picker.update(pad,false)&&Language363::current==Language363::English);assert(original.encode()==settingsBytes);
 for(auto b:first.encode()){(void)b;}auto invalid=first.encode();invalid[5]=2;assert(!LanguageSave363::decode(invalid,record));
 std::cout<<"PASS languages363 save: mandatory first choice, held-button edges, exact twelve-byte record, reload, matching initial backup, corruption, retry, legacy settings unchanged\n";

 unsigned translated=0;for(const auto& e:LanguageData363::entries){assert(std::strcmp(Language363::tr(e.ru),e.en)==0);std::string input=std::string("pilot: ")+e.ru+" / 42",wanted=std::string("pilot: ")+e.en+" / 42";std::string actual=Language363::render(input.c_str());if(actual!=wanted)std::cerr<<"translation mismatch "<<e.ru<<" -> "<<actual<<" expected "<<wanted<<"\n";assert(actual==wanted&&!Language363::cyrillic(actual.c_str()));assert(std::abs(Hud26::textWidth(e.ru)-Hud26::textWidth(e.en))<.001f);++translated;}
 assert(std::string(Language363::render(u8"T23 [архив]"))=="T23 [archived]");assert(std::string(Language363::render(u8"Type 59 G [стандартный облик]"))=="Type 59 G [standard appearance]");
 char formatted[256];std::snprintf(formatted,sizeof formatted,Language363::tr(u8"Требуется: %s / %s; %u опыта"),u8"ИС-3",u8"122 мм Д-25Т",125);assert(!Language363::cyrillic(Language363::render(formatted)));
 Language363::current=Language363::Russian;assert(std::strcmp(Language363::render(u8"Настройки"),u8"Настройки")==0);Language363::current=Language363::English;
 std::cout<<"PASS languages363 catalog: "<<translated<<" exact and embedded translations, template arguments, technical names, localized widths and Russian round trip\n";

 Hud26 hud;unsigned screens=0,texts=0;std::set<std::string> exported;auto snapshots=tmp/"quads";std::filesystem::create_directories(snapshots);
 auto snapshot=[&](std::string label){for(char& c:label)if(c=='/'||c==' ')c='_';if(!exported.insert(label).second)return;std::ofstream f(snapshots/(label+".bin"),std::ios::binary);f.write(reinterpret_cast<const char*>(&hud.count),4);f.write(reinterpret_cast<const char*>(hud.v.data()),hud.count*4*sizeof(TankVertex));};
 Language363::current=Language363::Russian;LanguageMenu363 firstPanel;firstPanel.show(StickInput{},true);firstPanel.compose(hud);snapshot("first_run_ru_en");hud.count=0;Hud26::captured.clear();Language363::current=Language363::English;
 auto verify=[&](const char* label){if(hud.count>=Hud26::MaxQuads)std::cerr<<"UI overflow "<<label<<"\n";assert(hud.count<Hud26::MaxQuads);for(const auto& text:Hud26::captured){if(Language363::cyrillic(text.text.c_str()))std::cerr<<"untranslated UI "<<label<<": "<<text.text<<"\n";assert(!Language363::cyrillic(text.text.c_str()));++texts;}if(std::strcmp(label,"chat"))snapshot(label);for(unsigned i=0;i<hud.count*4;++i)assert(std::isfinite(hud.v[i].x)&&std::isfinite(hud.v[i].y));Hud26::captured.clear();hud.count=0;++screens;};
 Economy340 economy;Progress316 career;career.v[Progress316::Credits]=500000;career.v[Progress316::XP]=100000;VehicleChoice320 choice;assert(economy.load((tmp/"language_economy363.dat").string(),career,choice));Frontend340 frontend;
 for(auto window:{Frontend340::None,Frontend340::Fleet,Frontend340::Warehouse,Frontend340::Shop,Frontend340::Research,Frontend340::BattleSetup,Frontend340::ExitConfirm})for(unsigned nation=0;nation<=VehicleCatalog320::NationCount;++nation){frontend.window=window;frontend.nation=nation;frontend.cursor=0;for(unsigned tab=0;tab<2;++tab){frontend.tab=tab;frontend.garage(hud,economy,VehicleCatalog320::get(0),true);std::string label="window_"+std::to_string(unsigned(window))+"_tab_"+std::to_string(tab);verify(nation==0?label.c_str():"nation");}}
 frontend.window=Frontend340::Fleet;frontend.nation=0;frontend.tab=0;for(unsigned i=0;i<VehicleCatalog320::Count;++i){frontend.cursor=i;frontend.garage(hud,economy,VehicleCatalog320::get(0),true);verify("fleet_all_vehicles");}
 SettingsMenu311 settings;settings.show(original,StickInput{});for(unsigned tab=0;tab<4;++tab){settings.tab=tab;settings.error=true;settings.compose(hud);std::string label="settings_"+std::to_string(tab);verify(label.c_str());}
 Language363::savePath=(tmp/"language_settings363.dat").string();settings.tab=3;settings.row=0;settings.previous=StickInput{};pad.clear();pad.cross=true;settings.update(pad,false,original,(tmp/"settings363.dat").string());assert(settings.languages.open);settings.compose(hud);verify("settings language picker");pad.clear();settings.update(pad,false,original,"");pad.left=true;settings.update(pad,false,original,"");pad.clear();settings.update(pad,false,original,"");pad.cross=true;settings.update(pad,false,original,"");assert(!settings.languages.open&&Language363::current==Language363::Russian);Language363::current=Language363::English;
 BattlePlan350 plan;plan.prepare(13,10,false,3630,5);Loading30 loading;loading.roster=&plan;for(bool garage:{true,false}){loading.begin(garage);loading.set(63,u8"МОДЕЛИ И ТЕКСТУРЫ");loading.compose(hud,false);verify("loading");loading.compose(hud,false,true);verify("loading error");}
 RsxScene scene;scene.vehicle=&VehicleCatalog320::get(0);scene.body.spec=scene.vehicle;Bots25 bots;bots.vehicle=scene.vehicle;bots.playerHP=1000;for(unsigned i=0;i<Bots25::Count;++i){auto& bot=bots.bots[i];bot.spawned=true;bot.ally=i<9;bot.hp=bot.maxHP=1000;bot.body.spec=&plan.spec(i+1);bot.nameIndex=plan.roster[i+1].name;bot.body.z=50+float(i);bot.spot.visibleFor=10;}
 Session27 session;session.mode=Session27::Battle;Combat24 gun;Ammo316 ammo;Round316 round;RBatch world;world.kind=8;for(bool dead:{false,true}){bots.playerHP=dead?0:1000;BattleUi316::battle(hud,session,scene,bots,gun,round,scene.matrix(world,16.f/9),ammo);verify(dead?"spectator":"battle");}BattleUi316::pause(hud,true,0);verify("pause");for(auto outcome:{Round316::Victory,Round316::Defeat,Round316::Draw}){round.outcome=outcome;for(bool saved:{false,true}){round.settled=saved;BattleUi316::results(hud,round,career,0);verify("results/save error");}}
 for(unsigned i=0;i<BotChatData350::Count;++i){std::string message=std::string("Pilot: ")+BotChatData350::get(i).text;BotChat350::wrapped(&hud,16,300,message.c_str(),400,4);verify("chat");}
 std::ofstream metrics(tmp/"languages363_metrics.json");metrics<<"{\"translations\":"<<translated<<",\"english_screens\":"<<screens<<",\"rendered_text_runs\":"<<texts<<",\"remaining_cyrillic_runs\":0}";
 std::cout<<"PASS languages363 English UI: "<<screens<<" composed screens/states, "<<texts<<" text runs, all menus/nations/research/settings/loading/errors/battle/spectator/results/200 chat lines, no Cyrillic\n";
 Language363::current=Language363::Russian;
}
