#include "Frontend340.hpp"
#include "SettingsMenu311.hpp"
#include "BattleUi316.hpp"
#include "Minimap356.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

static unsigned icons(const Hud26& h,UiAtlas316::Id id){auto c=UiAtlas316::cell(id);unsigned n=0;for(unsigned i=0;i<h.count;++i){float u=0,v=0;for(unsigned k=0;k<4;++k){u+=h.v[i*4+k].u*2048/4;v+=h.v[i*4+k].v*1024/4;}if(u>=c.x&&u<c.x+c.pw&&v>=c.y&&v<c.y+c.ph)++n;}return n;}
int main(int argc,char** argv){assert(argc==2);auto root=std::filesystem::path(argv[1]);Hud26 h;Frontend340 f;
 for(auto window:{Frontend340::Fleet,Frontend340::Shop,Frontend340::Warehouse,Frontend340::BattleSetup,Frontend340::ExitConfirm}){f.window=window;h.count=0;f.hints(h);for(unsigned i=0;i<h.count*4;++i){float x=(h.v[i].x+1)*640,y=(1-h.v[i].y)*360;assert(x>=102&&x<=1178&&y>=508-.01f&&y<=534.01f);}assert(icons(h,UiAtlas316::PS3Triangle)==unsigned(window!=Frontend340::ExitConfirm));}
 SettingsMenu311 settings;settings.show(Settings311{},{});for(unsigned tab=0;tab<3;++tab){h.count=0;settings.tab=tab;settings.compose(h);assert(icons(h,UiAtlas316::PS3L1)==1&&icons(h,UiAtlas316::PS3R1)==1);assert(!icons(h,UiAtlas316::PS3Dpad)&&!icons(h,UiAtlas316::PS3Cross)&&!icons(h,UiAtlas316::PS3Triangle));}
 for(unsigned selection=0;selection<3;++selection){BattleUi316::pause(h,false,selection);assert(icons(h,UiAtlas316::PS3Dpad)==1&&icons(h,UiAtlas316::PS3Cross)==1);assert(!icons(h,UiAtlas316::PS3Triangle)&&!icons(h,UiAtlas316::PS3Square));}
 Bots25 bots;bots.playerHP=100;bots.bots[0].spawned=true;bots.bots[0].ally=true;bots.bots[0].hp=0;bots.bots[1].spawned=true;bots.bots[1].hp=100;bots.bots[2].spawned=true;bots.bots[2].hp=0;h.count=0;BattleUi316::teamMarkers(h,bots);assert(h.count==10);for(unsigned i=0;i<h.count*4;++i){float x=(h.v[i].x+1)*640,y=(1-h.v[i].y)*360;assert(x>480&&x<800&&y>8&&y<20);}
 auto assets=root/"PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Texture";std::vector<uint32_t> atlas(2048*1024,0x12345678);
 for(unsigned i=0;i<6;++i){std::ifstream file(assets/("map357_"+std::to_string(i)+"_a001.hbtx"),std::ios::binary);assert(file);std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};assert(!Minimap356::patch(bytes,atlas.data(),2048,1024));assert(Minimap356::patch(bytes,atlas.data(),2048,1024,160));assert(atlas[256]==0x12345678&&atlas[160*2048]==0x12345678&&atlas.back()==0x12345678);}
 std::ifstream mini(assets/"minimap356_a001.hbtx",std::ios::binary);std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(mini),std::istreambuf_iterator<char>()};assert(Minimap356::patch(bytes,atlas.data(),2048,1024));auto before=atlas;bytes.pop_back();assert(!Minimap356::patch(bytes,atlas.data(),2048,1024)&&atlas==before);
 std::cout<<"PASS uifix357: footer rows, exit/pause/settings hints, live/dead diamonds, six original previews, isolated atlas patch, minimap restoration and corrupt-image rejection\n";
}
