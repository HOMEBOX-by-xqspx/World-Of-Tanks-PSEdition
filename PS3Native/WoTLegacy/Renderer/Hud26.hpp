#pragma once
#include "Bots25.hpp"
#include "Language363.hpp"
#include <array>
#include <cstdio>
#include <cmath>
#ifndef WOT_BLOCK316
#define WOT_BLOCK316 0
#endif
#if WOT_BLOCK316
#include "UiAtlas316.hpp"
#include "UiFont316.hpp"
#endif
// One textured batch, reference canvas 1280x720, no new shader.
struct Hud26 {
#ifdef WOT_LOCALE_CAPTURE363
 struct CapturedText {float x,y,scale;std::string text;};
 inline static std::vector<CapturedText> captured;
#endif
 static constexpr unsigned MaxQuads=(WOT_FRONTEND340||WOT_TEAMS350)?3072:WOT_BLOCK316?768:512;
 std::array<TankVertex,MaxQuads*4> v{};unsigned count=0;
 enum Color {Panel,Border,Green,Red,Yellow,White,Track,GarageDark,GaragePanel,GarageBorder,BattleRed,BattleHighlight,Gold,Muted,Olive,Ivory,BrightGreen,BrightRed,BrightGold};
 void quad(float x,float y,float w,float h,float u0,float v0,float u1,float v1,bool atlas=true){
  if(count==MaxQuads||w<=0||h<=0)return;
  if(WOT_BLOCK316&&atlas){u0*=.25f;u1*=.25f;v0*=.5f;v1*=.5f;}
  float l=x/640.f-1,r=(x+w)/640.f-1,t=1-y/360.f,b=1-(y+h)/360.f;
  auto* p=&v[count++*4];p[0]={l,t,0,u0,v0};p[1]={r,t,0,u1,v0};p[2]={r,b,0,u1,v1};p[3]={l,b,0,u0,v1};
 }
#if WOT_BLOCK316
 // Clip axis-aligned UI quads, including their UVs, to a scrolling viewport.
 void clip(unsigned first,float l,float t,float r,float b){unsigned out=first;for(unsigned i=first;i<count;++i){auto* p=&v[i*4];float x=(p[0].x+1)*640,y=(1-p[0].y)*360,w=(p[1].x-p[0].x)*640,h=(p[0].y-p[3].y)*360;
 float x0=std::max(x,l),y0=std::max(y,t),x1=std::min(x+w,r),y1=std::min(y+h,b);if(x1<=x0||y1<=y0||w<=0||h<=0)continue;
 float u=p[0].u,vv=p[0].v,du=p[1].u-u,dv=p[3].v-vv;TankVertex q[4];for(unsigned k=0;k<4;++k)q[k]=p[k];
 for(unsigned k=0;k<4;++k){float xx=(k==1||k==2)?x1:x0,yy=k>=2?y1:y0;q[k].x=xx/640-1;q[k].y=1-yy/360;q[k].u=u+du*(xx-x)/w;q[k].v=vv+dv*(yy-y)/h;}for(unsigned k=0;k<4;++k)v[out*4+k]=q[k];++out;}count=out;}
 void spritePart(UiAtlas316::Id id,float x,float y,float w,float h,float sx,float sy,float sw,float sh,bool flip=false){
  auto c=UiAtlas316::cell(id);if(sw<=0||sh<=0)return;
  float l=std::max(sx,c.ox),t=std::max(sy,c.oy),r=std::min(sx+sw,c.ox+c.pw),b=std::min(sy+sh,c.oy+c.ph);if(r<=l||b<=t)return;
  float a=c.x+l-c.ox,z=c.x+r-c.ox;
  unsigned first=count;quad(x+(flip?sx+sw-r:l-sx)*w/sw,y+(t-sy)*h/sh,(r-l)*w/sw,(b-t)*h/sh,(flip?z:a)/512,(c.y+t-c.oy)/512,(flip?a:z)/512,(c.y+b-c.oy)/512);if(count>first&&c.effect)for(unsigned k=0;k<4;++k)v[first*4+k].z=c.effect;
 }
 void sprite(UiAtlas316::Id id,float x,float y,float w,float h,bool flip=false){auto c=UiAtlas316::cell(id);spritePart(id,x,y,w,h,0,0,c.w,c.h,flip);}
 void nineSlice(UiAtlas316::Id id,float x,float y,float w,float h){
  auto c=UiAtlas316::cell(id);float kx=c.l+c.r>w?w/std::max(1.f,c.l+c.r):1.f,ky=c.t+c.b>h?h/std::max(1.f,c.t+c.b):1.f;
  const float px[]={0,c.l*kx,w-c.r*kx,w},py[]={0,c.t*ky,h-c.b*ky,h},u[]={0,c.l,c.w-c.r,c.w},v0[]={0,c.t,c.h-c.b,c.h};
  for(int j=0;j<3;++j)for(int i=0;i<3;++i)if(px[i+1]>px[i]&&py[j+1]>py[j]&&u[i+1]>u[i]&&v0[j+1]>v0[j])spritePart(id,x+px[i],y+py[j],px[i+1]-px[i],py[j+1]-py[j],u[i],v0[j],u[i+1]-u[i],v0[j+1]-v0[j]);
 }
 // Explicit focus outline, independent of the original bitmap hover contrast.
 void focus(float x,float y,float w,float h){rect(x-3,y-3,w+6,2,Gold);rect(x-3,y+h+1,w+6,2,Gold);rect(x-3,y-1,2,h+2,Gold);rect(x+w+1,y-1,2,h+2,Gold);}
 void hint(UiAtlas316::Id id,float x,float y,const char* label,float scale=.85f){sprite(id,x,y,26,26);localText(x+29,y+4,label,scale);}
 struct Hint {UiAtlas316::Id id;const char* text;};
 void hintRow(float center,float y,const Hint* items,unsigned n,float scale=.8f,float gap=28){float width=0;for(unsigned i=0;i<n;++i)width+=29+textWidth(items[i].text,scale)+(i?gap:0);float x=center-width*.5f;for(unsigned i=0;i<n;++i){hint(items[i].id,x,y,items[i].text,scale);x+=29+textWidth(items[i].text,scale)+gap;}}
 void rightHint(UiAtlas316::Id id,float right,float y,const char* label,float scale=.78f){rightText(right-10,y+4,label,scale,0);sprite(id,right,y,26,26);}
 void diamond(float cx,float cy,float radius,Color color,bool filled){
  if(filled){unsigned first=count;rect(cx-radius,cy-radius,radius*2,radius*2,color);if(count>first){const float x[]={cx,cx+radius,cx,cx-radius},y[]={cy-radius,cy,cy+radius,cy};for(unsigned k=0;k<4;++k){v[first*4+k].x=x[k]/640-1;v[first*4+k].y=1-y[k]/360;}}return;}
  const float x[]={cx,cx+radius,cx,cx-radius},y[]={cy-radius,cy,cy+radius,cy};for(unsigned i=0;i<4;++i){unsigned j=(i+1)%4,first=count;rect(cx,cy,1,1,color);if(count==first)continue;float dx=x[j]-x[i],dy=y[j]-y[i],length=std::hypot(dx,dy),px=-dy/length*.65f,py=dx/length*.65f;const float xx[]={x[i]+px,x[j]+px,x[j]-px,x[i]-px},yy[]={y[i]+py,y[j]+py,y[j]-py,y[i]-py};for(unsigned k=0;k<4;++k){v[first*4+k].x=xx[k]/640-1;v[first*4+k].y=1-yy[k]/360;}}
 }
 static unsigned codepoint(const unsigned char*& p){unsigned cp=*p++;if(cp>=0xc2&&cp<=0xdf&&(*p&0xc0)==0x80)cp=((cp&31)<<6)|(*p++&63);else if(cp>=0xe0&&cp<=0xef&&p[0]&&p[1]&&(p[0]&0xc0)==0x80&&(p[1]&0xc0)==0x80){cp=((cp&15)<<12)|((p[0]&63)<<6)|(p[1]&63);p+=2;}return cp;}
 static float textWidth(const char* text,float scale=1,unsigned style=0){text=Language363::render(text);float w=0;auto* p=reinterpret_cast<const unsigned char*>(text);while(*p)w+=UiFont316::advance(codepoint(p),style==2)*scale;return w;}
 void styledText(float x,float y,const char* text,float scale=1,unsigned style=0){text=Language363::render(text);
#ifdef WOT_LOCALE_CAPTURE363
 captured.push_back({x,y,scale,text});
#endif
 auto* p=reinterpret_cast<const unsigned char*>(text);while(*p){unsigned cp=codepoint(p),i=UiFont316::index(cp);float u=0,vv=0;if(style){auto c=UiAtlas316::cell(style==2?UiAtlas316::TitleGlyphs:style==3?UiAtlas316::MutedGlyphs:UiAtlas316::BrightGlyphs);u=c.x+(i%16)*16;vv=c.y+(i/16)*20;}else if(i<95){u=256+(i%16)*16;vv=(i/16)*20;}else{i-=95;u=256+(i%16)*16;vv=320+(i/16)*20;}if(cp>=33){unsigned first=count;quad(x,y,16*scale,20*scale,u/512,vv/512,(u+16)/512,(vv+20)/512);if(WOT_FRONTEND340&&count>first&&(style==4||style==5))for(unsigned k=0;k<4;++k)v[first*4+k].z=float(style);}x+=UiFont316::advance(cp,style==2)*scale;}}
 void rightText(float right,float y,const char* text,float scale=1,unsigned style=1){styledText(right-textWidth(text,scale,style),y,text,scale,style);}
 void chatBackground(float x,float y,float w,float height){unsigned first=count;rect(x,y,w,height,White);if(count>first)for(unsigned k=0;k<4;++k)v[first*4+k].z=6;}
 void titleText(float x,float y,const char* text,float scale=1){styledText(x,y,text,scale,2);}
 void brightText(float x,float y,const char* text,float scale=1){styledText(x,y,text,scale,1);}
 void centeredText(float x,float y,const char* text,float scale=1,unsigned style=0){styledText(x-textWidth(text,scale,style)*.5f,y,text,scale,style);}
#endif
 void rect(float x,float y,float w,float h,Color c){float u=(int(c)*16+8)/512.f,vv=280/512.f;quad(x,y,w,h,u,vv,u,vv);}
 void text(float x,float y,const char* s,float scale=1){
#if WOT_BLOCK316
  styledText(x,y,s,scale,1);return;
#endif
  for(;*s;++s,x+=10*scale){unsigned c=static_cast<unsigned char>(*s);if(c<33||c>126)continue;c-=32;float u=256+(c%16)*16,vv=(c/16)*20;quad(x,y,16*scale,20*scale,(u+.5f)/512,(vv+.5f)/512,(u+15.5f)/512,(vv+19.5f)/512);}}
 // Same atlas, Cyrillic cells are used only by the Stage 27.3 menu.
 void localText(float x,float y,const char* s,float scale=1){
#if WOT_BLOCK316
  styledText(x,y,s,scale);return;
#endif
  auto* p=reinterpret_cast<const unsigned char*>(s);
  while(*p){unsigned cp=*p++;if(cp>=0xc2&&cp<=0xdf&&(*p&0xc0)==0x80){cp=((cp&31)<<6)|(*p++&63);}unsigned idx=0;float u=0,vv=0;bool valid=false;
   if(cp>=33&&cp<=126){idx=cp-32;u=256+(idx%16)*16;vv=(idx/16)*20;valid=true;}
   else if((cp>=0x410&&cp<=0x44f)||cp==0x401||cp==0x451){idx=cp==0x401?64:cp==0x451?65:cp-0x410;u=256+(idx%16)*16;vv=320+(idx/16)*20;valid=true;}
   if(valid)quad(x,y,16*scale,20*scale,(u+.5f)/512,(vv+.5f)/512,(u+15.5f)/512,(vv+19.5f)/512);x+=11*scale;
  }
 }
 void battleButton(float x,float y,float w,float h){quad(x,y,w,h,16.5f/512,320.5f/512,79.5f/512,383.5f/512);}
 void bar(float x,float y,float w,float h,float f,Color c){rect(x,y,w,h,Track);rect(x,y,w*std::clamp(f,0.f,1.f),h,c);}
 static constexpr float MapLeft=WOT_BLOCK316?1060.f:1048.f,MapTop=WOT_BLOCK316?500.f:476.f,MapPixels=WOT_BLOCK316?216.f:200.f;
 static bool mapPoint(float x,float z,float& px,float& py){const auto& b=MapSpace356::current();float x0=WOT_BLOCK316?b.x0:-500.f,z0=WOT_BLOCK316?b.z0:-500.f,x1=WOT_BLOCK316?b.x1:500.f,z1=WOT_BLOCK316?b.z1:500.f;if(!std::isfinite(x+z)||x<x0||x>x1||z<z0||z>z1)return false;px=MapLeft+(x-x0)*MapPixels/(x1-x0);py=MapTop+(z1-z)*MapPixels/(z1-z0);return true;}
 static bool project(const RMat& m,RVec p,float& x,float& y){float w=m.m[12]*p.x+m.m[13]*p.y+m.m[14]*p.z+m.m[15];if(!std::isfinite(w)||w<=.001f)return false;float a=(m.m[0]*p.x+m.m[1]*p.y+m.m[2]*p.z+m.m[3])/w,b=(m.m[4]*p.x+m.m[5]*p.y+m.m[6]*p.z+m.m[7])/w;if(!std::isfinite(a)||!std::isfinite(b)||std::abs(a)>1||std::abs(b)>1)return false;x=(a+1)*640;y=(1-b)*360;return true;}
 void marker(float x,float z,Color c){float px,py;if(mapPoint(x,z,px,py))rect(std::clamp(px-3,MapLeft,MapLeft+MapPixels-6),std::clamp(py-3,MapTop,MapTop+MapPixels-6),6,6,c);}
 void compose(const RsxScene& scene,const Bots25& bots,const Combat24& combat,const RMat& world){
  count=0;char s[96];unsigned alive=0;for(const auto& b:bots.bots)alive+=b.spawned&&b.hp>0;
  rect(24,614,310,82,Panel);text(36,622,"IS  /  PLAYER");std::snprintf(s,sizeof s,"HP %d / 1000",bots.playerHP);text(36,641,s);bar(36,664,286,8,bots.playerHP/1000.f,bots.playerHP<=300?Red:Green);std::snprintf(s,sizeof s,"SPEED %+.0f KM/H",scene.body.speed*3.6f);text(36,675,s);
  rect(500,20,280,44,Panel);std::snprintf(s,sizeof s,"ENEMIES %u   KILLS %u",alive,bots.dead);text(513,31,s);
  if(bots.training){rect(24,20,220,108,Panel);text(36,26,"ENEMY HP");for(unsigned i=0;i<Bots25::Count;i++){const auto& b=bots.bots[i];if(WOT_BATTLE295&&b.hp>0&&!b.spot.visible()){std::snprintf(s,sizeof s,"%u: UNSEEN",i+1);text(36,48+i*24,s);continue;}std::snprintf(s,sizeof s,"%u: %d / %d",i+1,b.spawned?b.hp:0,Bots25::TrainingHP);text(36,48+i*24,s);bar(174,55+i*24,58,5,b.spawned?b.hp/float(Bots25::TrainingHP):0.f,Red);}}
  if(WOT_ARMOR291){if(bots.outgoing.timer>0){rect(485,402,310,44,Panel);text(500,412,Armor291::name(bots.outgoing.last.outcome));if(bots.outgoing.last.damage){std::snprintf(s,sizeof s,"-%d HP",bots.outgoing.last.damage);text(500,430,s,.8f);}}
   if(bots.incoming.timer>0){rect(24,140,300,28,Panel);std::snprintf(s,sizeof s,"ARMOR: %s",Armor291::name(bots.incoming.last.outcome));text(32,146,s,.9f);}}
  if(WOT_BATTLE295){rect(24,174,250,115,Panel);text(32,180,bots.playerDetected?"DETECTED":"CONCEALED");const auto& m=bots.playerModules;const float timers[]={m.track,m.engine,m.gun,m.crew};const char* names[]={"TRACK","ENGINE","GUN","CREW"};for(int i=0;i<4;i++){std::snprintf(s,sizeof s,"%s %s",names[i],timers[i]>0?"DAMAGED":"OK");text(32,201+i*19,s,.85f);if(timers[i]>0)bar(180,207+i*19,82,4,timers[i]/(i==0?4.f:i==1?8.f:i==2?7.f:10.f),Red);}text(490,610,scene.sniper?"SNIPER / RELEASE L2":"HOLD L2: SNIPER",.85f);}
  rect(485,642,310,54,Panel);if(combat.reload>0)std::snprintf(s,sizeof s,"RELOAD %.1f S",combat.reload);else std::snprintf(s,sizeof s,"READY  /  R2 FIRE");text(501,649,s);bar(501,675,278,8,1-combat.reload/std::max(.01f,combat.reloadSeconds),combat.reload>0?Yellow:Green);
  rect(1040,448,216,244,Panel);text(1050,452,"MUROVANKA  +Z");quad(1048,476,200,200,.5f/512,.5f/512,255.5f/512,255.5f/512);
  for(int i=1;i<10;i++){rect(1048+i*20,476,1,200,Border);rect(1048,476+i*20,200,1,Border);}
  for(const auto& b:bots.bots)if(b.spawned&&b.hp>0&&(!WOT_BATTLE295||b.spot.visible()))marker(b.body.x,b.body.z,Red);
  marker(scene.x,scene.z,Green);float px,py;if(mapPoint(scene.x,scene.z,px,py)){float hx=px+std::sin(scene.yaw+scene.turret)*9,hy=py-std::cos(scene.yaw+scene.turret)*9;rect(std::clamp(hx-1,1048.f,1246.f),std::clamp(hy-1,476.f,674.f),2,2,Yellow);}
  if(bots.playerHP>0&&alive){if(!WOT_ARMOR291){Color c=combat.reload>0?Yellow:Green;rect(626,359,10,2,c);rect(644,359,10,2,c);rect(639,346,2,10,c);rect(639,364,2,10,c);}
   RVec p{},d{};float x,y;if(scene.muzzle(p,d)&&project(world,{p.x+d.x*100,p.y+d.y*100,p.z+d.z*100},x,y)){rect(x-3,y-3,6,6,Border);rect(x-1,y-1,2,2,White);if(WOT_BATTLE295&&scene.sniper){float r=std::clamp(bots.aimState.spread*1584.f,5.f,52.f);for(int i=0;i<12;++i){float a=i*.5235988f;rect(x+std::cos(a)*r-1,y+std::sin(a)*r-1,2,2,White);}}}
  }else {rect(450,280,380,98,Panel);text(480,294,bots.playerHP<=0?"DEFEAT":"VICTORY",2);text(480,348,"START - EXIT");}
 }
};
