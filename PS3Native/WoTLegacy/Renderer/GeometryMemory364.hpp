#pragma once
#include "RsxScene.hpp"

struct GeometryMemory364 {
 static size_t bytes(const RBatch& b){return b.vertices.capacity()*sizeof(TankVertex)+b.indices.capacity()*sizeof(uint16_t);}
 static size_t bytes(const RsxScene& scene){size_t total=0;for(const auto& b:scene.batches)total+=bytes(b);return total;}
 template<class Spans> static std::vector<unsigned char> retainedIndices(size_t batches,const Spans& spans){
  std::vector<unsigned char> keep(batches,0);for(const auto& s:spans)if(s.batch<batches)keep[s.batch]=1;return keep;
 }
 // Called only after GPU copies, outline construction and muzzle cache creation.
 // Turret/gun vertices are still required by exact falling-debris ground support.
 // Damage spans must retain their original CPU indices for subsequent restores.
 static size_t release(RBatch& b,bool keepIndices){
  const size_t before=bytes(b);
  if(b.kind!=2&&b.kind!=3)std::vector<TankVertex>().swap(b.vertices);
  if(!keepIndices)std::vector<uint16_t>().swap(b.indices);
  return before-bytes(b);
 }
};
