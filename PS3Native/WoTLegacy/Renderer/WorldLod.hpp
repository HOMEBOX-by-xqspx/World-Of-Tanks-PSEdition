#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cstdint>
struct LodTile {std::string key; int x,z;};
struct LodRequest {std::string key;int size;};
inline std::vector<LodRequest> planLod(const std::vector<LodTile>& tiles,float x,float z){
 auto order=tiles;auto dist=[&](const LodTile& t){float dx=t.x*100+50-x,dz=t.z*100+50-z;return dx*dx+dz*dz;};
 std::sort(order.begin(),order.end(),[&](const LodTile&a,const LodTile&b){float da=dist(a),db=dist(b);return da==db?a.key<b.key:da<db;});
 std::vector<LodRequest> out;for(size_t i=0;i<order.size()&&i<49;i++)out.push_back({order[i].key,i<9?512:i<25?256:128});return out;
}
// 2x2-cell blocks: coarse interior, retain each boundary vertex for crack-free joins.
inline std::vector<uint16_t> farTerrainIndices(){std::vector<uint16_t> out;auto at=[](int x,int z){return uint16_t(z*17+x);};for(int z=0;z<16;z+=2)for(int x=0;x<16;x+=2){
 auto a=at(x,z),b=at(x+2,z),c=at(x,z+2),d=at(x+2,z+2);
 if(x&&z&&x!=14&&z!=14){out.insert(out.end(),{a,c,b,b,c,d});continue;}
 std::vector<uint16_t> ring{a};if(x==0)ring.push_back(at(x,z+1));ring.push_back(c);if(z==14)ring.push_back(at(x+1,z+2));ring.push_back(d);if(x==14)ring.push_back(at(x+2,z+1));ring.push_back(b);if(z==0)ring.push_back(at(x+1,z));auto mid=at(x+1,z+1);for(size_t i=0;i<ring.size();i++)out.insert(out.end(),{mid,ring[i],ring[(i+1)%ring.size()]});
 }return out;}
