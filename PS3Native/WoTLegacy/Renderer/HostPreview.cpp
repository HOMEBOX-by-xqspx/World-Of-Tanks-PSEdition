#include "Preview.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){if(argc!=3){std::cerr<<"Usage: preview runtime_dir output.ppm\n";return 2;}Preview p;if(!p.load(argv[1])){std::cerr<<"Invalid runtime resources\n";return 1;}p.render();std::ofstream f(argv[2],std::ios::binary);f<<"P6\n"<<Preview::W<<" "<<Preview::H<<"\n255\n";for(auto c:p.pixels){char b[3]={char(c>>16),char(c>>8),char(c)};f.write(b,3);}return f?0:1;}
