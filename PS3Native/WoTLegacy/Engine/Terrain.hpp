#pragma once
#include <map>
#include <array>
#include <utility>
#include <string>
#include <cstdint>
class Terrain {
public:
 bool load(const std::string& path);
 bool height(float x,float z,float& y) const;
 size_t count() const {return tiles.size();}
 const std::map<std::pair<int,int>,std::array<int32_t,1089> >& data() const {return tiles;}
private:
 std::map<std::pair<int,int>,std::array<int32_t,1089>> tiles;
};
