#pragma once
#include "RsxScene.hpp"
#include <array>
#include <vector>
#include <limits>
#include <cstdint>

// One grid and one incremental A* worker for the entire battle. No per-frame
// allocation or per-tank copies of search scratch; bounds match the active arena.
struct Navigation351 {
 inline static int Side=127;
 inline static unsigned Cells=Side*Side;
 static constexpr float Step=6.25f,ClearanceHeight=7.f;
 inline static float Origin=-393.75f,OriginZ=-393.75f;
 static constexpr uint16_t None=65535;
 static constexpr unsigned Actors=19,PathCapacity=96,ExpansionBudget=96,SizeClasses=4;
 static constexpr int DX[8]={1,0,-1,0,1,-1,-1,1};
 static constexpr int DZ[8]={0,1,0,-1,1,1,-1,-1};
 struct Agent {
  std::array<uint16_t,PathCapacity> path{};
  unsigned count=0,cursor=0,serial=0;
  int size=1;
  uint16_t start=None,goal=None,ban=None;
  float goalX=0,goalZ=0,retry=0;
  bool pending=false,failed=false,truncated=false;
 };
 struct Cell {float height=0;uint16_t component[SizeClasses]{};uint8_t links[SizeClasses]{};uint8_t flags=0;};
 std::vector<Cell> cells;
 std::vector<float> costs;
 std::vector<uint16_t> parents,stamps,positions,heap,trace;
 std::vector<uint8_t> closed;
 uint16_t generation=0,searchStart=None,searchGoal=None;
 int owner=-1,searchSize=0;
 unsigned serial=0,roundRobin=0,expanded=0,lastExpanded=0,maxExpanded=0,completed=0,failed=0;
 bool ready=false;
 static float radius(int size){return size==0?3.25f:size==1?4.25f:size==2?6.25f:6.75f;}
 static int size(const TankPhysics23& b){float r=std::hypot(b.hx(),b.hz());return r<=radius(0)?0:r<=radius(1)?1:r<=radius(2)?2:3;}
 static float x(unsigned n){return Origin+float(n%Side)*Step;}
 static float z(unsigned n){return OriginZ+float(n/Side)*Step;}
 static uint16_t node(float px,float pz){int ix=int(std::round((px-Origin)/Step)),iz=int(std::round((pz-OriginZ)/Step));return ix>=0&&ix<Side&&iz>=0&&iz<Side?uint16_t(iz*Side+ix):None;}
 static int neighbour(unsigned n,unsigned d){int nx=int(n%Side)+DX[d],nz=int(n/Side)+DZ[d];return nx>=0&&nx<Side&&nz>=0&&nz<Side?nz*Side+nx:-1;}
 static bool solid(const CollisionWorld23& w,unsigned k){return w.types[k]!=1&&w.types[k]!=2&&(!w.destroyed[k]||w.types[k]==3);}
 static bool free(const CollisionWorld23& w,float px,float pz,float y,float r){
  if(!MapSpace356::contains(px,pz,r+2.f))return false;
  for(int iz=CollisionWorld23::cell(pz-r);iz<=CollisionWorld23::cell(pz+r);++iz)for(int ix=CollisionWorld23::cell(px-r);ix<=CollisionWorld23::cell(px+r);++ix){auto it=w.grid.find({ix,iz});if(it==w.grid.end())continue;
   for(unsigned k:it->second){if(!solid(w,k))continue;const auto& b=w.boxes[k];if(y+ClearanceHeight<b.y0||y-.08f>b.y1)continue;
    float dx=px-b.x,dz=pz-b.z,a=std::max(0.f,std::abs(dx*b.ax+dz*b.az)-b.hx),c=std::max(0.f,std::abs(-dx*b.az+dz*b.ax)-b.hz);if(a*a+c*c<r*r)return false;
   }
  }return true;
 }
 // Exact segment/solid OBB test visited through the existing spatial grid.
 // Foliage/fences cannot become reliable tactical cover.
 static bool solidLine(const CollisionWorld23& w,RVec from,RVec to){
  RVec delta{to.x-from.x,to.y-from.y,to.z-from.z};int steps=std::max(1,int(std::ceil(std::max(std::abs(delta.x),std::abs(delta.z))/8.f)));
  for(int i=0;i<=steps;++i){float t=float(i)/steps;auto it=w.grid.find({CollisionWorld23::cell(from.x+delta.x*t),CollisionWorld23::cell(from.z+delta.z*t)});if(it==w.grid.end())continue;
   for(unsigned k:it->second){if(!solid(w,k))continue;const auto& b=w.boxes[k];float dx=from.x-b.x,dz=from.z-b.z;
    const float p[]={dx*b.ax+dz*b.az,from.y,-dx*b.az+dz*b.ax},d[]={delta.x*b.ax+delta.z*b.az,delta.y,-delta.x*b.az+delta.z*b.ax},lo[]={-b.hx,b.y0,-b.hz},hi[]={b.hx,b.y1,b.hz};float enter=0,leave=1;bool hit=true;
    for(unsigned a=0;a<3;++a){if(std::abs(d[a])<1e-6f){if(p[a]<lo[a]||p[a]>hi[a]){hit=false;break;}}else{float low=(lo[a]-p[a])/d[a],high=(hi[a]-p[a])/d[a];if(low>high)std::swap(low,high);enter=std::max(enter,low);leave=std::min(leave,high);if(enter>leave){hit=false;break;}}}
    if(hit&&leave>.001f&&enter<.999f)return false;
   }
  }return true;
 }
 template<class Height,class Progress> bool prepare(Height height,const CollisionWorld23& world,Progress progress){
  const auto& bounds=MapSpace356::current();Side=int(std::round((bounds.x1-bounds.x0)/Step))-1;Cells=Side*Side;Origin=bounds.x0+Step;OriginZ=bounds.z0+Step;
  if(Side<3||Cells>=None)return false;
  ready=false;owner=-1;cells.assign(Cells,Cell{});costs.resize(Cells);parents.resize(Cells);stamps.assign(Cells,0);positions.resize(Cells);closed.resize(Cells);heap.clear();heap.reserve(Cells);trace.clear();trace.reserve(Cells);
  generation=0;expanded=lastExpanded=maxExpanded=completed=failed=0;
  for(unsigned n=0;n<Cells;++n){float h=0,a=0,b=0,c=0,d=0,px=x(n),pz=z(n);auto& cell=cells[n];
   if(height(px,pz,h)&&std::isfinite(h)&&height(px-Step*.5f,pz,a)&&height(px+Step*.5f,pz,b)&&height(px,pz-Step*.5f,c)&&height(px,pz+Step*.5f,d)&&std::isfinite(a+b+c+d)&&std::hypot(b-a,d-c)<=Step*.40f){cell.height=h+.08f;for(int s=0;s<int(SizeClasses);++s)if(free(world,px,pz,cell.height,radius(s)))cell.flags|=uint8_t(1u<<s);}
   if(n%256==0)progress(n,Cells*2);
  }
  for(unsigned n=0;n<Cells;++n){auto& c=cells[n];
   for(unsigned d=0;d<2;++d){int next=neighbour(n,d);if(next<0)continue;auto& other=cells[unsigned(next)];unsigned flags=c.flags&other.flags;if(!flags||std::abs(c.height-other.height)>Step*.40f)continue;
    float mx=(x(n)+x(unsigned(next)))*.5f,mz=(z(n)+z(unsigned(next)))*.5f,h=0;if(!height(mx,mz,h)||!std::isfinite(h)||std::abs(h+.08f-(c.height+other.height)*.5f)>1.f)continue;
    for(int s=0;s<int(SizeClasses);++s)if((flags&(1u<<s))&&free(world,mx,mz,h+.08f,radius(s))){c.links[s]|=uint8_t(1u<<d);other.links[s]|=uint8_t(1u<<(d+2));}
   }
   if(n%256==0)progress(Cells+n,Cells*2);
  }
  for(unsigned n=0;n<Cells;++n)for(unsigned d=4;d<8;++d){int next=neighbour(n,d),nx=neighbour(n,DX[d]>0?0:2),nz=neighbour(n,DZ[d]>0?1:3);if(next<0||nx<0||nz<0)continue;
   for(int s=0;s<int(SizeClasses);++s){unsigned a=DX[d]>0?0:2,b=DZ[d]>0?1:3;if((cells[n].links[s]&(1u<<a))&&(cells[n].links[s]&(1u<<b))&&(cells[unsigned(nx)].links[s]&(1u<<b))&&(cells[unsigned(nz)].links[s]&(1u<<a)))cells[n].links[s]|=uint8_t(1u<<d);}
  }
  // Components allow cheap rejection before requesting an expensive route.
  for(int s=0;s<int(SizeClasses);++s){uint16_t label=0;for(unsigned n=0;n<Cells;++n){if(!(cells[n].flags&(1u<<s))||cells[n].component[s])continue;++label;trace.clear();trace.push_back(uint16_t(n));cells[n].component[s]=label;
    for(unsigned i=0;i<trace.size();++i){unsigned at=trace[i];for(unsigned d=0;d<8;++d)if(cells[at].links[s]&(1u<<d)){unsigned q=unsigned(neighbour(at,d));if(!cells[q].component[s]){cells[q].component[s]=label;trace.push_back(uint16_t(q));}}}
   }
  }ready=true;trace.clear();progress(Cells*2,Cells*2);return true;
 }
 template<class Height> bool prepare(Height height,const CollisionWorld23& world){return prepare(height,world,[](unsigned,unsigned){});}
 uint16_t nearest(float px,float pz,int s,uint16_t component=0)const{
  if(!ready||!std::isfinite(px+pz))return None;
  int cx=int(std::round((px-Origin)/Step)),cz=int(std::round((pz-OriginZ)/Step));float best=std::numeric_limits<float>::max();uint16_t result=None;
  for(int dz=-3;dz<=3;++dz)for(int dx=-3;dx<=3;++dx){int ix=cx+dx,iz=cz+dz;if(ix<0||ix>=Side||iz<0||iz>=Side)continue;unsigned n=unsigned(iz*Side+ix);const auto& c=cells[n];if(!(c.flags&(1u<<s))||(component&&c.component[s]!=component))continue;float a=x(n)-px,b=z(n)-pz,d=a*a+b*b;if(d<best){best=d;result=uint16_t(n);}}
  return result;
 }
 bool connected(uint16_t a,uint16_t b,int s)const{return ready&&a!=None&&b!=None&&cells[a].component[s]&&cells[a].component[s]==cells[b].component[s];}
 bool request(Agent& a,const TankPhysics23& body,float gx,float gz){
  a.size=size(body);a.start=nearest(body.x,body.z,a.size);uint16_t comp=a.start==None?0:cells[a.start].component[a.size];a.goal=comp?nearest(gx,gz,a.size,comp):None;a.goalX=gx;a.goalZ=gz;++a.serial;a.count=a.cursor=0;a.truncated=false;
  a.pending=connected(a.start,a.goal,a.size);a.failed=!a.pending;return a.pending;
 }
 static float heuristic(unsigned a,unsigned b){int dx=std::abs(int(a%Side)-int(b%Side)),dz=std::abs(int(a/Side)-int(b/Side));return float(dx+dz)-.58578644f*std::min(dx,dz);}
 void touch(unsigned n){if(stamps[n]==generation)return;stamps[n]=generation;costs[n]=std::numeric_limits<float>::max();parents[n]=None;positions[n]=0;closed[n]=0;}
 bool less(unsigned a,unsigned b)const{float f=costs[a]+heuristic(a,searchGoal),g=costs[b]+heuristic(b,searchGoal);return f<g||(f==g&&costs[a]>costs[b]);}
 void up(unsigned p){while(p){unsigned parent=(p-1)/2;if(!less(heap[p],heap[parent]))break;std::swap(heap[p],heap[parent]);positions[heap[p]]=uint16_t(p+1);positions[heap[parent]]=uint16_t(parent+1);p=parent;}}
 void push(uint16_t n){if(positions[n]){up(positions[n]-1);return;}heap.push_back(n);positions[n]=uint16_t(heap.size());up(unsigned(heap.size()-1));}
 uint16_t pop(){uint16_t n=heap[0];positions[n]=0;heap[0]=heap.back();heap.pop_back();if(heap.empty())return n;positions[heap[0]]=1;unsigned p=0;
  while(p*2+1<heap.size()){unsigned child=p*2+1;if(child+1<heap.size()&&less(heap[child+1],heap[child]))++child;if(!less(heap[child],heap[p]))break;std::swap(heap[child],heap[p]);positions[heap[p]]=uint16_t(p+1);positions[heap[child]]=uint16_t(child+1);p=child;}return n;
 }
 void finish(Agent& a,bool success){
  a.pending=false;a.failed=!success;a.count=a.cursor=0;if(success){trace.clear();for(uint16_t n=searchGoal;n!=None&&trace.size()<Cells;n=parents[n]){trace.push_back(n);if(n==searchStart)break;}
   if(trace.empty()||trace.back()!=searchStart){a.failed=true;}else{std::reverse(trace.begin(),trace.end());a.path[a.count++]=searchStart;int oldDX=0,oldDZ=0;
    for(unsigned i=1;i<trace.size();++i){int dx=int(trace[i]%Side)-int(trace[i-1]%Side),dz=int(trace[i]/Side)-int(trace[i-1]/Side);if(i>1&&(dx!=oldDX||dz!=oldDZ)){if(a.count==PathCapacity){a.truncated=true;break;}a.path[a.count++]=trace[i-1];}oldDX=dx;oldDZ=dz;}
    if(!a.truncated&&a.count<PathCapacity)a.path[a.count++]=searchGoal;
   }
  }if(a.failed)++failed;else ++completed;owner=-1;
 }
 template<class Get,class Active> void advance(Get get,Active active){
  lastExpanded=0;if(!ready)return;
  if(owner>=0&&(!active(unsigned(owner))||!get(unsigned(owner)).pending||get(unsigned(owner)).serial!=serial))owner=-1;
  if(owner<0){for(unsigned i=0;i<Actors;++i){unsigned who=roundRobin++%Actors;auto& a=get(who);if(!active(who)||!a.pending)continue;owner=int(who);serial=a.serial;searchStart=a.start;searchGoal=a.goal;searchSize=a.size;if(++generation==0){std::fill(stamps.begin(),stamps.end(),0);generation=1;}heap.clear();touch(searchStart);costs[searchStart]=0;push(searchStart);break;}}
  if(owner<0)return;
  auto& a=get(unsigned(owner));
  while(lastExpanded<ExpansionBudget&&!heap.empty()){uint16_t n=pop();closed[n]=1;++lastExpanded;++expanded;if(n==searchGoal){finish(a,true);break;}
   for(unsigned d=0;d<8;++d){if(!(cells[n].links[searchSize]&(1u<<d)))continue;uint16_t q=uint16_t(neighbour(n,d));if(a.ban!=None&&q!=searchGoal&&q!=searchStart&&std::abs(int(q%Side)-int(a.ban%Side))<2&&std::abs(int(q/Side)-int(a.ban/Side))<2)continue;touch(q);if(closed[q])continue;float candidate=costs[n]+(d<4?1.f:1.41421356f)+std::abs(cells[q].height-cells[n].height)*.08f;if(candidate<costs[q]){costs[q]=candidate;parents[q]=n;push(q);}}
  }
  if(owner>=0&&heap.empty())finish(a,false);
  maxExpanded=std::max(maxExpanded,lastExpanded);
 }
 size_t bytes()const{return cells.capacity()*sizeof(Cell)+costs.capacity()*sizeof(float)+(parents.capacity()+stamps.capacity()+positions.capacity()+heap.capacity()+trace.capacity())*sizeof(uint16_t)+closed.capacity();}
};
