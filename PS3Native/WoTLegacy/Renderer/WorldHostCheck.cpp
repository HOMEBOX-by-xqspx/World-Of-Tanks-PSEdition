#include "RsxScene.hpp"
#include "WorldLod.hpp"
#include <iostream>
#include <set>
#include <array>
#include <cstdlib>
int main(int argc,char** argv){if(argc!=2)return 1;
 std::vector<LodTile> tiles;for(int z=-5;z<5;z++)for(int x=-5;x<5;x++)tiles.push_back({std::to_string(x)+":"+std::to_string(z),x,z});
 for(auto pos: {std::pair<float,float>{0,0},{-499,-499},{499,499},{-350,123}}){auto req=planLod(tiles,pos.first,pos.second);int a=0,b=0,c=0;std::set<std::string> keys;for(auto& r:req){a+=r.size==512;b+=r.size==256;c+=r.size==128;keys.insert(r.key);}if(a!=9||b!=16||c!=24||keys.size()!=49)return 2;}
 auto ix=farTerrainIndices();int area=0;std::set<std::pair<int,int>> edges;for(size_t i=0;i<ix.size();i+=3){int a=ix[i],b=ix[i+1],c=ix[i+2];if(a>288||b>288||c>288)return 3;int cross=(b%17-a%17)*(c/17-a/17)-(c%17-a%17)*(b/17-a/17);if(cross>=0)return 4;area-=cross;for(auto v:{a,b,c})if(v%17==0||v%17==16||v/17==0||v/17==16)edges.insert({v%17,v/17});}if(area!=512||edges.size()!=64)return 5;
 RsxScene scene;if(!scene.load(argv[1]))return 6;int env=0;for(auto& b:scene.batches)if(b.kind>=4){++env;for(auto i:b.indices)if(i>=b.vertices.size())return 7;}for(int i=0;i<120;i++)scene.step(1,0,.3f,0,1.f/60);float h;if(!scene.renderHeight(scene.x,scene.z,h))return 8;std::cout<<"LOD slots 9/16/24; coarse triangles "<<ix.size()/3<<"; boundary vertices "<<edges.size()<<"; environment batches "<<env<<"; position "<<scene.x<<","<<scene.z<<"\n";return 0;}
