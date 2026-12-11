#pragma once
#include "RsxScene.hpp"
#include <array>
#include <algorithm>

// Weld UV seams for smooth expansion normals. Runs once on shared tank meshes at load.
struct Outline316 {
 struct Workspace {
  struct Entry {std::array<int,3> key;unsigned vertex;};
  std::vector<Entry> order;std::vector<unsigned> weld;std::vector<RVec> result;
  size_t bytes()const{return order.capacity()*sizeof(Entry)+weld.capacity()*sizeof(unsigned)+result.capacity()*sizeof(RVec);}
 };
 static const std::vector<RVec>& normals(const RBatch& b,Workspace& workspace){
  using Key=std::array<int,3>;
  auto key=[](const TankVertex& p){return Key{{int(std::lround(p.x*10000)),int(std::lround(p.y*10000)),int(std::lround(p.z*10000))}};};
  auto& order=workspace.order;auto& weld=workspace.weld;auto& result=workspace.result;
  order.resize(b.vertices.size());weld.resize(b.vertices.size());result.assign(b.vertices.size(),RVec{});
  for(unsigned i=0;i<order.size();++i)order[i]={key(b.vertices[i]),i};
  std::sort(order.begin(),order.end(),[](const Workspace::Entry& a,const Workspace::Entry& c){return a.key<c.key;});
  unsigned representative=0;for(size_t i=0;i<order.size();++i){if(!i||order[i].key!=order[i-1].key)representative=order[i].vertex;weld[order[i].vertex]=representative;}
  double volume=0;
  for(size_t i=0;i+2<b.indices.size();i+=3){const auto& a=b.vertices[b.indices[i]];const auto& c=b.vertices[b.indices[i+1]];const auto& d=b.vertices[b.indices[i+2]];
   RVec u{c.x-a.x,c.y-a.y,c.z-a.z},v{d.x-a.x,d.y-a.y,d.z-a.z},n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
   volume+=double(a.x)*n.x+double(a.y)*n.y+double(a.z)*n.z;
   for(unsigned j=0;j<3;++j){auto& s=result[weld[b.indices[i+j]]];s.x+=n.x;s.y+=n.y;s.z+=n.z;}
  }
  float sign=volume<0?-1.f:1.f;
  for(size_t i=0;i<result.size();++i)if(weld[i]==i){auto& n=result[i];float length=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);if(length<1e-7f)n={0,1,0};else n={n.x*sign/length,n.y*sign/length,n.z*sign/length};}
  for(size_t i=0;i<result.size();++i)result[i]=result[weld[i]];
  return result;
 }
 static std::vector<RVec> normals(const RBatch& b){Workspace workspace;normals(b,workspace);return std::move(workspace.result);}
};
