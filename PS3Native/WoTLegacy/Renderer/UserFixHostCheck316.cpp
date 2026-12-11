#include "BattleUi316.hpp"
#include "Hangar27.hpp"
#include "SettingsMenu311.hpp"
#include "Loading30.hpp"
#include "AudioMixer282.hpp"
#include "Tree224.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
static void checkLayout(const Hud26& h){assert(h.count&&h.count<Hud26::MaxQuads);for(unsigned i=0;i<h.count*4;++i){auto v=h.v[i];assert(std::isfinite(v.x)&&std::isfinite(v.y)&&v.x>=-1.001f&&v.x<=1.001f&&v.y>=-1.001f&&v.y<=1.001f&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);}}
static void preview(const std::string& path,const Hud26& h){checkLayout(h);std::ofstream f(path,std::ios::binary);uint32_t n=h.count;f.write((char*)&n,4);f.write((char*)h.v.data(),n*4*sizeof(TankVertex));assert(f);}
static int noReplace(const char* from,const char* to){struct stat st{};if(!stat(to,&st)){errno=EEXIST;return -1;}return std::rename(from,to);}
static int ioError(const char*,const char*){errno=EIO;return -1;}
int main(int argc,char** argv){assert(argc==2);const std::filesystem::path tmp=argv[1],root=tmp.parent_path().parent_path();
 const auto folder=tmp/"provided_save";std::filesystem::create_directories(folder);
 const auto path=(folder/"progress316.dat").string();bool provided=true;for(auto name:{"progress316.dat","progress316.dat.bak","settings311.dat","settings311.dat.bak"})provided&=std::filesystem::is_regular_file(root/"test"/name);
 if(provided){for(auto name:{"progress316.dat","progress316.dat.bak","settings311.dat","settings311.dat.bak"})std::filesystem::copy_file(root/"test"/name,folder/name,std::filesystem::copy_options::overwrite_existing);}
 else {Progress316 initial;uint32_t serial=0;assert(initial.reserve(path,serial)&&serial==1);assert(Settings311{}.save((folder/"settings311.dat").string()));}
 Progress316 progress;assert(progress.load(path)==Settings311::Primary&&progress.v[Progress316::NextBattle]==2);
 Round316 result;result.id=1;result.damage=1500;result.kills=3;result.shots=7;result.hits=result.penetrations=6;result.finish(Round316::Victory);assert(progress.settle(path,result)&&progress.v[Progress316::Credits]==8500&&progress.v[Progress316::XP]==700);assert(progress.settle(path,result)&&progress.v[Progress316::Credits]==8500);uint32_t id=0;assert(progress.reserve(path,id)&&id==2);Progress316 after;assert(after.load(path)==Settings311::Primary&&after.v[Progress316::Credits]==8500);
 Settings311 settings;const auto settingsPath=(folder/"settings311.dat").string();assert(settings.load(settingsPath)==Settings311::Primary);for(int i=0;i<6;++i){settings.music=15*i;assert(settings.save(settingsPath));Settings311 reloaded;assert(reloaded.load(settingsPath)==Settings311::Primary&&reloaded.music==settings.music);}
 auto from=(folder/"replace.tmp").string(),to=(folder/"replace.dat").string();assert(Settings311::writeFile(from,settings)&&Settings311::writeFile(to,Settings311{}));assert(!SaveIO316::replace(from,to,ioError)&&Settings311::readFile(to,settings));assert(SaveIO316::replace(from,to,noReplace));
 assert(SaveIO316::directory((folder/"Save").string())&&SaveIO316::directory((folder/"Save").string()));assert(!SaveIO316::directory(to));
 std::cout<<(provided?"PASS supplied save fixtures: ":"PASS synthetic save fixtures (original test saves absent): ")<<"settlement8500/700, repeated writes/reserve/reload; EEXIST replacement and non-EEXIST preservation\n";

 Session27 menu;auto key=[&](StickInput p){menu.update(StickInput{},false);return menu.update(p,false);};StickInput p;p.left=true;key(p);assert(menu.selection==0);p={};p.right=true;key(p);assert(menu.selection==1);p={};p.cross=true;assert(key(p)==Session27::ShowSettings);p={};p.right=true;key(p);assert(menu.selection==2);key(p);assert(menu.selection==2);p={};p.left=true;key(p);assert(menu.selection==1);p={};p.cross=true;assert(key(p)==Session27::ShowSettings);
 Hangar27 hangar;unsigned quadrants=0;for(int i=0;i<1500;++i){hangar.orbit(1,1.f/60);unsigned q=(std::sin(hangar.angle)>0?1:0)+(std::cos(hangar.angle)>0?2:0);quadrants|=1u<<q;auto m=hangar.camera(16.f/9);for(float v:m.m)assert(std::isfinite(v));}assert(quadrants==15);
 std::cout<<"PASS spatial menu order/no wrap skipping and uninterrupted full-circle garage camera\n";

 Ammo316 ammo;assert(ammo.load((tmp/"ammo316.hbs").string()));assert(ammo.initial[0]==54&&ammo.initial[1]==0&&ammo.initial[2]==14);p={};p.up=true;assert(!ammo.update(p,false)&&ammo.selected==0);ammo.consumeInput({});p={};p.right=true;assert(ammo.update(p,false)&&ammo.selected==2);assert(!ammo.update(p,false));ammo.beforeShot();ammo.shot();assert(ammo.count[2]==13&&ammo.projectile().damage==280);ammo.consumeInput({});p={};p.left=true;assert(ammo.update(p,false)&&ammo.projectile().damage==280);ammo.beforeShot();assert(ammo.projectile().damage==160);ammo.count[0]=0;assert(!ammo.available());ammo.count[1]=1;ammo.consumeInput({});p={};p.up=true;assert(ammo.update(p,false));ammo.beforeShot();assert(ammo.projectile().penetration==161);ammo.shot();assert(!ammo.available());
 TankPhysics23 tank;auto ap=Armor291::resolve({0,1,2.99f},{138.56f,0,-80},tank,160,false,120),premium=Armor291::resolve({0,1,2.99f},{138.56f,0,-80},tank,160,false,161),he=Armor291::resolve({0,2.79f,0},{0,-160,0},tank,280,false,43,true);assert(ap.damage==0&&premium.damage==160&&he.damage==280);
 std::cout<<"PASS D-pad shell selection/hold/empty/blocked slots, counts and in-flight type; source damage/penetration\n";

 const auto usr=root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR";const std::string virtualDir=usr.generic_string()+"/Runtime";RsxScene real;assert(real.load(virtualDir)&&real.enablePhysics(virtualDir));Trees224 trees;assert(trees.load(virtualDir+"/trees224.htr",real.batches));AudioMixer28 sound;assert(sound.load(virtualDir));assert(real.controls.load(virtualDir+"/controls312.hbc"));assert(ammo.load(virtualDir+"/ammo316.hbs"));
 for(const auto& dir:std::filesystem::directory_iterator(usr)){if(!dir.is_directory()||dir.path().filename()=="Save"||dir.path().filename()=="Log")continue;for(const auto& file:std::filesystem::directory_iterator(dir.path()))if(file.is_regular_file())assert(assetFile316(virtualDir+"/"+file.path().filename().string())==file.path().generic_string());}
 std::cout<<"PASS organized Model/Texture/Sound/Map/Data/Shader paths: actual scene, trees, audio, controls and shell descriptors\n";

 Hud26 h;h.nineSlice(UiAtlas316::ButtonSkin,100,100,400,50);assert(h.count==9);assert(std::abs((h.v[1].x-h.v[0].x)*640-9)<.001&&std::abs((h.v[0].y-h.v[3].y)*360-4)<.001);assert(Hud26::textWidth("WWW")>Hud26::textWidth("iii")*2&&Hud26::textWidth(u8"Ёж")>0);
 Bots25 bots;bots.assignNames(0x316u);bots.training=true;for(unsigned i=0;i<3;++i){bots.bots[i].spawned=true;bots.bots[i].hp=500;bots.bots[i].body.z=60+8*i;bots.bots[i].body.x=20+12*i;bots.bots[i].spot.visibleFor=3;}Combat24 gun;Session27 session;session.mode=Session27::Battle;RBatch world;world.kind=8;auto matrix=real.matrix(world,16.f/9);Ammo316 fresh;
 BattleUi316::battle(h,session,real,bots,gun,result,matrix,fresh);preview((tmp/"preview_battle.bin").string(),h);fresh.count[0]=0;BattleUi316::battle(h,session,real,bots,gun,result,matrix,fresh);preview((tmp/"preview_ammo_empty.bin").string(),h);
 BattleUi316::garage(h,progress,false,1);preview((tmp/"preview_garage.bin").string(),h);SettingsMenu311 options;options.show(settings,{});options.tab=1;options.compose(h);preview((tmp/"preview_settings.bin").string(),h);BattleUi316::results(h,result,progress);preview((tmp/"preview_results.bin").string(),h);BattleUi316::pause(h,false);preview((tmp/"preview_pause.bin").string(),h);Loading30 loading;loading.begin(false);loading.set(53,u8"Загрузка объектов");loading.compose(h,false);preview((tmp/"preview_loading.bin").string(),h);
 std::cout<<"PASS exact 9-slice corner sizes, original proportional fonts, clean authored damage layers and all-scene previews\n";
}
