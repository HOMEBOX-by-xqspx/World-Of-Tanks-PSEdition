#pragma once
#include "Terrain.hpp"
#include "TankMesh.hpp"
#include <vector>
#include <cstdint>
struct V3 {float x,y,z; float u=0,v=0;};
struct Texture {int w=0,h=0; std::vector<unsigned char> rgb; bool load(const std::string&); uint32_t sample(float,float,bool) const;};
class Preview {
 Terrain terrain; TankMesh tank;
 struct Tri {V3 a,b,c; uint32_t color; int tex;};
 std::vector<Tri> ground;
 std::vector<Texture> textures;
 std::vector<float> depth;
 V3 eye,forward,right,up;
 bool drawingGround=false;
 float shadowCos=1.f, shadowSin=0.f;
 void triangle(V3 a,V3 b,V3 c,uint32_t color,int tex);
 void raster(V3 a,V3 b,V3 c,uint32_t color,int tex);
public:
 #ifdef WOT_PS3_PREVIEW
 enum { W=480,H=270 };
#else
 enum { W=960,H=540 };
#endif
 std::vector<uint32_t> pixels;
 float x=0,z=0,yaw=0,turret=0,pitch=0;
 bool load(const std::string& dir);
 void step(float move,float turn,float aim,float elevation,float dt);
 void render();
};
