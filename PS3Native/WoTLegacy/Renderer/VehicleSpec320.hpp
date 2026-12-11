#pragma once
#ifndef WOT_USSR320
#define WOT_USSR320 0
#endif
#ifndef WOT_FRONTEND340
#define WOT_FRONTEND340 0
#endif
#ifndef WOT_TEAMS350
#define WOT_TEAMS350 0
#endif
struct VehicleSpec320 {
 const char* id;const char* name;const char* mesh;unsigned tier,kind,hp;
 float forward,reverse,traverse,trackScale,climb,halfX,halfZ,height,hullY,turretX,turretY,turretZ;
 float yawMin,yawMax,pitchMin,pitchMax,yawRate,pitchRate,reload,viewRange,dispersion;
 struct Shell {unsigned count,damage;float pen,speed,gravity;unsigned kind;float range=2000;};
 Shell ammo[3];float armor[5];
 float acceleration=2.8f,radioRange=550,aimTime=2.85f;unsigned clipCount=1;float clipInterval=1;
 const char* tierName()const{static const char* const n[]={"","I","II","III","IV","V","VI","VII","VIII","IX","X"};return n[tier<=10?tier:0];}
 const char* className()const{static const char* const n[]={u8"Лёгкий танк",u8"Средний танк",u8"Тяжёлый танк",u8"ПТ-САУ",u8"САУ"};return n[kind<5?kind:0];}
 unsigned firstShell()const{for(unsigned i=0;i<3;++i)if(ammo[i].count)return i;return 0;}
};
