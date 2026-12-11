#include "Terrain.hpp"
#include <iostream>
int main(int argc,char** argv){Terrain t;if(argc!=2||!t.load(argv[1])){std::cerr<<"Invalid terrain\n";return 1;}std::cout<<"Tiles: "<<t.count()<<"\n";float y;if(t.height(0,0,y))std::cout<<"Origin height: "<<y<<" m\n";return 0;}
