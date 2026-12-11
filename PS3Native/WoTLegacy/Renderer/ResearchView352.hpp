#pragma once
#include "Economy340.hpp"
#include "ResearchLayout352.hpp"
#include "ResearchIcons352.hpp"
#include <vector>

// Native adaptation of the original nation layout and module unlock graph.
struct ResearchView352 {
 struct Node {unsigned id;float x,y,w,h;};
 static constexpr float Left=92,Right=1262,Top=124,Bottom=654;
 static std::vector<Node> nodes(bool modules,unsigned vehicle){
  std::vector<Node> out;
  if(!modules){unsigned count=0;auto* a=ResearchLayout352::nodes(count,VehicleCatalog320::nation(vehicle));for(unsigned i=0;i<count;++i)out.push_back({a[i].id,a[i].x,a[i].y,a[i].col==1?176.f:128.f,a[i].col==1?119.f:36.f});return out;}
  out.push_back({vehicle,16,240,176,119});
  std::vector<unsigned> ids;for(unsigned n=VehicleCatalog320::Count;n<ResearchData340::Count;++n)if(ResearchData340::fits(n,vehicle))ids.push_back(n);
  unsigned ec=0;auto* edges=ResearchData340::edges(ec);std::vector<unsigned> depth(ResearchData340::Count,0);
  // Each kind occupies an authored-style horizontal lane; enforce DAG order
  // after separating multiple modules in the same lane/column.
  static const unsigned lane[]={0,3,1,0,2,4};
  for(unsigned pass=0;pass<ids.size()*2;++pass){bool changed=false;
   for(unsigned i=0;i<ec;++i){auto e=edges[i];if(e.vehicle!=vehicle||e.to<VehicleCatalog320::Count)continue;if(depth[e.to]<=depth[e.from]){depth[e.to]=depth[e.from]+1;changed=true;}}
   for(unsigned i=0;i<ids.size();++i)for(unsigned j=0;j<i;++j)if(ResearchData340::node(ids[i]).kind==ResearchData340::node(ids[j]).kind&&depth[ids[i]]==depth[ids[j]]){++depth[ids[i]];changed=true;}
   if(!changed)break;
  }
  for(unsigned n:ids){unsigned kind=ResearchData340::node(n).kind;out.push_back({n,232+depth[n]*144.f,82+lane[kind]*94.f,61,61});}
  float end=400;for(const auto& n:out)end=std::max(end,n.x+180);
  unsigned row=0;for(unsigned i=0;i<ec;++i)if(edges[i].vehicle==vehicle&&edges[i].to<VehicleCatalog320::Count){unsigned n=edges[i].to;bool exists=false;for(const auto& p:out)exists|=p.id==n;if(!exists)out.push_back({n,end,100+row++*72.f,128,36});}
  return out;
 }
 static unsigned index(const std::vector<Node>& a,unsigned id){for(unsigned i=0;i<a.size();++i)if(a[i].id==id)return i;return 0;}
 static unsigned move(const std::vector<Node>& a,unsigned current,int dx,int dy){
  current=std::min(current,unsigned(a.size()-1));const auto& p=a[current];float best=1e20f;unsigned next=current;
  for(unsigned i=0;i<a.size();++i){if(i==current)continue;float x=a[i].x-p.x,y=a[i].y-p.y;if((dx&&x*dx<=0)||(dy&&y*dy<=0))continue;
   float primary=dx?std::abs(x):std::abs(y),cross=dx?std::abs(y):std::abs(x);float score=primary+cross*(dx?2.f:5.f);if(score<best){best=score;next=i;}}
  return next;
 }
 static float pan(const std::vector<Node>& a,unsigned selected){float end=0;for(auto n:a)end=std::max(end,n.x+n.w);auto n=a[std::min(selected,unsigned(a.size()-1))];return std::clamp(n.x+n.w*.5f-(Right-Left)*.5f,0.f,std::max(0.f,end-(Right-Left)+12));}
 static const char* action(const Economy340& e,unsigned n){if(!e.known(n)&&!(n<VehicleCatalog320::Count&&ResearchData340::node(n).gold))return u8"Исследовать";if(!e.quantity[n])return u8"Купить";return n<VehicleCatalog320::Count?u8"В ангар":u8"Установить";}
 static void line(Hud26& h,float x,float y,float tx,float ty,Hud26::Color color){
  // Liang-Barsky: clipping before emitting rotated quads avoids viewport leaks.
  float dx=tx-x,dy=ty-y,t0=0,t1=1;auto edge=[&](float p,float q){if(std::abs(p)<.00001f)return q>=0;float t=q/p;if(p<0){if(t>t1)return false;t0=std::max(t0,t);}else {if(t<t0)return false;t1=std::min(t1,t);}return true;};
  if(!edge(-dx,x-Left-1)||!edge(dx,Right-1-x)||!edge(-dy,y-Top-1)||!edge(dy,Bottom-1-y))return;
  tx=x+dx*t1;ty=y+dy*t1;x+=dx*t0;y+=dy*t0;float len=std::hypot(tx-x,ty-y);if(len<.1f)return;
  unsigned first=h.count;h.rect(x,y,1,1,color);if(h.count==first)return;float nx=-(ty-y)/len*.65f,ny=(tx-x)/len*.65f;float xs[]={x+nx,tx+nx,tx-nx,x-nx},ys[]={y+ny,ty+ny,ty-ny,y-ny};for(unsigned k=0;k<4;++k){h.v[first*4+k].x=xs[k]/640-1;h.v[first*4+k].y=1-ys[k]/360;}
 }
 static UiAtlas316::Id skin(const Economy340& e,unsigned n,bool module,unsigned owner){using U=UiAtlas316;if(e.quantity[n])return module?U::ModuleOwned:U::TreeOwned;if(e.known(n)||(n<VehicleCatalog320::Count&&ResearchData340::node(n).gold))return module?U::ModuleBuy:U::TreeBuy;if(e.route(n,owner))return module?U::ModuleResearch:U::TreeResearch;return module?U::ModuleLocked:U::TreeLocked;}
 static void card(Hud26& h,const Economy340& e,Node n,float scroll,bool selected,unsigned owner){using U=UiAtlas316;
  float x=Left+n.x-scroll,y=66+n.y;bool module=n.id>=VehicleCatalog320::Count,root=n.w==176;
  if(x+n.w<Left||x>Right)return;unsigned first=h.count;
  if(root){h.sprite(U::ResearchRoot,x,y,176,119);auto icon=ResearchIcons352::get(n.id,true);auto c=U::cell(icon);h.sprite(icon,x+(176-c.w)*.5f,y+12,c.w,c.h);}
  else if(module){h.sprite(skin(e,n.id,true,owner),x,y,61,61);static const U::Id icons[]={U::ModuleGun,U::ModuleChassis,U::ModuleTurret,U::ModuleGun,U::ModuleEngine,U::ModuleRadio};h.sprite(icons[ResearchData340::node(n.id).kind],x+1,y+1,59,59);}
  else {h.sprite(skin(e,n.id,false,owner),x,y,128,36);auto icon=ResearchIcons352::get(n.id);auto c=U::cell(icon);h.sprite(icon,x+2+(124-c.w)*.5f,y+1+(31-c.h)*.5f,c.w,c.h);}
  const char* name=ResearchData340::node(n.id).name;
  if(module){h.centeredText(x+30,y+61,name,std::min(.76f,134.f/std::max(1.f,Hud26::textWidth(name))),e.known(n.id)?1:3);}
  else {if(root)h.centeredText(x+88,y+95,name,.92f,1);else {h.rightText(x+123,y+1,VehicleCatalog320::get(n.id).tierName(),.65f,1);h.rightText(x+122,y+18,name,std::min(.78f,105.f/std::max(1.f,Hud26::textWidth(name))),e.known(n.id)?1:3);}}
  if(module&&owner<VehicleCatalog320::Count&&e.owns(owner)){for(unsigned s=0;s<5;++s)if(e.equipped[owner][s]==n.id){h.centeredText(x+30,y-14,u8"Установлен",.65f,4);break;}}
  if(selected)h.focus(x,y,n.w,n.h);
  h.clip(first,Left,Top,Right,Bottom);
 }
 static void compose(Hud26& h,const Economy340& e,bool modules,unsigned vehicle,unsigned cursor,Economy340::Result status,float statusTime){using U=UiAtlas316;
  auto a=nodes(modules,vehicle);unsigned focus=modules?std::min(cursor,unsigned(a.size()-1)):index(a,cursor),id=a[focus].id;float scroll=pan(a,focus);
  h.rect(0,77,1280,643,Hud26::GarageDark);h.nineSlice(U::ResultsBack,0,77,1280,49);
  char s[220];std::snprintf(s,sizeof s,Language363::tr(u8"ИССЛЕДОВАНИЯ: %s"),VehicleCatalog320::nationName(VehicleCatalog320::nation(vehicle)));
  h.titleText(100,89,modules?VehicleCatalog320::get(vehicle).name:VehicleCatalog320::nation(vehicle)==6?u8"КИТАЙ: ПРЕМИАЛЬНАЯ ТЕХНИКА":s,1.1f);
  std::snprintf(s,sizeof s,Language363::tr(u8"Кредиты: %u    Свободный опыт: %u"),e.career.v[Progress316::Credits],e.career.v[Progress316::XP]);h.rightText(1250,94,s,.84f);
  static const U::Id flags[]={U::NationUssr,U::NationGermany,U::NationUsa,U::NationFrance,U::NationUk,U::NationChina};
  for(unsigned n=1;n<=VehicleCatalog320::NationCount;++n){float y=147+(n-1)*72.f;h.sprite(flags[n-1],18,y,56,34);h.centeredText(43,y+37,VehicleCatalog320::nationName(n),.72f);}
  h.focus(15,144+(VehicleCatalog320::nation(vehicle)-1)*72.f,62,40);h.rect(82,126,1,527,Hud26::GarageBorder);
  if(!modules&&VehicleCatalog320::nation(vehicle)==6)h.localText(470,145,u8"Покупка за кредиты без исследования",.9f);
  if(!modules){unsigned count=0;auto* seg=ResearchLayout352::segments(count,VehicleCatalog320::nation(vehicle));for(unsigned i=0;i<count;++i){auto p=seg[i];line(h,Left+p.x-scroll,66+p.y,Left+p.tx-scroll,66+p.ty,p.from==id||p.to==id?Hud26::BrightGold:Hud26::Muted);}

  }else {unsigned count=0;auto* edges=ResearchData340::edges(count);
   for(unsigned i=1;i<a.size();++i){bool linked=false;for(unsigned k=0;k<count;++k){auto edge=edges[k];if(edge.vehicle!=vehicle||edge.to!=a[i].id)continue;unsigned j=index(a,edge.from);if(a[j].id!=edge.from)continue;linked=true;float x=Left+a[j].x+a[j].w-scroll,y=66+a[j].y+a[j].h*.5f,tx=Left+a[i].x-scroll,ty=66+a[i].y+a[i].h*.5f,mid=(x+tx)*.5f;auto c=edge.from==id||edge.to==id?Hud26::BrightGold:Hud26::Muted;line(h,x,y,mid,y,c);line(h,mid,y,mid,ty,c);line(h,mid,ty,tx,ty,c);}
    if(!linked&&a[i].id>=VehicleCatalog320::Count){float x=Left+a[0].x+a[0].w-scroll,y=66+a[0].y+59,tx=Left+a[i].x-scroll,ty=66+a[i].y+30;line(h,x,y,x+20,y,Hud26::Muted);line(h,x+20,y,x+20,ty,Hud26::Muted);line(h,x+20,ty,tx,ty,Hud26::Muted);}}
  }
  for(unsigned i=0;i<a.size();++i)card(h,e,a[i],scroll,i==focus,modules?vehicle:VehicleCatalog320::Count);
  h.nineSlice(U::ResultsBack,0,654,1280,66);
  unsigned owner=modules?vehicle:VehicleCatalog320::Count;auto* req=e.requirement(id,owner);
  if(statusTime>0)h.brightText(100,657,Economy340::message(status),.86f);
  else {std::snprintf(s,sizeof s,Language363::tr(u8"%s  |  %s  |  %u кредитов"),ResearchData340::node(id).name,e.known(id)?u8"Исследовано":ResearchData340::node(id).gold?u8"Исследование не требуется":u8"Не исследовано",Economy340::price(id));h.brightText(100,657,s,.86f);}
  if(!e.known(id)&&req){std::snprintf(s,sizeof s,Language363::tr(u8"Требуется %s: %u опыта (%u + %u свободного)"),ResearchData340::node(req->from).name,Economy340::researchCost(*req),e.vehicleXP[req->vehicle],e.career.v[Progress316::XP]);h.rightText(1250,678,s,.73f);}
  h.hint(U::PS3Dpad,18,692,u8"Выбрать",.8f);h.hint(U::PS3Cross,185,692,modules?action(e,id):u8"Модули танка",.8f);h.hint(U::PS3Triangle,430,692,modules?u8"Дерево страны":u8"В ангар",.8f);
  if(modules&&id<VehicleCatalog320::Count&&id!=vehicle)h.hint(U::PS3Square,670,692,u8"Модули этого танка",.8f);
  else if(!modules){h.hint(U::PS3Square,670,692,action(e,id),.8f);h.hint(U::PS3L1,940,692,u8"L1/R1: страна",.8f);}
 }
};
