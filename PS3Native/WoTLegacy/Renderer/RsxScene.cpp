#include "RsxScene.hpp"
#include "Environment22.hpp"
#include "Water361.hpp"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <utility>
static RVec sub(RVec a,RVec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static float dot(RVec a,RVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static RVec cross(RVec a,RVec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static RVec norm(RVec a){float s=1/std::sqrt(dot(a,a));return {a.x*s,a.y*s,a.z*s};}
static RMat identity(){return {{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};}
static RMat mul(RMat a,RMat b){RMat c{};for(int i=0;i<4;i++)for(int j=0;j<4;j++)for(int k=0;k<4;k++)c.m[i*4+j]+=a.m[i*4+k]*b.m[k*4+j];return c;}
static RMat tr(RVec p){auto m=identity();m.m[3]=p.x;m.m[7]=p.y;m.m[11]=p.z;return m;}
static RMat ry(float a){auto m=identity();float c=std::cos(a),s=std::sin(a);m.m[0]=c;m.m[2]=s;m.m[8]=-s;m.m[10]=c;return m;}
static RMat rx(float a){auto m=identity();float c=std::cos(a),s=std::sin(a);m.m[5]=c;m.m[6]=-s;m.m[9]=s;m.m[10]=c;return m;}
static RMat rz(float a){auto m=identity();float c=std::cos(a),s=std::sin(a);m.m[0]=c;m.m[1]=-s;m.m[4]=s;m.m[5]=c;return m;}
bool RsxScene::enablePhysics(const std::string& dir){if(!collision.load(dir+"/collision23.hcl"))return false;auto h=[this](float x,float z,float& y){return renderHeight(x,z,y);};if(!body.spawn(h,collision))return false;physics=true;x=body.x;z=body.z;yaw=body.yaw;return true;}
bool RsxScene::load(const std::string& dir,const LoadProgress30& progress,const VehicleSpec320* selected,const UploadBatch364& uploadWorld){vehicle=selected;body.spec=selected;Terrain t;TankMesh tank;if(!t.load(dir+"/murovanka.hbw")||!tank.load(dir+"/"+(selected?selected->mesh:"is.hbm")))return false;float h;if(!t.height(0,0,h))return false;std::vector<RBatch> result;RVec tp{};
 for(const auto& tile:t.data()){RBatch b;b.tx=tile.first.first;b.tz=tile.first.second;char name[32];std::snprintf(name,sizeof name,"%04x%04xo.hbtx",unsigned(b.tx)&65535,unsigned(b.tz)&65535);b.texture=name;
 for(int j=0;j<33;j+=2)for(int i=0;i<33;i+=2)b.vertices.push_back({b.tx*100+i*3.125f,tile.second[j*33+i]*.001f,b.tz*100+j*3.125f,i/32.f,j/32.f});
 for(int j=0;j<16;j++){for(int i=0;i<16;i++){uint16_t a=j*17+i,c=a+17; b.indices.insert(b.indices.end(),{a,c,uint16_t(a+1),uint16_t(a+1),c,uint16_t(c+1)});}}
 result.push_back(std::move(b));}
 for(auto& p:tank.parts){RBatch b;b.tankSpec=selected;b.kind=p.name.find("Gun")==0?3:p.name.find("Turret")==0?2:1;b.pivot={p.pivot[0],p.pivot[1],p.pivot[2]};if(b.kind==2)tp=b.pivot;b.suspended=p.name.find("Hull")==0;b.track=p.material!=0;b.texture=p.texture.empty()?(p.material?"KV_track.hbtx":"IS.hbtx"):p.texture;b.vertices=std::move(p.vertices);for(auto& v:b.vertices)v.v=1-v.v;b.indices=std::move(p.indices);result.push_back(std::move(b));}
 if(!loadEnvironment22(dir+"/environment.hbe",result,progress,uploadWorld))return false;
 if(WOT_BLOCK316&&!appendWater361(dir,result))return false;
 terrain=std::move(t);batches.swap(result);turretPivot=selected?RVec{selected->turretX,selected->turretY,selected->turretZ}:tp;x=z=yaw=turret=pitch=0;rebuildModelCache();return true;}
bool RsxScene::addTankModels(const std::string& dir,const std::vector<const VehicleSpec320*>& models){
 std::vector<const VehicleSpec320*> loaded{vehicle};
 for(auto* spec:models){if(std::find(loaded.begin(),loaded.end(),spec)!=loaded.end())continue;TankMesh mesh;if(!mesh.load(dir+"/"+spec->mesh))return false;
  for(auto& p:mesh.parts){RBatch b;b.tankSpec=spec;b.kind=p.name.find("Gun")==0?3:p.name.find("Turret")==0?2:1;b.pivot={p.pivot[0],p.pivot[1],p.pivot[2]};b.suspended=p.name.find("Hull")==0;b.track=p.material!=0;b.texture=p.texture;b.vertices=std::move(p.vertices);for(auto& v:b.vertices)v.v=1-v.v;b.indices=std::move(p.indices);batches.push_back(std::move(b));}loaded.push_back(spec);
 }
 rebuildModelCache();return true;
}
void RsxScene::step(float move,float turn,float aim,float elevation,float dt){dt=std::max(0.f,std::min(dt,.1f));if(controls.enabled){auto input=controls.filter(turn,aim,elevation,dt);turn=input.turn;aim=input.aim*controls.yawRate;elevation=input.elevation*controls.pitchRate;}
 const float lo=controls.enabled?controls.minPitch:-.3f,hi=controls.enabled?controls.maxPitch:.5f;
 if(physics){body.step([this](float x,float z,float& y){return renderHeight(x,z,y);},collision,move,turn,dt);x=body.x;z=body.z;yaw=body.yaw;turret=vehicle&&vehicle->yawMax-vehicle->yawMin<6.28f?std::clamp(turret+aim*dt,vehicle->yawMin,vehicle->yawMax):std::remainder(turret+aim*dt,6.2831853f);pitch=std::max(lo,std::min(hi,pitch+elevation*dt));if(controls.enabled&&((pitch<=lo&&elevation<0)||(pitch>=hi&&elevation>0)))controls.vertical=0;return;}yaw=std::remainder(yaw+turn*dt*1.2f,6.2831853f);turret=vehicle&&vehicle->yawMax-vehicle->yawMin<6.28f?std::clamp(turret+aim*dt,vehicle->yawMin,vehicle->yawMax):std::remainder(turret+aim*dt,6.2831853f);pitch=std::max(lo,std::min(hi,pitch+elevation*dt));float nx=x+std::sin(yaw)*move*dt*10,nz=z+std::cos(yaw)*move*dt*10,h;if(terrain.height(nx,nz,h)){x=nx;z=nz;}if(controls.enabled&&((pitch<=lo&&elevation<0)||(pitch>=hi&&elevation>0)))controls.vertical=0;}
bool RsxScene::visible(const RBatch& b)const{if((b.kind>=1&&b.kind<=3)||b.kind==6||b.kind==8)return true;
 float dx=(b.bounds.valid?b.bounds.center[0]:b.tx*100+50)-cameraX(),dz=(b.bounds.valid?b.bounds.center[2]:b.tz*100+50)-cameraZ();
 float limit=b.kind==0?800.f:b.kind==11?900.f:b.kind==7?85.f:(b.kind==5||b.kind==10)?400.f:350.f;
 if(b.kind==4&&b.bounds.valid){limit=b.bounds.extent[1]>=20.f?700.f:350.f;}
 float radius=b.bounds.valid?std::hypot(b.bounds.extent[0],b.bounds.extent[2]):70.711f;limit+=radius;
 return dx*dx+dz*dz<=limit*limit;
}
RMat RsxScene::matrix(const RBatch& b,float aspect)const{float h=0;terrain.height(x,z,h);RVec o=observing?observer:RVec{x,physics?body.y:h+.08f,z};float heading=observing?observerHeading:yaw+turret;float cp=observing?observerPitch:pitch;float distance=WOT_BLOCK316&&controls.enabled?controls.cameraDistance:9.f;float focus=o.y+1.7f+cp*1.5f;float s=std::sin(heading),c=std::cos(heading);RVec eye{o.x-distance*s,focus+(o.y+4.5f+(controls.enabled?controls.cameraLift:0.f)-focus)*(distance/9.f),o.z-distance*c};RVec f=norm(sub({o.x,o.y+1.7f+cp*1.5f,o.z},eye));if(sniper){RVec mp{},md{};if(muzzle(mp,md)){eye={mp.x+md.x*.20f,mp.y+md.y*.20f,mp.z+md.z*.20f};f=norm(md);}}RVec r=norm(cross({0,1,0},f)),u=cross(f,r);RMat view{{r.x,r.y,r.z,-dot(r,eye),u.x,u.y,u.z,-dot(u,eye),f.x,f.y,f.z,-dot(f,eye),0,0,0,1}};
 float near=.25f,far=1000.f,k=sniper?4.4f:420.f/270.f;RMat proj{{k/aspect,0,0,0,0,k,0,0,0,0,(far+near)/(far-near),-2*far*near/(far-near),0,0,1,0}};
 RMat model=identity();if(b.kind==6)model=tr(o);if(b.kind>=1&&b.kind<=3){TankPhysics23 tank=body;if(!physics){tank.x=x;tank.z=z;tank.y=h+.08f;tank.yaw=yaw;tank.tilt=tank.roll=0;}model=tankModel(b,tank,turret,pitch);}return mul(mul(proj,view),model);}
RMat RsxScene::tankModel(const RBatch& b,const TankPhysics23& tank,float aim,float elevation)const{
 RMat model=tr(b.pivot);if(b.kind==3){model=mul(model,rx(-elevation));if(WOT_BLOCK316)model=mul(model,tr({0,0,-tank.recoil}));}if(b.kind>=2){RVec t=tank.spec?RVec{tank.spec->turretX,tank.spec->turretY,tank.spec->turretZ}:turretPivot;model=mul(mul(mul(tr(t),ry(aim)),tr({-t.x,-t.y,-t.z})),model);}
 RMat hull=mul(mul(ry(tank.yaw),rx(tank.tilt)),rz(tank.roll));
 if(WOT_BLOCK316&&(b.suspended||b.kind>=2)){auto swing=mul(mul(mul(tr({0,tank.spec?tank.spec->hullY:.9f,0}),rx(tank.swingPitch)),rz(tank.swingRoll)),tr({0,tank.spec?-tank.spec->hullY:-.9f,0}));model=mul(swing,model);}
 return mul(mul(tr({tank.x,tank.y,tank.z}),hull),model);
}

bool RsxScene::renderHeight(float x,float z,float& h)const{int tx=int(std::floor(x/100)),tz=int(std::floor(z/100));auto it=terrain.data().find({tx,tz});if(it==terrain.data().end()){for(int dz=0;dz<=1&&it==terrain.data().end();++dz)for(int dx=0;dx<=1&&it==terrain.data().end();++dx){if((dx&&x!=tx*100)||(dz&&z!=tz*100))continue;it=terrain.data().find({tx-dx,tz-dz});}if(it==terrain.data().end())return false;}tx=it->first.first;tz=it->first.second;float X=(x-tx*100)/6.25f,Z=(z-tz*100)/6.25f;int i=std::min(15,int(X)),j=std::min(15,int(Z));float u=X-i,v=Z-j;const auto& q=it->second;float a=q[j*2*33+i*2]*.001f,b=q[j*2*33+i*2+2]*.001f,c=q[(j*2+2)*33+i*2]*.001f,d=q[(j*2+2)*33+i*2+2]*.001f;h=u+v<=1?a+(b-a)*u+(c-a)*v:d+(c-d)*(1-u)+(b-d)*(1-v);return true;}

void RsxScene::rebuildModelCache(){
 modelCache.clear();worldOrder.clear();worldOrder.reserve(batches.size());for(size_t j=0;j<batches.size();++j)worldOrder.push_back(j);
 std::stable_sort(worldOrder.begin(),worldOrder.end(),[&](size_t a,size_t b){return batches[a].texture<batches[b].texture;});
 for(auto& batch:batches)if(!batch.vertices.empty())batch.bounds=Bounds241::from(batch.vertices);
 for(size_t j=0;j<batches.size();++j){const auto& b=batches[j];if(b.kind<1||b.kind>3)continue;auto it=std::find_if(modelCache.begin(),modelCache.end(),[&](const ModelCache& m){return m.spec==b.tankSpec;});if(it==modelCache.end()){modelCache.push_back(ModelCache{});it=modelCache.end()-1;it->spec=b.tankSpec;}it->parts.push_back(j);}
 for(auto& model:modelCache){float lo=1e9f,hi=-1e9f;for(size_t j:model.parts)if(batches[j].kind==3)for(const auto& v:batches[j].vertices){lo=std::min(lo,v.z);if(v.z>hi){hi=v.z;model.barrel=j;}}
  if(hi-lo<.01f)continue;
  float sx=0,sy=0;unsigned count=0;for(size_t j:model.parts)if(batches[j].kind==3)for(const auto& v:batches[j].vertices)if(v.z>=hi-.1f){sx+=v.x;sy+=v.y;++count;}
  if(count){model.tip={sx/count,sy/count,hi+.18f};model.gun=true;}
 }
}
bool RsxScene::tankMuzzle(const TankPhysics23& tank,float aim,float elevation,RVec& point,RVec& direction)const{
 for(const auto& cached:modelCache)if(cached.spec==tank.spec){if(!cached.gun)return false;auto m=tankModel(batches[cached.barrel],tank,aim,elevation);direction=norm({m.m[2],m.m[6],m.m[10]});const auto& p=cached.tip;point={m.m[0]*p.x+m.m[1]*p.y+m.m[2]*p.z+m.m[3],m.m[4]*p.x+m.m[5]*p.y+m.m[6]*p.z+m.m[7],m.m[8]*p.x+m.m[9]*p.y+m.m[10]*p.z+m.m[11]};return true;}

 const RBatch* barrel=nullptr;float lo=1e9f,hi=-1e9f;
 for(const auto& b:batches)if(b.kind==3&&b.tankSpec==tank.spec)for(const auto& v:b.vertices){lo=std::min(lo,v.z);if(v.z>hi){hi=v.z;barrel=&b;}}
 if(!barrel||hi-lo<.01f)return false;
 float sx=0,sy=0;unsigned n=0;for(const auto& b:batches)if(b.kind==3&&b.tankSpec==tank.spec)for(const auto& v:b.vertices)if(v.z>=hi-.10f){sx+=v.x;sy+=v.y;++n;}
 if(!n)return false;
 auto model=tankModel(*barrel,tank,aim,elevation);direction=norm({model.m[2],model.m[6],model.m[10]});RVec local{sx/n,sy/n,hi+.18f};
 point={model.m[0]*local.x+model.m[1]*local.y+model.m[2]*local.z+model.m[3],model.m[4]*local.x+model.m[5]*local.y+model.m[6]*local.z+model.m[7],model.m[8]*local.x+model.m[9]*local.y+model.m[10]*local.z+model.m[11]};return true;
}

bool RsxScene::muzzle(RVec& point,RVec& direction)const{TankPhysics23 tank=body;if(!physics){float h=0;terrain.height(x,z,h);tank.x=x;tank.z=z;tank.y=h+.08f;tank.yaw=yaw;tank.tilt=tank.roll=0;}return tankMuzzle(tank,turret,pitch,point,direction);}
