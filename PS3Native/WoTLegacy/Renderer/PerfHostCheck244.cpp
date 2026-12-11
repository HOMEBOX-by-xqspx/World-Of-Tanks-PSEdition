#include "Perf244.hpp"
#include <cassert>
#include <limits>
#include <iostream>
int main(){FrameStats244 f;assert(f.maximum()==0&&f.percentile(.95)==0);for(int i=1;i<=100;++i)f.add(i);assert(f.percentile(.95)==95&&f.percentile(.99)==99&&f.maximum()==100&&f.over34==66&&f.over50==50);f.add(-1);f.add(std::numeric_limits<double>::infinity());assert(f.samples.size()==100);f.clear();assert(f.samples.empty()&&f.over34==0&&f.over50==0);for(int i=0;i<300;++i)f.add(16.7);f.add(53);assert(f.percentile(.95)==16.7&&f.maximum()==53&&f.over50==1);int a=0,b=0;TextureState244 state;assert(state.needsBind(&a,1));assert(!state.needsBind(&a,1));assert(state.needsBind(&a,2));assert(state.needsBind(&b,2));assert(!state.needsBind(&b,2));assert(state.needsBind(&a,2));TextureState244 nextFrame;assert(nextFrame.needsBind(&a,2));std::cout<<"FrameStats244 and TextureState244 checks passed\n";}
