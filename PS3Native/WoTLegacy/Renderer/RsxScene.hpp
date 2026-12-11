#pragma once
#include "Terrain.hpp"
#include "TankMesh.hpp"
#include "TankPhysics23.hpp"
#include "Controls312.hpp"
#include "PerfBounds241.hpp"
#include <vector>
#include <string>
#include <cstdint>
#include <functional>
using LoadProgress30=std::function<void(unsigned,unsigned)>;
struct RVec { float x,y,z; };
struct RMat { float m[16]; };
struct RBatch { std::vector<TankVertex> vertices; std::vector<uint16_t> indices; std::string texture; int kind=0; RVec pivot{0,0,0}; int tx=0,tz=0; bool suspended=false,track=false; const VehicleSpec320* tankSpec=nullptr; Bounds241 bounds; };
using UploadBatch364=std::function<bool(RBatch&,size_t)>;
struct RsxScene {
 Terrain terrain; std::vector<RBatch> batches; RVec turretPivot{0,0,0};
 float x=0,z=0,yaw=0,turret=0,pitch=0;
 CollisionWorld23 collision; TankPhysics23 body; bool physics=false; bool sniper=false;
 Controls312 controls;const VehicleSpec320* vehicle=nullptr;
 struct ModelCache {const VehicleSpec320* spec=nullptr;std::vector<size_t> parts;size_t barrel=0;RVec tip{};bool gun=false;};
 std::vector<ModelCache> modelCache;
 std::vector<size_t> worldOrder;
 void rebuildModelCache();
 const std::vector<size_t>& modelParts(const VehicleSpec320* spec)const{for(const auto& m:modelCache)if(m.spec==spec)return m.parts;static const std::vector<size_t> empty;return empty;}
 bool observing=false;RVec observer{0,0,0};float observerHeading=0,observerPitch=0;
 RVec cameraOrigin()const{return observing?observer:RVec{x,body.y,z};}
 float cameraX()const{return observing?observer.x:x;}
 float cameraZ()const{return observing?observer.z:z;}
 bool enablePhysics(const std::string& dir);
 bool load(const std::string& dir,const LoadProgress30& progress={},const VehicleSpec320* selected=nullptr,const UploadBatch364& uploadWorld={});
 bool addTankModels(const std::string& dir,const std::vector<const VehicleSpec320*>& models);
 void step(float move,float turn,float aim,float elevation,float dt);
 void updateCamera312(float dt){if(controls.enabled&&!sniper){float h=0;if(!physics)terrain.height(x,z,h);float y=observing?observer.y:physics?body.y:h+.08f;float cx=cameraX(),cz=cameraZ(),heading=observing?observerHeading:yaw+turret,cp=observing?observerPitch:pitch;controls.updateCamera(cx,cz,y,heading,cp,dt,[this](float a,float b,float& height){return renderHeight(a,b,height);});
#if WOT_BLOCK316
  float focus=y+1.7f+cp*1.5f;float distance=9*collision.cameraFraction(cx,focus,cz,cx-9*std::sin(heading),y+4.5f+controls.cameraLift,cz-9*std::cos(heading));distance=std::max(.5f,distance);controls.cameraDistance=distance<controls.cameraDistance?distance:std::min(distance,controls.cameraDistance+Controls312::frameDt(dt)*6.f);
#endif
 }}
 bool renderHeight(float x,float z,float& h) const;
 bool visible(const RBatch& b) const;
 RMat tankModel(const RBatch& b,const TankPhysics23& tank,float aim,float elevation) const;
 bool tankMuzzle(const TankPhysics23& tank,float aim,float elevation,RVec& point,RVec& direction) const;
 bool muzzle(RVec& point,RVec& direction) const;
 RMat matrix(const RBatch& b,float aspect) const;
};
