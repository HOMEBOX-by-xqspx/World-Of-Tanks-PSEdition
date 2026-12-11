#include "RsxScene.hpp"
#include <iostream>
#include <cmath>
int main(int argc,char** argv){if(argc!=2)return 2;RsxScene s;if(!s.load(argv[1])){std::cerr<<"Resource load failed\n";return 1;}size_t count=0,verts=0,tris=0;for(int f=0;f<20;f++){s.step(1,.3f,.5f,.1f,.016f);count=verts=tris=0;for(auto& b:s.batches){if(!s.visible(b))continue;auto m=s.matrix(b,16.f/9);for(float v:m.m)if(!std::isfinite(v))return 3;for(auto i:b.indices)if(i>=b.vertices.size())return 4;count++;verts+=b.vertices.size();tris+=b.indices.size()/3;}}std::cout<<"batches="<<s.batches.size()<<" visible="<<count<<" vertices="<<verts<<" triangles="<<tris<<"\n";return 0;}
