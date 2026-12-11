#include "RsxScene.hpp"
#include "StickInput.hpp"
#include "Tree224.hpp"
#include "Combat24.hpp"
#include "PerfBounds241.hpp"
#include "Perf244.hpp"
#include "Bots25.hpp"
#include "Hud26.hpp"
#ifndef WOT_HUD26
#define WOT_HUD26 0
#endif
#ifndef WOT_BOTS25
#define WOT_BOTS25 0
#endif
#ifndef WOT_PERF244
#define WOT_PERF244 0
#endif
#ifndef WOT_PERF241
#define WOT_PERF241 0
#endif
#ifndef WOT_STREAM242
#define WOT_STREAM242 0
#endif
#include <rsx/rsx.h>
#include <cell/gcm.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <sys/process.h>
#include <io/pad.h>
#include <malloc.h>
#include <unistd.h>
#include <sys/time.h>
#include <fstream>
#include <map>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
SYS_PROCESS_PARAM(1001,0x100000);
static gcmContextData* ctx=nullptr;
static bool running=true,paused=false;
static FILE* logFile=nullptr;
static void log(const char* s){std::puts(s);std::fflush(stdout);if(logFile){std::fprintf(logFile,"%s\n",s);std::fflush(logFile);}}
static void event(u64 status,u64,void*){if(status==SYSUTIL_EXIT_GAME)running=false;else if(status==SYSUTIL_MENU_OPEN)paused=true;else if(status==SYSUTIL_MENU_CLOSE)paused=false;}
static double now(){timeval t;gettimeofday(&t,0);return t.tv_sec+t.tv_usec*1e-6;}
static bool read(const std::string& p,std::vector<unsigned char>& b){std::ifstream f(p,std::ios::binary|std::ios::ate);if(!f)return false;auto n=f.tellg();if(n<=0||n>8*1024*1024)return false;b.resize(size_t(n));f.seekg(0);return bool(f.read(reinterpret_cast<char*>(b.data()),b.size()));}
static void* gpu(size_t size,u32& offset){void* p=rsxMemalign(128,size);if(!p)return nullptr;if(rsxAddressToOffset(p,&offset)){rsxFree(p);return nullptr;}return p;}
struct Buffer{u32 v=0,i=0,n=0;uint16_t* indices=nullptr;};
struct Image{gcmTexture tex{};u32* pixels=nullptr;unsigned alphaRef=0;};
static bool validImage(const std::vector<unsigned char>& b,unsigned w,unsigned h){return b.size()==8+size_t(w)*h*3&&std::memcmp(b.data(),"HBTX",4)==0&&unsigned(b[4]*256+b[5])==w&&unsigned(b[6]*256+b[7])==h;}
static bool allocateImage(unsigned w,unsigned h,Image& out){if(!w||!h||w>1024||h>1024)return false;u32 off;out.pixels=static_cast<u32*>(gpu(w*h*4,off));if(!out.pixels)return false;auto& t=out.tex;t.format=GCM_TEXTURE_FORMAT_A8R8G8B8|GCM_TEXTURE_FORMAT_LIN;t.mipmap=1;t.dimension=GCM_TEXTURE_DIMS_2D;t.cubemap=GCM_FALSE;t.width=w;t.height=h;t.depth=1;t.location=GCM_LOCATION_RSX;t.pitch=w*4;t.offset=off;
 t.remap=(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_A_SHIFT)|(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_R_SHIFT)|(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_G_SHIFT)|(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_B_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_A<<GCM_TEXTURE_REMAP_COLOR_A_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_R<<GCM_TEXTURE_REMAP_COLOR_R_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_G<<GCM_TEXTURE_REMAP_COLOR_G_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_B<<GCM_TEXTURE_REMAP_COLOR_B_SHIFT);return true;}
