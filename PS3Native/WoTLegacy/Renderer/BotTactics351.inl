// Included inside Bots25. All decisions use sensed/remembered contacts; live
// hidden enemy positions are touched only by the bounded detection service.
bool validEnemy(unsigned who,int target)const{
 if(who>=Count||!bots[who].spawned||bots[who].hp<=0)return false;
 if(target==-1)return !bots[who].ally&&playerHP>0;
 return target>=0&&target<int(Count)&&unsigned(target)!=who&&bots[unsigned(target)].spawned&&bots[unsigned(target)].hp>0&&bots[unsigned(target)].ally!=bots[who].ally;
}
// A hit reports the attacked ally's position; it does not reveal the shooter.
void callSupport(unsigned victim){
 if(victim>=Count)return;
 const auto& attacked=bots[victim];
 for(unsigned i=0;i<Count;++i){auto& responder=bots[i];if(i==victim||!responder.spawned||responder.hp<=responder.maxHP*3/10||responder.ally!=attacked.ally)continue;
  float d=distance2(attacked.body.x,attacked.body.z,responder.body),radio=((responder.body.spec?responder.body.spec->radioRange:300)+(attacked.body.spec?attacked.body.spec->radioRange:300))*.5f;
  if(d>radio*radio)continue;
  unsigned closer=0;for(unsigned j=0;j<Count;++j){const auto& other=bots[j];if(j!=victim&&j!=i&&other.spawned&&other.hp>other.maxHP*3/10&&other.ally==attacked.ally){float od=distance2(attacked.body.x,attacked.body.z,other.body);if(od<d||(od==d&&j<i))++closer;}}
  if(closer>=3)continue;
  auto& a=responder.ai;a.supportX=attacked.body.x;a.supportZ=attacked.body.z;a.supportUntil=aiClock+25;a.nextThink=aiClock;
 }
}
template<class Height> void scanContact(Height height,const CollisionWorld23& world,const TankPhysics23& player,unsigned who,int target){
 if(!validEnemy(who,target))return;
 auto& b=bots[who];const auto& other=target<0?player:bots[unsigned(target)].body;
 bool firing=target<0?playerSpot.fireFor>0:bots[unsigned(target)].spot.fireFor>0;
 auto& memory=b.ai.memory[unsigned(target+1)];++visionChecks;
 bool visible=Spot295::detect(world,height,b.body,other,firing)&&Navigation351::solidLine(world,{b.body.x,b.body.y+1.8f,b.body.z},{other.x,other.y+1.4f,other.z});
 if(!visible){memory.visible=false;return;}
 if(!memory.visible||aiClock-memory.direct>.8f)++b.chatEvents[ChatEvents350::Spotted];
 memory={other.x,other.z,other.y,other.yaw,other.speed,aiClock,aiClock,target<0?playerHP:bots[unsigned(target)].hp,true,true};
 // Radio shares last known data, never a direct-vision or shooting flag.
 for(unsigned i=0;i<Count;++i){auto& friendBot=bots[i];if(i==who||!friendBot.spawned||friendBot.hp<=0||friendBot.ally!=b.ally)continue;
  float radio=(b.body.spec->radioRange+friendBot.body.spec->radioRange)*.5f;
  auto& recipient=friendBot.ai.memory[unsigned(target+1)];
  if(distance2(b.body.x,b.body.z,friendBot.body)<=radio*radio&&aiClock-recipient.direct>.6f){recipient=memory;recipient.visible=false;recipient.direct=-100;}
 }
 if(b.ally&&target>=0){float radio=(b.body.spec->radioRange+(player.spec?player.spec->radioRange:b.body.spec->radioRange))*.5f;if(distance2(player.x,player.z,b.body)<=radio*radio)bots[unsigned(target)].spot.visibleFor=10;}
}
template<class Height,class Progress> bool prepareNavigation(Height height,const CollisionWorld23& world,Progress progress){
 if(!navigation.prepare(height,world,progress))return false;
 for(auto& b:bots)if(b.spawned&&b.hp>0){navigation.request(b.ai.nav,b.body,b.knownX,b.knownZ);if(b.ai.nav.goal!=Navigation351::None){b.ai.goalX=Navigation351::x(b.ai.nav.goal);b.ai.goalZ=Navigation351::z(b.ai.nav.goal);}b.ai.nextPlan=aiClock+1;}
 for(unsigned turn=0;turn<Count*(Navigation351::Cells/Navigation351::ExpansionBudget+3);++turn){bool pending=false;for(const auto& b:bots)pending|=b.spawned&&b.ai.nav.pending;if(!pending)break;
  navigation.advance([&](unsigned i)->Navigation351::Agent&{return bots[i].ai.nav;},[&](unsigned i){return bots[i].spawned&&bots[i].hp>0;});
  if(turn%8==0)progress(Navigation351::Cells*2,Navigation351::Cells*2);
 }
 return true;
}
template<class Height> bool prepareNavigation(Height height,const CollisionWorld23& world){return prepareNavigation(height,world,[](unsigned,unsigned){});}
bool aiPoint(unsigned who,float px,float pz,float& gx,float& gz)const{
 const auto& b=bots[who];int size=Navigation351::size(b.body);auto from=navigation.nearest(b.body.x,b.body.z,size);if(from==Navigation351::None)return false;
 auto n=navigation.nearest(px,pz,size,navigation.cells[from].component[size]);if(n==Navigation351::None)return false;
 gx=Navigation351::x(n);gz=Navigation351::z(n);return true;
}
template<class Height> bool coverPoint(Height height,const CollisionWorld23& world,unsigned who,const TankAI351::Contact& enemy,bool retreat,float& gx,float& gz,bool& hidden)const{
 const auto& b=bots[who];float dx=b.body.x-enemy.x,dz=b.body.z-enemy.z,away=std::atan2(dx,dz),best=-1e20f;bool found=false;
 // Nine candidates, not an unbounded whole-map search for every bot.
 for(unsigned i=0;i<9;++i){float distance=i<3?18.f:i<6?32.f:48.f,angle=away+(int(i%3)-1)*.85f,x=0,z=0;
  if(!aiPoint(who,b.body.x+std::sin(angle)*distance,b.body.z+std::cos(angle)*distance,x,z))continue;
  if(std::hypot(x-b.body.x,z-b.body.z)<8||occupied(x,z,playerProxyForAI,int(who)))continue;
  float y=0;if(!height(x,z,y))continue;
  bool protectedPoint=!Navigation351::solidLine(world,{enemy.x,enemy.y+1.8f,enemy.z},{x,y+b.body.bodyHeight(),z});
  float separation=std::hypot(x-enemy.x,z-enemy.z),travel=std::hypot(x-b.body.x,z-b.body.z);
  if(retreat&&separation<std::hypot(dx,dz)+6)continue;
  float score=(protectedPoint?1000.f:0.f)+(retreat?separation*.9f:0.f)-travel*.6f;
  if(score>best){best=score;gx=x;gz=z;hidden=protectedPoint;found=true;}
 }return found;
}
// The proxy is the player's current physics pose, supplied once by step();
// player position is public to allies for collision avoidance, not enemy goals.
TankPhysics23 playerProxyForAI;
void aiGoal(unsigned who,float x,float z,TankAI351::State state){
 auto& b=bots[who];auto& a=b.ai;bool change=!a.hasGoal||std::hypot(x-a.goalX,z-a.goalZ)>9||a.state!=state;
 a.enter(state);a.goalX=x;a.goalZ=z;a.hasGoal=true;
 if(a.nav.failed&&aiClock>=a.nextPlan){a.failedX=x;a.failedZ=z;a.failedUntil=aiClock+5;a.failedGoal=true;}
 if(aiClock>a.recoverUntil+8)a.nav.ban=Navigation351::None;
 if((change||(!a.nav.pending&&a.nav.cursor>=a.nav.count&&std::hypot(x-b.body.x,z-b.body.z)>4))&&aiClock>=a.nextPlan){navigation.request(a.nav,b.body,x,z);a.nextPlan=aiClock+1;++a.replans;}
}
template<class Height> void thinkAI(Height height,const CollisionWorld23& world,unsigned who){
 auto& b=bots[who];auto& a=b.ai;const auto& spec=*b.body.spec;
 if(!navigation.ready||!b.spawned||b.hp<=0)return;
 a.nextThink=aiClock+.35f+float(who%3)*.025f;
 auto start=navigation.nearest(b.body.x,b.body.z,Navigation351::size(b.body));
 float best=1e20f;int chosen=-2;
 for(unsigned slot=0;slot<a.memory.size();++slot){int target=int(slot)-1;const auto& m=a.memory[slot];if(!validEnemy(who,target)||!m.known||aiClock-m.time>12)continue;
  float distance=std::hypot(m.x-b.body.x,m.z-b.body.z);bool seen=m.visible&&aiClock-m.direct<.8f;
  auto end=navigation.nearest(m.x,m.z,Navigation351::size(b.body));bool reachable=navigation.connected(start,end,Navigation351::size(b.body));
  if(!reachable&&!(seen&&distance<std::min(445.f,b.gun.shotRange)))continue;
  if(a.failedGoal&&aiClock<a.failedUntil&&std::hypot(m.x-a.failedX,m.z-a.failedZ)<24)continue;
  float score=distance+(seen?-55.f:25.f)+(target==b.target?-25.f:0.f)+std::min(30.f,m.hp*.015f);
  if(score<best){best=score;chosen=target;}
 }
 b.target=chosen;
 if(chosen==-2){b.seesPlayer=false;a.cover=false;
  if(aiClock<a.supportUntil&&b.hp>b.maxHP*3/10){float angle=float(who%8)*.78539816f,range=25.f+float(who%3)*15.f,x=0,z=0;
   if(aiPoint(who,a.supportX+std::sin(angle)*range,a.supportZ+std::cos(angle)*range,x,z)){aiGoal(who,x,z,TankAI351::Advance);return;}
  }
  // Each vehicle sweeps its own map-sized lane, then the public enemy base.
  if(!a.hasGoal||std::hypot(a.goalX-b.body.x,a.goalZ-b.body.z)<12||a.nav.failed||aiClock-a.patrolSince>65){
   const auto& map=MapSpace356::current();const auto* home=b.ally?MapSpace356::team1():MapSpace356::team2();const auto* enemy=b.ally?MapSpace356::team2():MapSpace356::team1();
   float heading=std::atan2(enemy[0].x-home[0].x,enemy[0].z-home[0].z),width=std::min(map.x1-map.x0,map.z1-map.z0),x=0,z=0;
   for(unsigned attempt=0;attempt<4;++attempt){unsigned leg=a.patrolLeg++;float cx=(map.x0+map.x1)*.5f,cz=(map.z0+map.z1)*.5f,lane=(float((who*7)%19)/18.f-.5f)*width*.68f;
    if(leg%3==1){cx=enemy[(who*3)%MapSpace356::points()].x;cz=enemy[(who*3)%MapSpace356::points()].z;lane*=.2f;}
    else if(leg%3==2){cx=map.x0+width*(.18f+float((who*7+leg*3)%11)*.064f);cz=map.z0+width*(.18f+float((who*3+leg*7)%11)*.064f);lane=0;}
    float px=std::clamp(cx+std::cos(heading)*lane,map.x0+25,map.x1-25),pz=std::clamp(cz-std::sin(heading)*lane,map.z0+25,map.z1-25);
    if(aiPoint(who,px,pz,x,z)&&std::hypot(x-b.body.x,z-b.body.z)>15){a.patrolSince=aiClock;aiGoal(who,x,z,TankAI351::Patrol);break;}
   }
  }else aiGoal(who,a.goalX,a.goalZ,TankAI351::Patrol);
  return;
 }
 const auto& m=a.memory[unsigned(chosen+1)];b.knownX=m.x;b.knownZ=m.z;b.seesPlayer=m.visible&&aiClock-m.direct<.8f;
 float dx=b.body.x-m.x,dz=b.body.z-m.z,distance=std::hypot(dx,dz),away=std::atan2(dx,dz);
 bool low=b.hp<=(b.maxHP*3)/10;
 bool reloadCover=b.seesPlayer&&b.gun.reload>2.5f&&distance<180;
 if(b.chatEvents[ChatEvents350::Bounce]!=a.oldBounce){a.flankUntil=aiClock+7;a.oldBounce=b.chatEvents[ChatEvents350::Bounce];}
 if(b.chatEvents[ChatEvents350::Penetration]!=a.oldPen){a.flankUntil=0;a.oldPen=b.chatEvents[ChatEvents350::Penetration];}
 if(low&&a.state==TankAI351::HoldCover&&a.hidden&&std::hypot(a.coverX-b.body.x,a.coverZ-b.body.z)<5){a.hasGoal=false;return;}
 if(low||reloadCover){
  if(aiClock>=a.nextCover||!a.cover){a.nextCover=aiClock+3;a.cover=coverPoint(height,world,who,m,low,a.coverX,a.coverZ,a.hidden);}
  if(a.cover){float remaining=std::hypot(a.coverX-b.body.x,a.coverZ-b.body.z);if(remaining<5){a.enter(TankAI351::HoldCover);a.hasGoal=false;if(low)a.holdUntil=aiClock+3;return;}
   aiGoal(who,a.coverX,a.coverZ,low?TankAI351::Retreat:TankAI351::SeekCover);return;
  }
  // No ideal cover: still retreat to a reachable point, never drive towards
  // the threat because a hidden spot was not found.
  float x=0,z=0;if(low&&aiPoint(who,b.body.x+std::sin(away)*60,b.body.z+std::cos(away)*60,x,z)){aiGoal(who,x,z,TankAI351::Retreat);return;}
 }
 if(a.state==TankAI351::HoldCover&&aiClock<a.holdUntil)return;
 a.cover=false;
 if(a.state==TankAI351::Flank&&aiClock<a.holdUntil&&a.hasGoal&&std::hypot(a.goalX-b.body.x,a.goalZ-b.body.z)>5)return;
 float desired=spec.kind==4?180.f:spec.kind==3?135.f:spec.kind==0?95.f:70.f;
 desired=std::min(desired,std::max(25.f,b.gun.shotRange*.65f));
 bool tough=b.seesPlayer&&chosen>=0&&b.gun.shotPenetration*1.3f<bots[unsigned(chosen)].body.spec->armor[0]*1.05f;
 if(aiClock>=a.flankReady&&(tough||aiClock<a.flankUntil)&&b.seesPlayer&&distance<180){float x=0,z=0,angle=away+(who%2?1.f:-1.f)*1.0f;
  if(aiPoint(who,m.x+std::sin(angle)*std::min(desired,65.f),m.z+std::cos(angle)*std::min(desired,65.f),x,z)){a.flankReady=aiClock+24;a.holdUntil=aiClock+18;aiGoal(who,x,z,TankAI351::Flank);return;}
 }
 if(b.seesPlayer&&distance<desired+12&&distance>desired*.55f){a.enter(TankAI351::Engage);a.hasGoal=false;return;}
 float x=0,z=0,range=b.seesPlayer?desired:35.f+float(who%3)*12.f;
 float approach=away+(float(int(who%5)-2))*.25f;
 if(aiPoint(who,m.x+std::sin(approach)*range,m.z+std::cos(approach)*range,x,z))aiGoal(who,x,z,b.seesPlayer?TankAI351::Engage:TankAI351::Advance);
}
void driveAI(unsigned who,const TankPhysics23& player,float dt,float& move,float& turn){
 auto& b=bots[who];auto& a=b.ai;move=turn=0;
 if(b.modules.track>0){b.body.speed=0;return;}
 if(aiClock<a.recoverUntil){a.enter(TankAI351::Recover);move=-.45f;turn=who%2?.65f:-.65f;return;}
 if(!a.hasGoal){if(a.state==TankAI351::Engage&&b.target!=-2&&b.body.spec->yawMax-b.body.spec->yawMin<6.28f){float err=angle(std::atan2(b.knownX-b.body.x,b.knownZ-b.body.z)-b.body.yaw);turn=std::clamp(err*2.f,-1.f,1.f);}return;}
 if(a.nav.pending||a.nav.failed)return;
 while(a.nav.cursor<a.nav.count&&std::hypot(Navigation351::x(a.nav.path[a.nav.cursor])-b.body.x,Navigation351::z(a.nav.path[a.nav.cursor])-b.body.z)<2.3f)++a.nav.cursor;
 if(a.nav.cursor>=a.nav.count)return;
 auto n=a.nav.path[a.nav.cursor];float dx=Navigation351::x(n)-b.body.x,dz=Navigation351::z(n)-b.body.z,dist=std::hypot(dx,dz),err=angle(std::atan2(dx,dz)-b.body.yaw);
 turn=std::clamp(err*2.6f,-1.f,1.f);
 if(std::abs(err)<.55f){float speed=std::sqrt(std::max(0.f,2.f*4.f*(dist-1.4f)));move=std::min(.72f,speed/std::max(1.f,b.body.spec->forward));if(std::abs(err)>.2f)move=std::min(move,.22f);}
 // Prefer a moving ally's lane, then yield briefly. The final occupancy check
 // remains authoritative, including player and wrecks.
 bool wantedMove=move>.1f,blockedActor=false;
 float cs=std::cos(b.body.yaw),sn=std::sin(b.body.yaw);
 auto avoid=[&](const TankPhysics23& other,unsigned priority){
  if(other.y>b.body.y+b.body.bodyHeight()||b.body.y>other.y+other.bodyHeight())return;
  float ox=other.x-b.body.x,oz=other.z-b.body.z,forward=ox*sn+oz*cs,lateral=ox*cs-oz*sn,relative=other.yaw-b.body.yaw;
  float width=b.body.hx()+std::abs(std::cos(relative))*other.hx()+std::abs(std::sin(relative))*other.hz()+.5f;
  float length=b.body.hz()+std::abs(std::cos(relative))*other.hz()+std::abs(std::sin(relative))*other.hx()+.8f;
  if(forward>0&&forward<length+7&&std::abs(lateral)<width){if(forward<length+1)blockedActor=true;move=std::min(move,forward>length+1?.22f:0.f);if(std::abs(lateral)>.5f)turn=std::clamp(turn+(lateral>0?-.65f:.65f),-1.f,1.f);else if(who>priority)turn=who%2?.8f:-.8f;}
 };
 if(playerHP>0||playerWreckAge>0)avoid(player,0);
 for(unsigned i=0;i<Count;++i)if(i!=who&&bots[i].spawned)avoid(bots[i].body,i+1);
 float progress=std::hypot(b.body.x-a.lastX,b.body.z-a.lastZ);a.lastX=b.body.x;a.lastZ=b.body.z;
 if(blockedActor||(wantedMove&&progress<.012f&&std::abs(err)<.6f))a.stuck+=dt;else a.stuck=std::max(0.f,a.stuck-dt*2);
 if(a.stuck>1.8f){a.stuck=0;a.recoverUntil=aiClock+1.1f+float(who%3)*.15f;++a.recoveries;a.nav.ban=Navigation351::node(b.body.x+sn*Navigation351::Step,b.body.z+cs*Navigation351::Step);a.nextPlan=aiClock+1.2f;a.nav.count=a.nav.cursor=0;a.hasGoal=false;a.nextThink=a.recoverUntil;}
}
bool friendlySegment(RVec a,RVec b,unsigned who,const TankPhysics23& player)const{
 if(bots[who].ally&&playerHP>0&&TankAI351::segment(a,b,player))return true;
 for(unsigned i=0;i<Count;++i)if(i!=who&&bots[i].spawned&&(bots[i].hp<=0||bots[i].ally==bots[who].ally)&&TankAI351::segment(a,b,bots[i].body))return true;
 return false;
}
