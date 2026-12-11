#pragma once
#include "Navigation351.hpp"
struct TankAI351 {
 enum State {Patrol,Advance,Engage,Flank,SeekCover,HoldCover,Retreat,Recover,StateCount};
 struct Contact {float x=0,z=0,y=0,yaw=0,speed=0,time=-100,direct=-100;int hp=0;bool known=false,visible=false;};
 std::array<Contact,20> memory{};
 Navigation351::Agent nav;
 State state=Patrol;
 float nextThink=0,nextPlan=0,nextCover=0,holdUntil=0,stuck=0,recoverUntil=0,lastX=0,lastZ=0;
 float goalX=0,goalZ=0,coverX=0,coverZ=0,failedX=0,failedZ=0,failedUntil=0;
 unsigned oldBounce=0,oldPen=0,replans=0,recoveries=0,transitions=0;
 float flankUntil=0,flankReady=0;
 unsigned patrolLeg=0;float patrolSince=0,supportUntil=0,supportX=0,supportZ=0;
 bool cover=false,hidden=false,hasGoal=false,failedGoal=false;
 void enter(State next){if(next!=state){state=next;++transitions;}}
 static const char* name(State s){static const char* names[]={"patrol","advance","engage","flank","cover","hold","retreat","recover"};return names[unsigned(s)<StateCount?unsigned(s):0];}
 static bool segment(RVec a,RVec b,const TankPhysics23& tank,float margin=.55f){
  float cs=std::cos(tank.yaw),sn=std::sin(tank.yaw),dx=a.x-tank.x,dz=a.z-tank.z;
  const float p[]={dx*cs-dz*sn,a.y-tank.y,dx*sn+dz*cs},d[]={(b.x-a.x)*cs-(b.z-a.z)*sn,b.y-a.y,(b.x-a.x)*sn+(b.z-a.z)*cs};
  const float lo[]={-tank.hx()-margin,-.1f-margin,-tank.hz()-margin},hi[]={tank.hx()+margin,tank.bodyHeight()+margin,tank.hz()+margin};float enter=0,leave=1;
  for(unsigned k=0;k<3;++k){if(std::abs(d[k])<1e-6f){if(p[k]<lo[k]||p[k]>hi[k])return false;}else{float low=(lo[k]-p[k])/d[k],high=(hi[k]-p[k])/d[k];if(low>high)std::swap(low,high);enter=std::max(enter,low);leave=std::min(leave,high);if(enter>leave)return false;}}
  return leave>.001f&&enter<.999f;
 }
};
