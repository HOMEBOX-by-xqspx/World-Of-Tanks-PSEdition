#pragma once
#include <vector>
#include <cstring>
#include <cstddef>
inline bool validPacked242(const std::vector<unsigned char>& b,unsigned w,unsigned h){
 if(w!=h||(w!=128&&w!=256&&w!=512))return false;
 return b.size()==8+std::size_t(w)*h*4&&std::memcmp(b.data(),"HBAR",4)==0&&unsigned(b[4]*256+b[5])==w&&unsigned(b[6]*256+b[7])==h;
}
