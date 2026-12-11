#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstddef>
struct FrameStats244 {
 std::vector<double> samples;
 unsigned over34=0,over50=0;
 FrameStats244(){samples.reserve(512);}
 void add(double ms){if(!std::isfinite(ms)||ms<0)return;samples.push_back(ms);if(ms>34)++over34;if(ms>50)++over50;}
 double percentile(double p){if(samples.empty())return 0;std::sort(samples.begin(),samples.end());p=std::max(0.,std::min(1.,p));size_t i=size_t(std::ceil(p*samples.size()));return samples[i?i-1:0];}
 double maximum()const{return samples.empty()?0:*std::max_element(samples.begin(),samples.end());}
 void clear(){samples.clear();over34=over50=0;}
};
struct TextureState244 {
 const void* image=nullptr;unsigned wrap=0;
 bool needsBind(const void* next,unsigned mode){if(image==next&&wrap==mode)return false;image=next;wrap=mode;return true;}
};