static void copyImage(const std::vector<unsigned char>& b,Image& out){for(unsigned i=0;i<unsigned(out.tex.width)*out.tex.height;i++)out.pixels[i]=0xff000000U|(u32(b[8+3*i])<<16)|(u32(b[9+3*i])<<8)|b[10+3*i];}
static bool uploadImage(const std::string& path,Image& out){
 std::vector<unsigned char> b;if(!read(path,b)||b.size()<8)return false;
 unsigned w=b[4]*256+b[5],h=b[6]*256+b[7];
 if(!w||!h||w>1024||h>1024)return false;
 bool rgba=std::memcmp(b.data(),"HBA4",4)==0;
 if(rgba){if(b.size()!=8+size_t(w)*h*4)return false;auto k=path.rfind("_a");if(k==std::string::npos||k+10!=path.size())return false;out.alphaRef=unsigned(std::atoi(path.c_str()+k+2));if(out.alphaRef<1||out.alphaRef>255)return false;}
 else if(!validImage(b,w,h))return false;
 if(!allocateImage(w,h,out))return false;
 if(rgba){for(unsigned i=0;i<w*h;i++)out.pixels[i]=(u32(b[11+4*i])<<24)|(u32(b[8+4*i])<<16)|(u32(b[9+4*i])<<8)|b[10+4*i];}
 else copyImage(b,out);return true;}

