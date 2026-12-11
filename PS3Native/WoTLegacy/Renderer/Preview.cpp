#include "Preview.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <cstdio>
bool Texture::load(const std::string& path){std::ifstream f(path,std::ios::binary); unsigned char b[8]; if(!f.read((char*)b,8)||b[0]!=72||b[1]!=66||b[2]!=84||b[3]!=88)return false; w=b[4]*256+b[5];h=b[6]*256+b[7];if(w<1||h<1||w>1024||h>1024)return false;rgb.resize(w*h*3);if(!f.read((char*)rgb.data(),rgb.size())){rgb.clear();return false;}return true;}
uint32_t Texture::sample(float u,float v,bool repeat) const {
 if(rgb.empty())return 0xffffff;
 if(repeat){u-=std::floor(u);v-=std::floor(v);}else{u=std::max(0.f,std::min(1.f,u));v=std::max(0.f,std::min(1.f,v));}
 const float fx=u*w-.5f, fy=v*h-.5f;
 const int x0=int(std::floor(fx)),y0=int(std::floor(fy));
 const float ax=fx-x0,ay=fy-y0;
 auto idx=[&](int x,int n){return repeat?(x+n)%n:std::max(0,std::min(n-1,x));};
 const size_t i00=(idx(y0,h)*w+idx(x0,w))*3,i10=(idx(y0,h)*w+idx(x0+1,w))*3,
 i01=(idx(y0+1,h)*w+idx(x0,w))*3,i11=(idx(y0+1,h)*w+idx(x0+1,w))*3;
 uint32_t result=0;
 for(int c=0;c<3;++c){float top=rgb[i00+c]+ax*(int(rgb[i10+c])-int(rgb[i00+c]));float bottom=rgb[i01+c]+ax*(int(rgb[i11+c])-int(rgb[i01+c]));result=(result<<8)|uint32_t(top+ay*(bottom-top)+.5f);}
 return result;
}
static uint32_t scaleColor(uint32_t c,float s){return (uint32_t(std::min(255.f,float((c>>16)&255)*s))<<16)|(uint32_t(std::min(255.f,float((c>>8)&255)*s))<<8)|uint32_t(std::min(255.f,float(c&255)*s));}
static uint32_t tint(uint32_t a,uint32_t b){return (((a>>16&255)*(b>>16&255)/255)<<16)|(((a>>8&255)*(b>>8&255)/255)<<8)|((a&255)*(b&255)/255);}
static V3 add(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 mul(V3 a,float s){return {a.x*s,a.y*s,a.z*s};}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V3 norm(V3 a){return mul(a,1/std::sqrt(std::max(1e-12f,dot(a,a))));}
static V3 ry(V3 a,float t){return {a.x*std::cos(t)+a.z*std::sin(t),a.y,a.z*std::cos(t)-a.x*std::sin(t)};}
static V3 rx(V3 a,float t){return {a.x,a.y*std::cos(t)-a.z*std::sin(t),a.y*std::sin(t)+a.z*std::cos(t)};}
static uint32_t shade(V3 a,V3 b,V3 c,uint32_t base){float k=.78f+.32f*std::abs(dot(norm(cross(sub(b,a),sub(c,a))),norm({-.4f,1,.3f})));return scaleColor(base,k);}
bool Preview::load(const std::string& dir){if(!terrain.load(dir+"/murovanka.hbw")||!tank.load(dir+"/is.hbm"))return false;ground.clear();textures.clear();textures.resize(2);textures[0].load(dir+"/IS.hbtx");textures[1].load(dir+"/KV_track.hbtx");for(const auto& tile:terrain.data()){const auto& g=tile.second; char name[32];std::snprintf(name,sizeof(name),"/%04x%04xo.hbtx",unsigned(tile.first.first)&65535,unsigned(tile.first.second)&65535); Texture t;int tex=-1;if(t.load(dir+name)){tex=int(textures.size());textures.push_back(std::move(t));}auto p=[&](int i,int j)->V3{return {tile.first.first*100+i*3.125f,g[j*33+i]*.001f,tile.first.second*100+j*3.125f,i/32.f,j/32.f};};for(int j=0;j<32;j+=2)for(int i=0;i<32;i+=2){V3 a=p(i,j),b=p(i+2,j),c=p(i,j+2),d=p(i+2,j+2);uint32_t base=tex>=0?0xffffff:0x82915c;ground.push_back({a,c,b,shade(a,c,b,base),tex});ground.push_back({b,c,d,shade(b,c,d,base),tex});}}float h;if(!terrain.height(x,z,h))return false;pixels.resize(W*H);depth.resize(W*H);return true;}
void Preview::step(float move,float turn,float aim,float elevation,float dt){dt=std::max(0.f,std::min(dt,.1f));yaw=std::remainder(yaw+turn*dt*1.2f,6.2831853f);turret=std::remainder(turret+aim*dt,6.2831853f);pitch=std::max(-.3f,std::min(.5f,pitch+elevation*dt));float nx=x+std::sin(yaw)*move*dt*10,nz=z+std::cos(yaw)*move*dt*10,h;if(terrain.height(nx,nz,h)){x=nx;z=nz;}}
void Preview::triangle(V3 a,V3 b,V3 c,uint32_t col,int tex){auto camera=[&](V3 v)->V3{V3 q=sub(v,eye);return {dot(q,right),dot(q,up),dot(q,forward),v.u,v.v};};V3 in[3]={camera(a),camera(b),camera(c)},out[4];int n=0;const float near=.25f;for(int i=0;i<3;i++){V3 p=in[i],q=in[(i+1)%3];bool ip=p.z>=near,iq=q.z>=near;if(ip)out[n++]=p;if(ip!=iq){float t=(near-p.z)/(q.z-p.z);V3 v=add(p,mul(sub(q,p),t));v.u=p.u+(q.u-p.u)*t;v.v=p.v+(q.v-p.v)*t;out[n++]=v;}}for(int i=1;i+1<n;i++)raster(out[0],out[i],out[i+1],col,tex);}
void Preview::raster(V3 a,V3 b,V3 c,uint32_t color,int tex){auto proj=[](V3 v)->V3{return {W*.5f+(H*210.f/270.f)*v.x/v.z,H*.5f-(H*210.f/270.f)*v.y/v.z,1/v.z,v.u/v.z,v.v/v.z};};a=proj(a);b=proj(b);c=proj(c);auto edge=[](V3 p,V3 q,float x,float y){return (q.x-p.x)*(y-p.y)-(q.y-p.y)*(x-p.x);};float area=edge(a,b,c.x,c.y);if(std::abs(area)<1e-5f)return;float minx=std::max(0.f,std::floor(std::min(a.x,std::min(b.x,c.x)))),maxx=std::min(float(W-1),std::ceil(std::max(a.x,std::max(b.x,c.x))));float miny=std::max(0.f,std::floor(std::min(a.y,std::min(b.y,c.y)))),maxy=std::min(float(H-1),std::ceil(std::max(a.y,std::max(b.y,c.y))));if(minx>maxx||miny>maxy)return;for(int j=int(miny);j<=int(maxy);j++)for(int i=int(minx);i<=int(maxx);i++){float u=edge(b,c,i+.5f,j+.5f)/area,v=edge(c,a,i+.5f,j+.5f)/area,w=1-u-v;if(u<0||v<0||w<0)continue;float d=u*a.z+v*b.z+w*c.z;int k=j*W+i;if(d>depth[k]){depth[k]=d;uint32_t shaded=tex>=0?tint(color,textures[tex].sample((u*a.u+v*b.u+w*c.u)/d,(u*a.v+v*b.v+w*c.v)/d,tex<2)):color;
 if(drawingGround){const float focal=H*210.f/270.f;float vx=(i+.5f-W*.5f)/focal/d,vy=(H*.5f-j-.5f)/focal/d;
 float dx=(eye.x-x)+right.x*vx+up.x*vy+forward.x/d,dz=(eye.z-z)+right.z*vx+up.z*vy+forward.z/d;
 if(std::abs(dx)<5&&std::abs(dz)<5){float lx=shadowCos*dx-shadowSin*dz,lz=shadowSin*dx+shadowCos*dz;float q=lx*lx/4.84f+lz*lz/16.f;float fade=std::max(0.f,std::min(1.f,(1.f-q)*2.f));shaded=scaleColor(shaded,1.f-.45f*fade);}}
 pixels[k]=shaded;}}}
void Preview::render(){for(int j=0;j<H;++j){float k=float(j)/(H-1);uint32_t sky=(uint32_t(95+90*k)<<16)|(uint32_t(151+55*k)<<8)|uint32_t(194+26*k);std::fill(pixels.begin()+j*W,pixels.begin()+(j+1)*W,sky);}std::fill(depth.begin(),depth.end(),0.f);float h=0;terrain.height(x,z,h);V3 origin={x,h+.08f,z};eye=add(origin,ry({5,4,-8},yaw));forward=norm(sub(add(origin,{0,1.7f,0}),eye));right=norm(cross({0,1,0},forward));up=cross(forward,right);shadowCos=std::cos(yaw);shadowSin=std::sin(yaw);drawingGround=true;for(const auto& t:ground){if(std::abs(t.a.x-x)>220||std::abs(t.a.z-z)>220)continue;triangle(t.a,t.b,t.c,t.color,t.tex);}drawingGround=false;V3 tp={0,1.536099994f,.788800001f};for(const auto& p:tank.parts)if(p.name.find("Turret")==0)tp={p.pivot[0],p.pivot[1],p.pivot[2]};for(const auto& p:tank.parts){bool gun=p.name.find("Gun")==0,top=p.name.find("Turret")==0;V3 pivot={p.pivot[0],p.pivot[1],p.pivot[2]};auto trans=[&](const TankVertex& v){V3 q={v.x,v.y,v.z};if(gun)q=rx(q,-pitch);q=add(q,pivot);if(gun||top)q=add(tp,ry(sub(q,tp),turret));q=add(origin,ry(q,yaw));q.u=v.u;q.v=1-v.v;return q;};for(size_t i=0;i<p.indices.size();i+=3){V3 a=trans(p.vertices[p.indices[i]]),b=trans(p.vertices[p.indices[i+1]]),c=trans(p.vertices[p.indices[i+2]]);int tex=p.material?1:0;bool valid=!textures[tex].rgb.empty();triangle(a,b,c,shade(a,b,c,valid?0xffffff:(p.material?0x55564a:0x717d47)),valid?tex:-1);}}}
