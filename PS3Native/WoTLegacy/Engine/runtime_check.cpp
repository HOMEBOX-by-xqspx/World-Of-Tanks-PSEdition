#include "Terrain.hpp"
#include "TankMesh.hpp"
#include <iostream>
int main(int argc,char** argv){if(argc!=3){std::cerr<<"Usage: runtime_check map.hbw tank.hbm\n";return 2;}Terrain t;TankMesh m;if(!t.load(argv[1])||!m.load(argv[2])){std::cerr<<"Invalid resource\n";return 1;}size_t v=0,i=0;for(const auto& p:m.parts){v+=p.vertices.size();i+=p.indices.size();}float y;std::cout<<"Tiles: "<<t.count()<<" Parts: "<<m.parts.size()<<" Vertices: "<<v<<" Triangles: "<<i/3<<"\n";if(t.height(0,0,y))std::cout<<"Height at origin: "<<y<<" m\n";return 0;}