#include "TextureCache22.hpp"
static void surface(u32 color,u32 depth,unsigned w,unsigned h){gcmSurface s{};s.colorFormat=GCM_SURFACE_X8R8G8B8;s.colorTarget=GCM_SURFACE_TARGET_0;s.colorOffset[0]=color;s.colorPitch[0]=w*4;for(int i=0;i<4;i++){s.colorLocation[i]=GCM_LOCATION_RSX;if(i)s.colorPitch[i]=64;}s.depthFormat=GCM_SURFACE_ZETA_Z24S8;s.depthLocation=GCM_LOCATION_RSX;s.depthOffset=depth;s.depthPitch=w*4;s.type=GCM_SURFACE_TYPE_LINEAR;s.antiAlias=GCM_SURFACE_CENTER_1;s.width=w;s.height=h;rsxSetSurface(ctx,&s);}
int main(){std::string base="/dev_hdd0/game/WOTL00001/USRDIR",dir=base+"/Runtime";std::vector<unsigned char> flags;int stage=22;if(read(dir+"/features22.txt",flags)&&flags.size()>=2){int n=(flags[0]-'0')*10+flags[1]-'0';if(flags.size()>=3&&flags[0]=='2'&&flags[1]=='2'&&(flags[2]=='1'||flags[2]=='2'||flags[2]=='3'||flags[2]=='4'))stage=220+(flags[2]-'0');else if(n>=18&&n<=24)stage=n;}const bool perf=stage==24&&WOT_PERF241;logFile=std::fopen((base+"/rsx"+std::to_string(perf?(WOT_HUD26?26:WOT_BOTS25?25:WOT_PERF244?244:(WOT_ASYNC243?243:(WOT_STREAM242?242:241))):stage)+".log").c_str(),"w");log(perf?(WOT_HUD26?"Stage26 HUD start":WOT_BOTS25?"Stage25 bots start":WOT_PERF244?"Stage24.4 frame pacing start":(WOT_ASYNC243?"Stage24.3 async streaming start":(WOT_STREAM242?"Stage24.2 streaming start":"Stage24.1 performance start"))):"World runtime start");RsxScene scene;if(!scene.load(dir)){log("Resource load failed");return 1;}size_t envBase=0;while(envBase<scene.batches.size()&&scene.batches[envBase].kind<4)++envBase;size_t envEnd=scene.batches.size();Trees224 trees;Combat24 combat;if((stage==224||stage==23||stage==24)&&!trees.load(dir+"/trees224.htr",scene.batches)){log("Tree mesh load failed");return 1;}if(stage==23||stage==24){if(!scene.enablePhysics(dir)){log("Physics load/spawn failed");return 1;}char msg[120];std::snprintf(msg,sizeof msg,"Physics ready: %u colliders; spawn %.2f %.2f",unsigned(scene.collision.boxes.size()),scene.x,scene.z);log(msg);}if(stage==24&&!combat.load(dir+"/damage24.hds",scene,envBase,envEnd,trees.instances.size())){log("Damage resource validation failed");return 1;}Bots25 bots;auto height=[&](float x,float z,float& y){return scene.renderHeight(x,z,y);};if(WOT_BOTS25&&stage==24){char msg[80];auto n=bots.spawn(height,scene.collision,scene.body);std::snprintf(msg,sizeof msg,"Bots25 spawned=%u",n);log(msg);}log("Scene loaded");void* io=memalign(1024*1024,4*1024*1024);if(!io||rsxInit(&ctx,256*1024,4*1024*1024,io)){log("RSX init failed");return 2;}log("RSX init OK");videoState st{};videoResolution res{};videoConfiguration cfg{};if(videoGetState(0,0,&st)||videoGetResolution(st.displayMode.resolution,&res))return 3;cfg.resolution=st.displayMode.resolution;cfg.format=VIDEO_BUFFER_FORMAT_XRGB;cfg.aspect=st.displayMode.aspect;cfg.pitch=res.width*4;if(videoConfigure(0,&cfg,0,0))return 4;gcmSetFlipMode(GCM_FLIP_VSYNC);u32 color[2],depth;for(int i=0;i<2;i++)if(!gpu(res.width*res.height*4,color[i])||gcmSetDisplayBuffer(i,color[i],cfg.pitch,res.width,res.height))return 5;if(!gpu(res.width*res.height*4,depth))return 5;
 log("Framebuffers ready");std::vector<unsigned char> vs,fs;if(!read(dir+"/wot.vpo",vs)||!read(dir+"/wot.fpo",fs)){log("Missing shaders");return 6;}auto valid=[](const std::vector<unsigned char>& b,u32 profile){
  if(b.size()<32)return false;
  auto word=[&](size_t i){return (u32(b[i])<<24)|(u32(b[i+1])<<16)|(u32(b[i+2])<<8)|u32(b[i+3]);};
  const u32 total=word(8), count=word(12), params=word(16), prog=word(20), bytes=word(24), code=word(28);
  return word(0)==profile && word(4)==6 && total>=32 && total<=b.size() && params<=total && count<=(total-params)/sizeof(CgBinaryParameter) && prog<=total && total-prog>=24 && code<=total && bytes>0 && bytes<=total-code && bytes%16==0;
 };
 if(!valid(vs,0x1b5b)||!valid(fs,0x1b5c)){log("Invalid native Cg container");return 7;}
 log("Cg containers validated");
 CGprogram vp=(CGprogram)vs.data(), fp=(CGprogram)fs.data();
 cellGcmCgInitProgram(vp);cellGcmCgInitProgram(fp);
 void* vc=nullptr;void* fc=nullptr;u32 vn=0,fn=0,fo=0;
 cellGcmCgGetUCode(vp,&vc,&vn);cellGcmCgGetUCode(fp,&fc,&fn);
 CGparameter mvp=cellGcmCgGetNamedParameter(vp,"mvp"), sampler=cellGcmCgGetNamedParameter(fp,"diffuseMap");
 CGparameter posParam=cellGcmCgGetNamedParameter(vp,"p"), uvParam=cellGcmCgGetNamedParameter(vp,"uv");
 if(!mvp||!sampler||!posParam||!uvParam||!vc||!fc||!vn||!fn){log("Missing shader parameter or ucode");return 7;}
 int unit=int(cellGcmCgGetParameterResource(fp,sampler))-CG_TEXUNIT0;
 int posSlot=int(cellGcmCgGetParameterResource(vp,posParam))-CG_ATTR0;
 int uvSlot=int(cellGcmCgGetParameterResource(vp,uvParam))-CG_ATTR0;
 if(unit<0||unit>15||posSlot<0||posSlot>15||uvSlot<0||uvSlot>15){log("Invalid shader resource slot");return 7;}
 void* fbuf=gpu(fn,fo);if(!fbuf){log("Fragment allocation failed");return 7;}
 std::memcpy(fbuf,fc,fn);log("Native Cg shaders ready");
 std::vector<Buffer> buffers;std::map<std::string,Image> images;for(auto& b:scene.batches){Buffer v;void* a=gpu(b.vertices.size()*sizeof(TankVertex),v.v);void* i=gpu(b.indices.size()*2,v.i);if(!a||!i)return 8;std::memcpy(a,b.vertices.data(),b.vertices.size()*sizeof(TankVertex));std::memcpy(i,b.indices.data(),b.indices.size()*2);v.n=b.indices.size();v.indices=static_cast<uint16_t*>(i);buffers.push_back(v);if(b.kind!=0&&!images.count(b.texture)){Image im;if(!uploadImage(dir+"/"+b.texture,im)){log("Texture upload failed");return 9;}images.emplace(b.texture,im);}}
 std::vector<Bounds241> bounds; if(perf){bounds.reserve(scene.batches.size());for(const auto& b:scene.batches)bounds.push_back(Bounds241::from(b.vertices));}
 auto updateDamage=[&](const DamageSpan24& s,bool show){auto* dst=buffers[s.batch].indices+s.first;const auto& ix=scene.batches[s.batch].indices;if(show)std::copy_n(ix.data()+s.first,s.count,dst);else std::fill_n(dst,s.count,uint16_t(0));};
 if(stage==24)combat.apply(scene,updateDamage,true);
 Image shotImage;Buffer fx;TankVertex* fxVertices=nullptr;
 if(stage==24){if(!uploadImage(dir+"/shot24.hbtx",shotImage))return 9;fxVertices=static_cast<TankVertex*>(gpu((WOT_BOTS25?72:18)*sizeof(TankVertex),fx.v));auto* ip=static_cast<uint16_t*>(gpu((WOT_BOTS25?288:72)*sizeof(uint16_t),fx.i));if(!fxVertices||!ip)return 8;const uint16_t oct[]={0,2,3,0,3,4,0,4,5,0,5,2,1,3,2,1,4,3,1,5,4,1,2,5};for(int j=0;j<(WOT_BOTS25?12:3);j++)for(int i=0;i<24;i++)ip[j*24+i]=uint16_t(oct[i]+6*j);fx.n=WOT_BOTS25?288:72;}
 TextureCache22 cache;if(!cache.init(dir,scene,images)){log("Terrain cache init failed");return 9;}
 #if WOT_ASYNC243
 log(cache.reader.enabled?"Async terrain reader ready":"Async terrain reader failed; synchronous fallback");
#endif
 auto farIx=farTerrainIndices();u32 farOffset;void* farPtr=gpu(farIx.size()*2,farOffset);if(!farPtr)return 8;std::memcpy(farPtr,farIx.data(),farIx.size()*2);
 bool shadow=stage>=19;char stageMsg[64];std::snprintf(stageMsg,sizeof stageMsg,"Profile Stage %d",WOT_HUD26?26:WOT_BOTS25?25:stage);log(stageMsg);
 Image blob;Buffer sh;TankVertex* shV=nullptr;std::vector<uint16_t> shI;
 if(shadow){if(!uploadImage(dir+"/blob22.hbtx",blob))return 9;shV=static_cast<TankVertex*>(gpu(81*sizeof(TankVertex),sh.v));for(int j=0;j<8;j++)for(int i=0;i<8;i++){uint16_t a=j*9+i,c=a+9;shI.insert(shI.end(),{a,c,uint16_t(a+1),uint16_t(a+1),c,uint16_t(c+1)});}void* ptr=gpu(shI.size()*2,sh.i);if(!shV||!ptr)return 8;std::memcpy(ptr,shI.data(),shI.size()*2);sh.n=shI.size();}
 Hud26 hud;Image hudImage;Buffer hudBuffer;TankVertex* hudVertices=nullptr;bool hudReady=false;
 if(WOT_HUD26&&stage==24){if(uploadImage(dir+"/hud26_a128.hbtx",hudImage)){hudVertices=static_cast<TankVertex*>(gpu(Hud26::MaxQuads*4*sizeof(TankVertex),hudBuffer.v));auto* ix=static_cast<uint16_t*>(gpu(Hud26::MaxQuads*6*sizeof(uint16_t),hudBuffer.i));if(hudVertices&&ix){for(unsigned j=0;j<Hud26::MaxQuads;j++){unsigned a=j*4;const unsigned k[6]={0,1,2,0,2,3};for(unsigned i=0;i<6;i++)ix[j*6+i]=uint16_t(a+k[i]);}hudReady=true;}}log(hudReady?"HUD26 atlas ready":"HUD26 unavailable; world rendering preserved");}
 log("Terrain cache ready: 9x512 + 16x256 + 24x128 + 100x64");
 asm volatile("sync" ::: "memory");log("GPU resources uploaded");ioPadInit(7);sysUtilRegisterCallback(0,event,nullptr);int back=0;double last=now();bool pending=false;unsigned frames=0;bool firstFrame=false;StickInput held{};bool fire=false; unsigned packets=0, empty=0, errors=0, moving=0;double measure=last;double sumWait=0,sumSim=0,sumCache=0,sumSubmit=0,sumOther=0;unsigned totalCull=0;FrameStats244 frameStats;unsigned long long textureBinds=0,textureSkips=0;while(running){double loopStart=now();sysUtilCheckCallback();if(pending){while(gcmGetFlipStatus()!=0&&running){usleep(200);sysUtilCheckCallback();}if(!running)break;pending=false;}double waitEnd=now();// A zero-length packet means no change, not button release.
 // Poll directly; connection-info queries must not reset a held button.
 padData packet{};
 int rc=ioPadGetData(0,&packet);
 if(rc==0){
  if(packet.len>=8){
   held.lx=packet.ANA_L_H;held.ly=packet.ANA_L_V;
   held.rx=packet.ANA_R_H;held.ry=packet.ANA_R_V;
   held.up=packet.BTN_UP;held.down=packet.BTN_DOWN;held.left=packet.BTN_LEFT;held.right=packet.BTN_RIGHT;
   held.l1=packet.BTN_L1;held.r1=packet.BTN_R1;held.triangle=packet.BTN_TRIANGLE;held.cross=packet.BTN_CROSS;held.start=packet.BTN_START;fire=packet.BTN_R2;
   ++packets;
  }else ++empty;
 }else {held.clear();fire=false;++errors;}
 if(held.start)break;
 double t=now();
 if(WOT_PERF244&&perf&&firstFrame)frameStats.add((t-last)*1000.0);
 if(!paused){
  float move=held.move(),turn=held.turn();
  if(move||turn)++moving;
  auto previousBody=scene.body;
  if(WOT_BOTS25&&bots.playerHP<=0)move=turn=0;
  scene.step(move,turn,held.aim(),held.elevation(),float(t-last));
  if(WOT_BOTS25&&bots.blocksPlayer(scene.x,scene.z)){scene.body=previousBody;scene.body.speed=0;scene.x=scene.body.x;scene.z=scene.body.z;scene.yaw=scene.body.yaw;}
  if(stage==24){RVec start{},dir{};bool valid=scene.muzzle(start,dir);combat.stepTarget(scene.collision,height,fire&&(!WOT_BOTS25||bots.playerHP>0),start,dir,valid,float(t-last),[&](RVec p){return WOT_BOTS25&&bots.hitBot(p);});if(WOT_BOTS25)bots.step(height,scene.collision,scene.body,float(t-last),[&](const Bot25& b,RVec& p,RVec& d){return scene.tankMuzzle(b.body,b.aim,b.elevation,p,d);});combat.tickFalls(scene.collision,float(t-last));}
 
 }
 last=t;
 if(stage==24){if(combat.changed(scene.collision)){combat.apply(scene,updateDamage);asm volatile("sync" ::: "memory");}
  auto oct=[&](int j,RVec p,float r){const RVec a[6]={{0,r,0},{0,-r,0},{r,0,0},{0,0,r},{-r,0,0},{0,0,-r}};for(int i=0;i<6;i++)fxVertices[6*j+i]={p.x+a[i].x,p.y+a[i].y,p.z+a[i].z,.5f,.5f};};
  oct(0,combat.p,combat.active?.14f:0);oct(1,combat.muzzleFlash,combat.shotFlash>0?.32f:0);oct(2,combat.impact,combat.flash>0?.50f*combat.flash/.35f:0);if(WOT_BOTS25){for(unsigned k=0;k<Bots25::Count;k++){const auto& g=bots.bots[k].gun;oct(3+3*k,g.p,g.active?.14f:0);oct(4+3*k,g.muzzleFlash,g.shotFlash>0?.32f:0);oct(5+3*k,g.impact,g.flash>0?.50f*g.flash/.35f:0);}}asm volatile("sync" ::: "memory");}
 double cacheStart=now();cache.update(dir,scene.x,scene.z);double cacheEnd=now();
 if(shadow){   // The previous displayed frame has completed before its mesh is rewritten.

   for(int j=0;j<9;j++)for(int i=0;i<9;i++){float u=i/8.f,v=j/8.f,dx=(u-.5f)*6.f,dz=(v-.5f)*9.f,cs=std::cos(scene.yaw),sn=std::sin(scene.yaw);float x=scene.x+cs*dx+sn*dz,z=scene.z-sn*dx+cs*dz,y=0;scene.renderHeight(x,z,y);shV[j*9+i]={x,y+.09f,z,u,v};}
   asm volatile("sync" ::: "memory");}

 double submitStart=now();
 surface(color[back],depth,res.width,res.height);float scale[4]={res.width*.5f,-res.height*.5f,.5f,0},offset[4]={res.width*.5f,res.height*.5f,.5f,0};rsxSetViewport(ctx,0,0,res.width,res.height,0,1,scale,offset);rsxSetScissor(ctx,0,0,res.width,res.height);rsxSetColorMask(ctx,GCM_COLOR_MASK_R|GCM_COLOR_MASK_G|GCM_COLOR_MASK_B|GCM_COLOR_MASK_A);rsxSetColorMaskMrt(ctx,0);rsxSetDepthTestEnable(ctx,GCM_TRUE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);rsxSetDepthFunc(ctx,GCM_LESS);rsxSetCullFaceEnable(ctx,GCM_FALSE);rsxSetClearColor(ctx,0xff80abc9);rsxSetClearDepthStencil(ctx,0xffffff00);rsxClearSurface(ctx,GCM_CLEAR_R|GCM_CLEAR_G|GCM_CLEAR_B|GCM_CLEAR_A|GCM_CLEAR_Z|GCM_CLEAR_S);for(int i=0;i<8;i++)rsxSetViewportClip(ctx,i,res.width,res.height);cellGcmSetVertexProgram(reinterpret_cast<CellGcmContextData*>(ctx),vp,vc);cellGcmSetFragmentProgram(reinterpret_cast<CellGcmContextData*>(ctx),fp,fo);rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
 unsigned draws=0,tris=0,culled=0,treeLevels[3]={0,0,0};RBatch worldMatrixBatch;worldMatrixBatch.kind=8;const float aspect=float(res.width)/res.height;const RMat worldM=scene.matrix(worldMatrixBatch,aspect);TextureState244 textureState;
 auto draw=[&](const RBatch& b,const Buffer& v,const Image& im,bool coarse,const RMat* instance=nullptr,const Bounds241* bound=nullptr,const RMat* overrideMatrix=nullptr){auto m=(perf&&!(b.kind>=1&&b.kind<=3)&&b.kind!=6)?worldM:scene.matrix(b,aspect);if(overrideMatrix)m=*overrideMatrix;if(instance)m=treeMatrix224((b.kind>=1&&b.kind<=3)?worldM:m,*instance);if(perf&&bound&&bound->outside(m.m)){++culled;return;}auto* native=reinterpret_cast<CellGcmContextData*>(ctx);u8 wrap=((b.kind>=1&&b.kind<=5)||b.kind==9||b.kind==10)?GCM_TEXTURE_REPEAT:GCM_TEXTURE_CLAMP_TO_EDGE;bool bind=!WOT_PERF244||!perf||textureState.needsBind(&im,wrap);if(bind){cellGcmSetAlphaTestEnable(native,im.alphaRef?1:0);if(im.alphaRef)cellGcmSetAlphaFunc(native,0x0206,im.alphaRef);}cellGcmSetVertexProgramParameter(reinterpret_cast<CellGcmContextData*>(ctx),mvp,m.m);if(bind){rsxLoadTexture(ctx,unit,&im.tex);rsxTextureControl(ctx,unit,GCM_TRUE,0,0,GCM_TEXTURE_MAX_ANISO_1);rsxTextureFilter(ctx,unit,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);rsxTextureWrapMode(ctx,unit,wrap,wrap,wrap,0,GCM_TEXTURE_ZFUNC_LESS,0);++textureBinds;}else ++textureSkips;rsxBindVertexArrayAttrib(ctx,posSlot,0,v.v,sizeof(TankVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,uvSlot,0,v.v+offsetof(TankVertex,u),sizeof(TankVertex),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);u32 n=coarse?u32(farIx.size()):v.n;rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,coarse?farOffset:v.i,n,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);++draws;tris+=n/3;};
 rsxSetBlendEnable(ctx,GCM_FALSE);
 for(int pass=0;pass<3;pass++){
  if(pass==2&&shadow){
   rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetBlendEnable(ctx,GCM_TRUE);rsxSetBlendEquation(ctx,GCM_FUNC_ADD,GCM_FUNC_ADD);rsxSetBlendFunc(ctx,GCM_ZERO,GCM_SRC_COLOR,GCM_ZERO,GCM_ONE);RBatch world;world.kind=8;draw(world,sh,blob,false);rsxSetBlendEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);
  }
  for(size_t j=0;j<scene.batches.size();j++){auto& b=scene.batches[j];if(b.kind==9||((stage==224||stage==23||stage==24)&&b.kind==10&&Trees224::nearTile(b.tx,b.tz,scene.x,scene.z)))continue;if((pass==0&&b.kind!=6)||(pass==1&&b.kind!=0)||(pass==2&&(b.kind==0||b.kind==6))||!scene.visible(b))continue;
   float dx=b.tx*100+50-scene.x,dz=b.tz*100+50-scene.z;bool coarse=b.kind==0&&dx*dx+dz*dz>300.f*300.f;
   draw(b,buffers[j],b.kind==0?cache.choose(b.texture,images):images.at(b.texture),coarse,nullptr,(perf&&(b.kind==0||b.kind>=4)&&b.kind!=6&&b.kind!=8)?&bounds[j]:nullptr);
  }
  if(pass==2&&(stage==224||stage==23||stage==24)){for(size_t ti=0;ti<trees.instances.size();++ti){const auto& t=trees.instances[ti];float fall=stage==24?combat.treeFall(ti,scene.collision):-1.f;if(fall>=2.f)continue;if(!Trees224::nearTile(t.tx,t.tz,scene.x,scene.z))continue;float dx=t.model.m[3]-scene.x,dz=t.model.m[11]-scene.z;int level=Trees224::level(dx*dx+dz*dz);++treeLevels[level];RMat model=t.model;if(fall>=0){float a=std::min(1.f,fall/1.1f)*1.5f;float c=std::cos(a),s=std::sin(a);RMat tilt{{1,0,0,0,0,c,-s,0,0,s,c,0,0,0,0,1}};model=treeMatrix224(model,tilt);}for(size_t j:trees.species[t.species].lod[level]){auto& b=scene.batches[j];draw(b,buffers[j],images.at(b.texture),false,&model,perf?&bounds[j]:nullptr);}}}
  if(pass==2&&WOT_BOTS25&&stage==24){for(const auto& bot:bots.bots){if(!bot.spawned||bot.hp<=0)continue;for(size_t j=0;j<envBase;j++){const auto& b=scene.batches[j];if(b.kind<1||b.kind>3)continue;auto model=scene.tankModel(b,bot.body,bot.aim,bot.elevation);draw(b,buffers[j],images.at(b.texture),false,&model,perf?&bounds[j]:nullptr);}}}
  if(pass==2&&stage==24&&(combat.active||combat.shotFlash>0||combat.flash>0||(WOT_BOTS25&&std::any_of(bots.bots.begin(),bots.bots.end(),[](const Bot25& b){return b.gun.active||b.gun.shotFlash>0||b.gun.flash>0;})))){RBatch world;world.kind=8;draw(world,fx,shotImage,false);}
 }
 if(hudReady){hud.compose(scene,bots,combat,worldM);hudBuffer.n=hud.count*6;std::memcpy(hudVertices,hud.v.data(),hud.count*4*sizeof(TankVertex));asm volatile("sync" ::: "memory");RMat identity{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};RBatch overlay;overlay.kind=8;rsxSetDepthTestEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetBlendEnable(ctx,GCM_FALSE);draw(overlay,hudBuffer,hudImage,false,nullptr,nullptr,&identity);rsxSetDepthWriteEnable(ctx,GCM_TRUE);rsxSetDepthTestEnable(ctx,GCM_TRUE);}
 if(!firstFrame){log("First frame submitted");firstFrame=true;}gcmResetFlipStatus();if(gcmSetFlip(ctx,back))break;rsxFlushBuffer(ctx);gcmSetWaitFlip(ctx);pending=true;back^=1;frames++;double frameEnd=now();if(perf){sumWait+=waitEnd-loopStart;sumSim+=cacheStart-waitEnd;sumCache+=cacheEnd-cacheStart;sumOther+=submitStart-cacheEnd;sumSubmit+=frameEnd-submitStart;totalCull+=culled;}if(t-measure>=5){char msg[512];std::snprintf(msg,sizeof msg,"FPS %.1f, display %ux%u, pad packets=%u empty=%u errors=%u moving_frames=%u total_frames=%u sticks=%d,%d,%d,%d pos=%.2f,%.2f yaw=%.2f turret=%.2f pitch=%.2f draws=%u tris=%u stream_uploads=%u stream_errors=%u tree_near=%u tree_mid=%u tree_billboard_individual=%u",frames/(t-measure),unsigned(res.width),unsigned(res.height),packets,empty,errors,moving,frames,held.lx,held.ly,held.rx,held.ry,scene.x,scene.z,scene.yaw,scene.turret,scene.pitch,draws,tris,cache.uploads,cache.failures,treeLevels[0],treeLevels[1],treeLevels[2]);log(msg);if(stage==23||stage==24){std::snprintf(msg,sizeof msg,"physics speed=%.2f km/h height=%.2f pitch=%.3f roll=%.3f blocked_steps=%u",scene.body.speed*3.6f,scene.body.y,scene.body.tilt,scene.body.roll,scene.body.hits);log(msg);scene.body.hits=0;}if(stage==24){unsigned destroyed[4]={};for(size_t i=0;i<scene.collision.destroyed.size();++i)if(scene.collision.destroyed[i])++destroyed[scene.collision.types[i]];std::snprintf(msg,sizeof msg,"combat shots=%u impacts=%u object_hits=%u reload=%.2f fences=%u trees=%u buildings=%u",combat.shots,combat.impacts,combat.objectHits,combat.reload,destroyed[1],destroyed[2],destroyed[3]);log(msg);}if(WOT_BOTS25){unsigned live=0,shots=0,impacts=0;for(const auto& b:bots.bots){if(b.spawned&&b.hp>0)++live;shots+=b.gun.shots;impacts+=b.gun.impacts;}std::snprintf(msg,sizeof msg,"bots25 alive=%u destroyed=%u player_hp=%d player_hits=%u bot_hits=%u bot_shots=%u bot_impacts=%u hp=%d,%d,%d",live,bots.dead,bots.playerHP,bots.playerHits,bots.botHits,shots,impacts,bots.bots[0].hp,bots.bots[1].hp,bots.bots[2].hp);log(msg);}if(WOT_HUD26){std::snprintf(msg,sizeof msg,"hud26 ready=%u quads=%u",unsigned(hudReady),hud.count);log(msg);}if(perf){double k=1000.0/frames;std::snprintf(msg,sizeof msg,"perf241 wait_ms=%.2f sim_input_ms=%.2f texture_cache_ms=%.2f shadow_ms=%.2f submit_cpu_ms=%.2f culled_avg=%.1f",sumWait*k,sumSim*k,sumCache*k,sumOther*k,sumSubmit*k,double(totalCull)/frames);log(msg);if(WOT_STREAM242){std::snprintf(msg,sizeof msg,"stream242 plan_ms=%.3f read_ms=%.3f fence_ms=%.3f copy_ms=%.3f replans=%u uploaded=%u",cache.planTime*k,cache.readTime*k,cache.fenceTime*k,cache.copyTime*k,cache.replans,cache.intervalUploads);log(msg);
#if WOT_ASYNC243
 std::snprintf(msg,sizeof msg,"async243 enabled=%u worker_read_ms=%.3f read_done=%u queued=%u discarded=%u busy_frames=%u",unsigned(cache.reader.enabled),cache.completedReads?1000.0*cache.workerTime/cache.completedReads:0.0,cache.completedReads,cache.queued,cache.discarded,cache.busyFrames);log(msg);
#endif
 cache.resetStats();}if(WOT_PERF244){const double p95=frameStats.percentile(.95),p99=frameStats.percentile(.99),mx=frameStats.maximum();std::snprintf(msg,sizeof msg,"frame244 samples=%u p95_ms=%.3f p99_ms=%.3f max_ms=%.3f over34=%u over50=%u texture_binds=%llu texture_skips=%llu",unsigned(frameStats.samples.size()),p95,p99,mx,frameStats.over34,frameStats.over50,textureBinds,textureSkips);log(msg);frameStats.clear();textureBinds=textureSkips=0;}sumWait=sumSim=sumCache=sumOther=sumSubmit=0;totalCull=0;}frames=packets=empty=errors=moving=0;measure=t;}}
 if(pending){while(gcmGetFlipStatus()!=0)usleep(200);}
 #if WOT_ASYNC243
 cache.reader.stop();
#endif
 rsxFinish(ctx,1);ioPadEnd();sysUtilUnregisterCallback(0);log("World runtime exit");if(logFile)std::fclose(logFile);return 0;}
