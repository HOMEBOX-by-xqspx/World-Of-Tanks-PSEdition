#pragma once
#include <vector>
#include <string>
#include <cstdint>
struct TankVertex {float x,y,z,u,v;};
struct TankPart {std::string name,texture; uint32_t material; float pivot[3]; std::vector<TankVertex> vertices; std::vector<uint16_t> indices;};
class TankMesh {public: std::vector<TankPart> parts; bool load(const std::string& path); private: bool loadInternal(const std::string& path,bool references);};
