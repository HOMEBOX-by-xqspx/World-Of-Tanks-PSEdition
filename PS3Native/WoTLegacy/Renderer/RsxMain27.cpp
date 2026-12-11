#include "VehicleSpec320.hpp"
#if WOT_FRONTEND340
#include "Frontend340.hpp"
#if WOT_TEAMS350
#include "BotChat350.hpp"
#endif
#endif
#include "ImageData316.hpp"
#include "ImageStream364.hpp"
#include "GeometryMemory364.hpp"
#include "Minimap356.hpp"
#include "VehicleSpec320.hpp"
#if WOT_USSR320
#include "VehicleMenu320.hpp"
#endif
#include "RsxScene.hpp"
#include "StickInput.hpp"
#include "Tree224.hpp"
#include "Combat24.hpp"
#include "PerfBounds241.hpp"
#include "Perf244.hpp"
#include "Bots25.hpp"
#include "Spectator360.hpp"
#include "Hud26.hpp"
#include "Effects295.hpp"
#include "Loading30.hpp"
#include "Session27.hpp"
#include "SettingsMenu311.hpp"
#include "BattleUi316.hpp"
#include "BattleVisual316.hpp"
#include "Outline316.hpp"
#include "FramePacer316.hpp"
#include "Ammo316.hpp"
#include "Hangar27.hpp"
#include "HangarMaterial273.hpp"
#ifndef WOT_AUDIO28
#define WOT_AUDIO28 0
#endif
#ifndef WOT_AUDIO282
#define WOT_AUDIO282 0
#endif
#if WOT_AUDIO282
#include "Audio282.hpp"
#if WOT_BLOCK316
#include "BattleSound316.hpp"
#endif
#elif WOT_AUDIO28
#include "Audio28.hpp"
#endif
#ifndef WOT_HANGAR273
#define WOT_HANGAR273 0
#endif
#include <memory>
#include <new>
#include <sys/memory.h>
#ifndef WOT_SESSION27
#define WOT_SESSION27 0
#endif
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
#ifndef WOT_LOADING30
#define WOT_LOADING30 0
#endif
#ifndef WOT_HOTFIX296
#define WOT_HOTFIX296 0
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
#include <sys/sys_time.h>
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
static double now(){
#if WOT_BLOCK316
 return double(sys_time_get_system_time())*1e-6;
#else
 timeval t;gettimeofday(&t,0);return t.tv_sec+t.tv_usec*1e-6;
#endif
}
static bool read(const std::string& p,std::vector<unsigned char>& b){std::ifstream f(assetFile316(p),std::ios::binary|std::ios::ate);if(!f)return false;auto n=f.tellg();if(n<=0||size_t(n)>ImageData316::readLimit(p))return false;b.resize(size_t(n));f.seekg(0);return bool(f.read(reinterpret_cast<char*>(b.data()),b.size()));}
static std::vector<void*>* sceneAllocations=nullptr;
static size_t sceneGpuBytes=0;
static ImageStream364::Workspace imageWorkspace364;
static const char* loadOperation364="startup";
static char loadAsset364[160]="";
static unsigned loadBatch364=0;
static size_t loadRequest364=0;
static void memory364(const char* phase,size_t geometry,size_t batches){
 sys_memory_info_t mem{};sys_memory_get_user_memory_size(&mem);const auto heap=mallinfo();char msg[480];
 std::snprintf(msg,sizeof msg,"memory364 phase=%s map=%u system_free=%u heap_arena=%u heap_used=%u heap_free=%u heap_top=%u cpu_geometry=%u gpu_scene=%u batches=%u operation=%s batch=%u request=%u asset=%s",phase,unsigned(MapSpace356::active),mem.available_user_memory,unsigned(heap.arena),unsigned(heap.uordblks),unsigned(heap.fordblks),unsigned(heap.keepcost),unsigned(geometry),unsigned(sceneGpuBytes),unsigned(batches),loadOperation364,loadBatch364,unsigned(loadRequest364),loadAsset364);log(msg);
}
static void* gpu(size_t size,u32& offset){loadRequest364=size;void* p=rsxMemalign(128,size);if(!p){char msg[160];std::snprintf(msg,sizeof msg,"load360 RSX allocation failed request=%u scene_bytes=%u map=%u",unsigned(size),unsigned(sceneGpuBytes),unsigned(MapSpace356::active));log(msg);return nullptr;}if(rsxAddressToOffset(p,&offset)){rsxFree(p);return nullptr;}if(sceneAllocations){try{sceneAllocations->push_back(p);}catch(...){rsxFree(p);throw;}sceneGpuBytes+=size;}return p;}
struct Buffer{u32 v=0,i=0,n=0,normal=0;uint16_t* indices=nullptr;};
struct Image{gcmTexture tex{};u32* pixels=nullptr;unsigned alphaRef=0;};
static bool validImage(const std::vector<unsigned char>& b,unsigned w,unsigned h){return b.size()==8+size_t(w)*h*3&&std::memcmp(b.data(),"HBTX",4)==0&&unsigned(b[4]*256+b[5])==w&&unsigned(b[6]*256+b[7])==h;}
static bool allocateImage(unsigned w,unsigned h,Image& out){if(!ImageData316::allocationAllowed(w,h))return false;u32 off;out.pixels=static_cast<u32*>(gpu(w*h*4,off));if(!out.pixels)return false;auto& t=out.tex;t.format=GCM_TEXTURE_FORMAT_A8R8G8B8|GCM_TEXTURE_FORMAT_LIN;t.mipmap=1;t.dimension=GCM_TEXTURE_DIMS_2D;t.cubemap=GCM_FALSE;t.width=w;t.height=h;t.depth=1;t.location=GCM_LOCATION_RSX;t.pitch=w*4;t.offset=off;
 t.remap=(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_A_SHIFT)|(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_R_SHIFT)|(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_G_SHIFT)|(GCM_TEXTURE_REMAP_TYPE_REMAP<<GCM_TEXTURE_REMAP_TYPE_B_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_A<<GCM_TEXTURE_REMAP_COLOR_A_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_R<<GCM_TEXTURE_REMAP_COLOR_R_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_G<<GCM_TEXTURE_REMAP_COLOR_G_SHIFT)|(GCM_TEXTURE_REMAP_COLOR_B<<GCM_TEXTURE_REMAP_COLOR_B_SHIFT);return true;}
static void copyImage(const std::vector<unsigned char>& b,Image& out){for(unsigned i=0;i<unsigned(out.tex.width)*out.tex.height;i++)out.pixels[i]=0xff000000U|(u32(b[8+3*i])<<16)|(u32(b[9+3*i])<<8)|b[10+3*i];}
static bool uploadImage(const std::string& path,Image& out){
 loadOperation364="texture-header";std::snprintf(loadAsset364,sizeof loadAsset364,"%s",path.c_str());loadRequest364=sizeof imageWorkspace364;
 ImageStream364 stream;if(!stream.open(assetFile316(path),path)){char msg[240];std::snprintf(msg,sizeof msg,"Texture rejected: %s bytes=%u",path.c_str(),unsigned(stream.fileBytes));log(msg);return false;}
 const auto& info=stream.info;loadOperation364="texture-rsx";
 if(!allocateImage(info.width,info.height,out)){char msg[240];std::snprintf(msg,sizeof msg,"Texture allocation failed: %s %ux%u scene_gpu_bytes=%u",path.c_str(),info.width,info.height,unsigned(sceneGpuBytes));log(msg);return false;}
 loadOperation364="texture-stream";loadRequest364=sizeof imageWorkspace364;
 if(!stream.decode(out.pixels,size_t(info.width)*info.height,imageWorkspace364)){log("memory364 texture read failed");return false;}
 out.alphaRef=info.alphaRef;
 return true;
}

#include "TextureCache22.hpp"
static void surface(u32 color,u32 depth,unsigned w,unsigned h){gcmSurface s{};s.colorFormat=GCM_SURFACE_X8R8G8B8;s.colorTarget=GCM_SURFACE_TARGET_0;s.colorOffset[0]=color;s.colorPitch[0]=w*4;for(int i=0;i<4;i++){s.colorLocation[i]=GCM_LOCATION_RSX;if(i)s.colorPitch[i]=64;}s.depthFormat=GCM_SURFACE_ZETA_Z24S8;s.depthLocation=GCM_LOCATION_RSX;s.depthOffset=depth;s.depthPitch=w*4;s.type=GCM_SURFACE_TYPE_LINEAR;s.antiAlias=GCM_SURFACE_CENTER_1;s.width=w;s.height=h;rsxSetSurface(ctx,&s);}
int main(){std::string base="/dev_hdd0/game/WOTL00001/USRDIR",dir=base+"/Runtime";SaveIO316::diagnostic=log;LanguageSave363 languageRecord;bool languageKnown=!WOT_BLOCK316;Language363::savePath=base+"/Save/language363.dat";if(WOT_BLOCK316)languageKnown=languageRecord.load(Language363::savePath);if(WOT_BLOCK316){SaveIO316::directory(base+"/Log");SaveIO316::directory(base+"/Save");}std::vector<unsigned char> flags;int stage=22;if(read(dir+"/features22.txt",flags)&&flags.size()>=2){int n=(flags[0]-'0')*10+flags[1]-'0';if(flags.size()>=3&&flags[0]=='2'&&flags[1]=='2'&&(flags[2]=='1'||flags[2]=='2'||flags[2]=='3'||flags[2]=='4'))stage=220+(flags[2]-'0');else if(n>=18&&n<=24)stage=n;}const bool perf=stage==24&&WOT_PERF241;logFile=std::fopen((base+(WOT_BLOCK316?"/Log/rsx":"/rsx")+std::to_string(WOT_BLOCK316?316:WOT_CONTROLS312?312:WOT_SETTINGS311?311:perf?(WOT_AUDIO28?(WOT_AUDIO282?(WOT_ARMOR291?(WOT_HOTFIX296?(WOT_LOADING30?300:296):(WOT_BATTLE295?295:291)):282):28):WOT_SESSION27?(WOT_HANGAR273?273:271):WOT_HUD26?26:WOT_BOTS25?25:WOT_PERF244?244:(WOT_ASYNC243?243:(WOT_STREAM242?242:241))):stage)+".log").c_str(),"w");log(WOT_BLOCK316?"Stage31 block original UI and 30 FPS start":WOT_CONTROLS312?"Stage31.2 controls start":WOT_SETTINGS311?"Stage31.1 settings start":perf?(WOT_AUDIO28?(WOT_AUDIO282?(WOT_ARMOR291?(WOT_HOTFIX296?(WOT_LOADING30?"Stage30 loading screens start":"Stage29.5.1 safe battle transition start"):(WOT_BATTLE295?"Stage29.5 battle mechanics start":"Stage29.1 arcade armor start")):"Stage28.2 original music and crew start"):"Stage28 original audio start"):WOT_SESSION27?(WOT_HANGAR273?"Stage27.3 garage materials and UI start":"Stage27.1 training balance start"):WOT_HUD26?"Stage26 HUD start":WOT_BOTS25?"Stage25 bots start":WOT_PERF244?"Stage24.4 frame pacing start":(WOT_ASYNC243?"Stage24.3 async streaming start":(WOT_STREAM242?"Stage24.2 streaming start":"Stage24.1 performance start"))):"World runtime start");if(WOT_USSR320)log("RSX316 stage32 startup repair: shared HBM2 texture validation; one selected vehicle resident");if(WOT_BLOCK316)log("RSX316 revision 20261204: 10-second spotted outlines, turret assembly debris, centred timer, original contour roster, random user nicknames");RsxScene scene;Ammo316 ammo;Trees224 trees;Combat24 combat;Bots25 bots;Hangar27 hangar;
 size_t envBase=0,envEnd=0;auto height=[&](float x,float z,float& y){return scene.renderHeight(x,z,y);};
 void* io=memalign(1024*1024,4*1024*1024);if(!io||rsxInit(&ctx,256*1024,4*1024*1024,io)){log("RSX init failed");return 2;}log("RSX init OK");videoState st{};videoResolution res{};videoConfiguration cfg{};
 if(videoGetState(0,0,&st))return 3;
 cfg.resolution=WOT_BLOCK316?VIDEO_RESOLUTION_720:st.displayMode.resolution;
 cfg.aspect=WOT_BLOCK316?VIDEO_ASPECT_16_9:st.displayMode.aspect;
 if(WOT_BLOCK316&&videoGetResolutionAvailability(0,VIDEO_RESOLUTION_720,VIDEO_ASPECT_16_9,0)<=0){log("video358: 1280x720 output unavailable");return 3;}
 if(videoGetResolution(cfg.resolution,&res))return 3;
 if(WOT_BLOCK316&&(res.width!=1280||res.height!=720)){log("video358: unexpected 720p framebuffer dimensions");return 3;}
 cfg.format=VIDEO_BUFFER_FORMAT_XRGB;cfg.pitch=res.width*4;
 if(videoConfigure(0,&cfg,0,WOT_BLOCK316?1:0)){log("Video configuration failed");return 4;}
 if(WOT_BLOCK316){videoState configured{};if(videoGetState(0,0,&configured)||configured.displayMode.resolution!=VIDEO_RESOLUTION_720){log("video358: 720p configuration not applied");return 4;}log("video358: output=1280x720 aspect=16:9 pitch=5120");}
 gcmSetFlipMode(GCM_FLIP_VSYNC);u32 color[2],depth;for(int i=0;i<2;i++)if(!gpu(res.width*res.height*4,color[i])||gcmSetDisplayBuffer(i,color[i],cfg.pitch,res.width,res.height))return 5;if(!gpu(res.width*res.height*4,depth))return 5;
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
 CGparameter hudParam=WOT_FRONTEND340?cellGcmCgGetNamedParameter(vp,"hudMode"):nullptr;
 CGparameter trackParam=WOT_BLOCK316?cellGcmCgGetNamedParameter(vp,"trackMotion"):nullptr;
 CGparameter mvp=cellGcmCgGetNamedParameter(vp,"mvp"), sampler=cellGcmCgGetNamedParameter(fp,"diffuseMap");
 CGparameter posParam=cellGcmCgGetNamedParameter(vp,"p"), uvParam=cellGcmCgGetNamedParameter(vp,"uv");
 if((WOT_FRONTEND340&&!hudParam)||(WOT_BLOCK316&&!trackParam)||!mvp||!sampler||!posParam||!uvParam||!vc||!fc||!vn||!fn){log("Missing shader parameter or ucode");return 7;}
 int unit=int(cellGcmCgGetParameterResource(fp,sampler))-CG_TEXUNIT0;
 int posSlot=int(cellGcmCgGetParameterResource(vp,posParam))-CG_ATTR0;
 int uvSlot=int(cellGcmCgGetParameterResource(vp,uvParam))-CG_ATTR0;
 if(unit<0||unit>15||posSlot<0||posSlot>15||uvSlot<0||uvSlot>15){log("Invalid shader resource slot");return 7;}
 void* fbuf=gpu(fn,fo);if(!fbuf){log("Fragment allocation failed");return 7;}
 std::memcpy(fbuf,fc,fn);log("Native Cg shaders ready");
 // Shared geometry outline shaders: no offscreen render target or fullscreen filter.
 std::vector<unsigned char> outlineVs,outlineFs;CGprogram outlineVp=nullptr,outlineFp=nullptr;CGparameter outlineMvp=nullptr,outlineScreen=nullptr;void* outlineCode=nullptr;u32 outlineFo=0;int outlinePos=-1,outlineNormal=-1;
 if(WOT_BLOCK316){
  if(!read(dir+"/outline316.vpo",outlineVs)||!read(dir+"/outline316.fpo",outlineFs)||!valid(outlineVs,0x1b5b)||!valid(outlineFs,0x1b5c)){log("Outline shader containers missing/invalid");return 7;}
  outlineVp=(CGprogram)outlineVs.data();outlineFp=(CGprogram)outlineFs.data();cellGcmCgInitProgram(outlineVp);cellGcmCgInitProgram(outlineFp);void* fragment=nullptr;u32 vertexBytes=0,fragmentBytes=0;cellGcmCgGetUCode(outlineVp,&outlineCode,&vertexBytes);cellGcmCgGetUCode(outlineFp,&fragment,&fragmentBytes);
  outlineMvp=cellGcmCgGetNamedParameter(outlineVp,"mvp");outlineScreen=cellGcmCgGetNamedParameter(outlineVp,"screenScale");auto p=cellGcmCgGetNamedParameter(outlineVp,"p"),n=cellGcmCgGetNamedParameter(outlineVp,"normal");
  if(!outlineMvp||!outlineScreen||!p||!n||!outlineCode||!fragment||!vertexBytes||!fragmentBytes){log("Outline shader parameters missing");return 7;}
  outlinePos=int(cellGcmCgGetParameterResource(outlineVp,p))-CG_ATTR0;outlineNormal=int(cellGcmCgGetParameterResource(outlineVp,n))-CG_ATTR0;
  if(outlinePos<0||outlinePos>15||outlineNormal<0||outlineNormal>15||outlinePos==outlineNormal)return 7;
  auto* memory=gpu(fragmentBytes,outlineFo);if(!memory)return 7;std::memcpy(memory,fragment,fragmentBytes);
 }
 // Dedicated dual-UV garage shader; battle and UI keep the verified base shader.
 std::vector<unsigned char> hvs,hfs;CGprogram hvp=nullptr,hfp=nullptr;CGparameter hmvp=nullptr;void* hvc=nullptr;u32 hfo=0;
 int hpSlot=-1,huSlot=-1,hu2Slot=-1,hlSlot=-1,hdUnit=-1,htUnit=-1;
 if(WOT_HANGAR273){
  if(!read(dir+"/hangar273.vpo",hvs)||!read(dir+"/hangar273.fpo",hfs)||!valid(hvs,0x1b5b)||!valid(hfs,0x1b5c)){log("Garage Cg container invalid");return 7;}
  hvp=(CGprogram)hvs.data();hfp=(CGprogram)hfs.data();cellGcmCgInitProgram(hvp);cellGcmCgInitProgram(hfp);void* hfc=nullptr;u32 hvn=0,hfn=0;cellGcmCgGetUCode(hvp,&hvc,&hvn);cellGcmCgGetUCode(hfp,&hfc,&hfn);
  hmvp=cellGcmCgGetNamedParameter(hvp,"mvp");auto resource=[](CGprogram prog,const char* name,int base){auto par=cellGcmCgGetNamedParameter(prog,name);return par?int(cellGcmCgGetParameterResource(prog,par))-base:-1;};
  hpSlot=resource(hvp,"p",CG_ATTR0);huSlot=resource(hvp,"uv",CG_ATTR0);hu2Slot=resource(hvp,"uv2",CG_ATTR0);hlSlot=resource(hvp,"lightRgb",CG_ATTR0);hdUnit=resource(hfp,"diffuseMap",CG_TEXUNIT0);htUnit=resource(hfp,"detailMap",CG_TEXUNIT0);
  auto ok=[](int a){return a>=0&&a<=15;};if(!hmvp||!hvc||!hfc||!hvn||!hfn||!ok(hpSlot)||!ok(huSlot)||!ok(hu2Slot)||!ok(hlSlot)||!ok(hdUnit)||!ok(htUnit)||hdUnit==htUnit||hpSlot==huSlot||hpSlot==hu2Slot||hpSlot==hlSlot||huSlot==hu2Slot||huSlot==hlSlot||hu2Slot==hlSlot){log("Garage Cg parameters invalid");return 7;}
  void* hfbuf=gpu(hfn,hfo);if(!hfbuf)return 7;std::memcpy(hfbuf,hfc,hfn);log("Hangar273 dual UV Cg ready");
 }
 Image garageDetail;u32 garageLightOffset=0;size_t garageShell=0;bool garageLit=false;
 std::vector<size_t> treeDrawOrder;
 std::vector<Buffer> buffers;std::map<std::string,Image> images;std::vector<Bounds241> bounds;std::vector<void*> owned;
 std::unique_ptr<TextureCache22> cachePtr;
 Image shotImage,blob;Buffer fx,sh;Effects295 particles;BattleVisual316 visuals;TankVertex* fxVertices=nullptr;TankVertex* shV=nullptr;
 auto farIx=farTerrainIndices();u32 farOffset=0;bool shadow=false,inHangar=false;unsigned sceneFence=0x27000000;
 TankPhysics23 initialBody;
 auto updateDamage=[&](const DamageSpan24& s,bool show){auto* dst=buffers[s.batch].indices+s.first;const auto& ix=scene.batches[s.batch].indices;if(show)std::copy_n(ix.data()+s.first,s.count,dst);else std::fill_n(dst,s.count,uint16_t(0));};
 Hud26 hud;Image hudImage;int mapPreview357=-1;Buffer hudBuffer;TankVertex* hudVertices=nullptr;bool hudReady=false;
 if(WOT_HUD26&&stage==24){if(uploadImage(dir+"/hud26_a128.hbtx",hudImage)){hudImage.alphaRef=1;hudVertices=static_cast<TankVertex*>(gpu(Hud26::MaxQuads*4*sizeof(TankVertex),hudBuffer.v));auto* ix=static_cast<uint16_t*>(gpu(Hud26::MaxQuads*6*sizeof(uint16_t),hudBuffer.i));if(hudVertices&&ix){for(unsigned j=0;j<Hud26::MaxQuads;j++){unsigned a=j*4;const unsigned k[6]={0,1,2,0,2,3};for(unsigned i=0;i<6;i++)ix[j*6+i]=uint16_t(a+k[i]);}hudReady=true;}}log(hudReady?"HUD26 atlas ready":"HUD26 unavailable; world rendering preserved");}
 FramePacer316 pacer;auto waitFrame=[&](){if(!WOT_BLOCK316)return;while(running){double delay=pacer.remaining(now());if(delay<=0)break;sysUtilCheckCallback();usleep(unsigned(std::min(2000.0,delay*1000000.0)));}pacer.begin(now());};
 #if WOT_TEAMS350
 BattlePlan350 battlePlan;
#endif
 LanguageMenu363 languagePicker;StickInput startupInput;
 int back=0;bool pending=false;Loading30 loading;Image loadingImage;bool loadingReady=false;double loadingLast=-1;unsigned loadingShown=101;bool loadingHasImage=false;
 if(WOT_LOADING30&&hudReady){loadingReady=allocateImage(768,432,loadingImage);log(loadingReady?"loading30 background buffer ready":"loading30 background allocation failed; dark screen fallback");}
 // Render independently of the old/new scene; the same framebuffer flip index is shared with gameplay.
 auto presentLoading=[&](bool force=false,bool failed=false){
  if(!WOT_LOADING30||!hudReady||!running)return;
  sysUtilCheckCallback();if(!running)return;
  const double t=now();if(!force&&(loading.percent==loadingShown||(loadingLast>=0&&t-loadingLast<.075)))return;
  if(pending){while(gcmGetFlipStatus()!=0&&running){usleep(200);sysUtilCheckCallback();}pending=false;if(!running)return;}
  waitFrame();if(!running)return;if(languagePicker.open)languagePicker.compose(hud);else loading.compose(hud,loadingHasImage,failed);
  std::memcpy(hudVertices,hud.v.data(),hud.count*4*sizeof(TankVertex));asm volatile("sync" ::: "memory");
  surface(color[back],depth,res.width,res.height);float scale[4]={res.width*.5f,-res.height*.5f,.5f,0},offset[4]={res.width*.5f,res.height*.5f,.5f,0};
  rsxSetViewport(ctx,0,0,res.width,res.height,0,1,scale,offset);rsxSetScissor(ctx,0,0,res.width,res.height);rsxSetColorMask(ctx,GCM_COLOR_MASK_R|GCM_COLOR_MASK_G|GCM_COLOR_MASK_B|GCM_COLOR_MASK_A);rsxSetColorMaskMrt(ctx,0);rsxSetDepthTestEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetCullFaceEnable(ctx,GCM_FALSE);rsxSetBlendEnable(ctx,GCM_FALSE);rsxSetClearColor(ctx,0xff151410);rsxClearSurface(ctx,GCM_CLEAR_R|GCM_CLEAR_G|GCM_CLEAR_B|GCM_CLEAR_A);for(int i=0;i<8;++i)rsxSetViewportClip(ctx,i,res.width,res.height);
  auto* native=reinterpret_cast<CellGcmContextData*>(ctx);cellGcmSetVertexProgram(native,vp,vc);cellGcmSetFragmentProgram(native,fp,fo);RMat identity{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};cellGcmSetVertexProgramParameter(native,mvp,identity.m);if(trackParam){float zero[4]={};cellGcmSetVertexProgramParameter(native,trackParam,zero);}if(hudParam){float ui[4]={1,0,0,0};cellGcmSetVertexProgramParameter(native,hudParam,ui);}rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
  rsxBindVertexArrayAttrib(ctx,posSlot,0,hudBuffer.v,sizeof(TankVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,uvSlot,0,hudBuffer.v+offsetof(TankVertex,u),sizeof(TankVertex),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
  auto drawLoading=[&](const Image& im,u32 first,u32 count){if(!count)return;cellGcmSetAlphaTestEnable(native,im.alphaRef?1:0);if(im.alphaRef)cellGcmSetAlphaFunc(native,0x0206,im.alphaRef);rsxLoadTexture(ctx,unit,&im.tex);rsxTextureControl(ctx,unit,GCM_TRUE,0,0,GCM_TEXTURE_MAX_ANISO_1);rsxTextureFilter(ctx,unit,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);rsxTextureWrapMode(ctx,unit,GCM_TEXTURE_CLAMP_TO_EDGE,GCM_TEXTURE_CLAMP_TO_EDGE,GCM_TEXTURE_CLAMP_TO_EDGE,0,GCM_TEXTURE_ZFUNC_LESS,0);rsxBindVertexArrayAttrib(ctx,posSlot,0,hudBuffer.v+first*4*sizeof(TankVertex),sizeof(TankVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,uvSlot,0,hudBuffer.v+first*4*sizeof(TankVertex)+offsetof(TankVertex,u),sizeof(TankVertex),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,hudBuffer.i,count*6,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);};
  if(loadingHasImage)drawLoading(loadingImage,0,1);
  rsxSetBlendEnable(ctx,GCM_TRUE);rsxSetBlendEquation(ctx,GCM_FUNC_ADD,GCM_FUNC_ADD);rsxSetBlendFunc(ctx,0x0302,0x0303,GCM_ONE,GCM_ZERO);const unsigned first=loadingHasImage?1:0;drawLoading(hudImage,first,hud.count-first);rsxSetBlendEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);rsxSetDepthTestEnable(ctx,GCM_TRUE);
  gcmResetFlipStatus();if(gcmSetFlip(ctx,back)){log("loading30 flip failed");running=false;return;}rsxFlushBuffer(ctx);gcmSetWaitFlip(ctx);pending=true;back^=1;
  // The HUD buffer must not be overwritten by the next checkpoint until this draw is complete.
  while(gcmGetFlipStatus()!=0&&running){usleep(200);sysUtilCheckCallback();}if(!running)return;pending=false;
  loadingLast=now();loadingShown=loading.percent;if(languagePicker.open)return;char msg[144];std::snprintf(msg,sizeof msg,"loading30 target=%s progress=%u stage=%s",loading.garage?"hangar":"battle",loading.percent,loading.label);log(msg);
 };
 auto beginLoading=[&](bool garage){if(!WOT_LOADING30)return;loading.begin(garage);
#if WOT_TEAMS350
 loading.roster=&battlePlan;
#endif
loadingLast=-1;loadingShown=101;loadingHasImage=false;
  if(loadingReady){std::vector<unsigned char> b;std::string path=dir+(garage?"/loading30_hangar.hbtx":"/loading30_battle.hbtx");
#if WOT_TEAMS350
   if(!garage)path=base+"/Texture/"+(battlePlan.map?std::string(MapData356::get(battlePlan.map).id)+"/":"")+"loading30_battle.hbtx";
#endif
   if(read(path,b)&&validImage(b,768,432)){copyImage(b,loadingImage);loadingHasImage=true;}else log("loading30 original background missing or corrupt");}
  presentLoading(true);
 };
 auto progress=[&](unsigned p,const char* label,bool force=false){if(WOT_LOADING30){loading.set(p,label);presentLoading(force);}};
 auto showLoadError=[&](){if(!WOT_LOADING30||!running)return;presentLoading(true,true);const double end=now()+3.;while(running&&now()<end){sysUtilCheckCallback();usleep(10000);}};
 Spectator360 spectator;
 auto unloadScene=[&](){
  spectator=Spectator360{};
  sceneAllocations=nullptr;
  cachePtr.reset(); // joins the reader before releasing resource storage
  rsxFinish(ctx,++sceneFence);
  for(auto it=owned.rbegin();it!=owned.rend();++it)rsxFree(*it);
  char msg[128];std::snprintf(msg,sizeof msg,"scene27 unloaded=%s gpu_allocations=%u gpu_bytes=%u",inHangar?"hangar":"battle",unsigned(owned.size()),unsigned(sceneGpuBytes));log(msg);
  owned.clear();sceneGpuBytes=0;treeDrawOrder.clear();buffers.clear();images.clear();bounds.clear();scene=RsxScene{};trees=Trees224{};combat=Combat24{};bots=Bots25{};
  particles=Effects295{};visuals=BattleVisual316{};garageDetail=Image{};garageLightOffset=0;garageLit=false;garageShell=0;shotImage=Image{};blob=Image{};fx=Buffer{};sh=Buffer{};fxVertices=nullptr;shV=nullptr;shadow=false;envBase=envEnd=0;
 };
 const VehicleSpec320* selectedVehicle=nullptr;
#if WOT_FRONTEND340
 Economy340 economy;Frontend340 frontend;VehicleSpec320 selectedBuild{};const std::string economyPath=base+"/Save/economy340.dat";
#endif
#if WOT_USSR320
 VehicleChoice320 vehicleChoice;VehicleMenu320 vehicleMenu;const std::string vehiclePath=base+"/Save/vehicle320.dat";vehicleChoice.load(vehiclePath);selectedVehicle=&VehicleCatalog320::get(vehicleChoice.selected);{char msg[160];std::snprintf(msg,sizeof msg,"vehicle320 selected=%u id=%s mesh=%s",vehicleChoice.selected,selectedVehicle->id,selectedVehicle->mesh);log(msg);}
#endif
 Session27 session;const bool sessionEnabled=WOT_SESSION27&&hudReady;
 if(WOT_SESSION27&&!hudReady){log("Stage27 requires HUD");return 9;}
 ioPadInit(7);sysUtilRegisterCallback(0,event,nullptr);
 if(WOT_BLOCK316&&!languageKnown){
  auto pollLanguage=[](StickInput& input){padData p{};if(ioPadGetData(0,&p)==0&&p.len>=8){input.up=p.BTN_UP;input.down=p.BTN_DOWN;input.left=p.BTN_LEFT;input.right=p.BTN_RIGHT;input.cross=p.BTN_CROSS;input.triangle=p.BTN_TRIANGLE;}};
  StickInput input;pollLanguage(input);languagePicker.show(input,true);log("languages363 first-run choice required");presentLoading(true);
  while(running&&languagePicker.open){cellSysutilCheckCallback();pollLanguage(input);languagePicker.update(input,paused);if(languagePicker.open)presentLoading(true);}
  if(!running){ioPadEnd();cellSysutilUnregisterCallback(0);return 0;}
  startupInput=input;session.update(startupInput,true);
#if WOT_FRONTEND340
  frontend.previous=startupInput;
#endif
  log(Language363::current==Language363::English?"languages363 saved English":"languages363 saved Russian");
 }else if(WOT_BLOCK316)log(Language363::current==Language363::English?"languages363 loaded English":"languages363 loaded Russian");

 auto loadScene=[&](bool garage)->bool{try{
  loadOperation364="begin";loadAsset364[0]=0;loadBatch364=0;loadRequest364=0;
  mapPreview357=-1;
#if WOT_TEAMS350
  // unloadScene has already joined the previous reader before changing paths.
  MapSpace356::active=garage?0:battlePlan.map;
  if(!garage&&hudReady){std::vector<unsigned char> bytes;
   if(!read(dir+"/minimap356_a001.hbtx",bytes)||!Minimap356::patch(bytes,hudImage.pixels,2048,1024)){log("Map minimap missing or invalid");return false;}
   asm volatile("sync" ::: "memory");rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
  }
  if(!garage){char msg[120];std::snprintf(msg,sizeof msg,"maps356 selected=%u id=%s",MapSpace356::active,MapSpace356::current().id);log(msg);}
#endif
  auto memoryPoint=[&](const char* phase){sys_memory_info_t mem{};sys_memory_get_user_memory_size(&mem);size_t geometry=GeometryMemory364::bytes(scene);char msg[220];std::snprintf(msg,sizeof msg,"load360 phase=%s map=%u system_free=%u cpu_geometry=%u gpu_scene=%u batches=%u",phase,unsigned(MapSpace356::active),mem.available_user_memory,unsigned(geometry),unsigned(sceneGpuBytes),unsigned(scene.batches.size()));log(msg);memory364(phase,geometry,scene.batches.size());};
  memoryPoint("begin");
  progress(5,u8"ЧТЕНИЕ РЕСУРСОВ",true);if(!running)return false;
  {char msg[180];std::snprintf(msg,sizeof msg,"scene32 begin target=%s selected=%s mesh=%s",garage?"hangar":"battle",selectedVehicle?selectedVehicle->id:"legacy IS",selectedVehicle?selectedVehicle->mesh:"is.hbm");log(msg);}
  inHangar=garage;sceneAllocations=&owned;cachePtr=std::make_unique<TextureCache22>();auto& cache=*cachePtr;
  size_t streamedVertices364=0,streamedBatches364=0;
  auto uploadWorld364=[&](RBatch& b,size_t j){
   if(!running)return false;
   loadOperation364="world-stream-rsx";loadBatch364=unsigned(j);std::snprintf(loadAsset364,sizeof loadAsset364,"%s",b.texture.c_str());
   if(buffers.size()<=j)buffers.resize(j+1);
   auto& v=buffers[j];
   void* a=gpu(b.vertices.size()*sizeof(TankVertex),v.v);void* i=gpu(b.indices.size()*2,v.i);if(!a||!i)return false;
   std::memcpy(a,b.vertices.data(),b.vertices.size()*sizeof(TankVertex));std::memcpy(i,b.indices.data(),b.indices.size()*2);v.n=b.indices.size();v.indices=static_cast<uint16_t*>(i);
   streamedVertices364+=b.vertices.capacity()*sizeof(TankVertex);++streamedBatches364;std::vector<TankVertex>().swap(b.vertices);return true;
  };
  loadOperation364="scene-geometry";
  if(garage){if(!hangar.load(dir,scene,[&](unsigned done,unsigned total){progress(Loading30::span(5,27,done,total),u8"ГЕОМЕТРИЯ АНГАРА");},selectedVehicle)){log("Original hangar load failed");return false;}}
  else{
   if(!scene.load(dir,[&](unsigned done,unsigned total){progress(Loading30::span(5,19,done,total),u8"ГЕОМЕТРИЯ КАРТЫ");},selectedVehicle,WOT_BLOCK316?UploadBatch364(uploadWorld364):UploadBatch364{})){log("Resource load failed");return false;}
   #if WOT_TEAMS350
   {std::vector<const VehicleSpec320*> models;for(unsigned i=1;i<battlePlan.count();++i)models.push_back(&battlePlan.spec(i));if(!scene.addTankModels(dir,models)){log("team model load failed");return false;}bots.configure(battlePlan);}
#endif
   if(WOT_CONTROLS312&&!scene.controls.load(dir+"/controls312.hbc")){log("Controls312 descriptor invalid or missing");return false;}
   if(WOT_BLOCK316&&!ammo.load(dir+"/ammo316.hbs")){log("Original ammo descriptor invalid or missing");return false;}
   if(selectedVehicle){ammo.configure(*selectedVehicle);scene.controls.minPitch=selectedVehicle->pitchMin;scene.controls.maxPitch=selectedVehicle->pitchMax;scene.controls.yawRate=selectedVehicle->yawRate;scene.controls.pitchRate=selectedVehicle->pitchRate;combat.reloadSeconds=selectedVehicle->reload;combat.shotSpeed=ammo.shells[ammo.selected].speed;combat.shotGravity=ammo.shells[ammo.selected].gravity;combat.clipSize=scene.vehicle?scene.vehicle->clipCount:1;combat.clipInterval=scene.vehicle?scene.vehicle->clipInterval:.1f;combat.shotDamage=ammo.shells[ammo.selected].damage;combat.shotPenetration=ammo.shells[ammo.selected].penetration;combat.shotHE=ammo.shells[ammo.selected].kind==2;combat.shotRange=ammo.shells[ammo.selected].range;}
   memoryPoint("geometry");
   if(WOT_HOTFIX296)log("battle-load 1/6: geometry decoded");progress(20,u8"РАСТИТЕЛЬНОСТЬ И ФИЗИКА",true);
   while(envBase<scene.batches.size()&&scene.batches[envBase].kind<4)++envBase;envEnd=scene.batches.size();
   if((stage==224||stage==23||stage==24)&&!trees.load(dir+"/trees224.htr",scene.batches)){log("Tree mesh load failed");return false;}
   treeDrawOrder.reserve(trees.instances.size());for(size_t j=0;j<trees.instances.size();++j)treeDrawOrder.push_back(j);std::stable_sort(treeDrawOrder.begin(),treeDrawOrder.end(),[&](size_t a,size_t b){return trees.instances[a].species<trees.instances[b].species;});
   if(stage==23||stage==24){if(!scene.enablePhysics(dir)){log("Physics load/spawn failed");return false;}char msg[120];std::snprintf(msg,sizeof msg,"Physics ready: %u colliders; spawn %.2f %.2f",unsigned(scene.collision.boxes.size()),scene.x,scene.z);log(msg);}
   if(stage==24&&!combat.load(dir+"/damage24.hds",scene,envBase,envEnd,trees.instances.size())){log("Damage resource validation failed");return false;}
   progress(25,u8"СОЗДАНИЕ ПРОТИВНИКОВ",true);
   if(WOT_BOTS25&&stage==24){char msg[80];auto n=bots.spawn(height,scene.collision,scene.body,WOT_SESSION27!=0);if(WOT_BLOCK316&&n!=
#if WOT_TEAMS350
 battlePlan.count()-1
#else
 Bots25::Count
#endif
 ){log("Original spawn points unavailable for full training roster; battle cancelled");return false;}combat.repeatTrigger=WOT_SESSION27!=0;std::snprintf(msg,sizeof msg,"Bots25 spawned=%u",n);log(msg);if(WOT_BLOCK316){std::snprintf(msg,sizeof msg,"CTF player spawn %.2f,%.2f yaw=%.3f",scene.body.x,scene.body.z,scene.body.yaw);log(msg);for(const auto& b:bots.bots){std::snprintf(msg,sizeof msg,"CTF opponent spawn %.2f,%.2f yaw=%.3f",b.body.x,b.body.z,b.body.yaw);log(msg);}}}initialBody=scene.body;
#if WOT_TEAMS350
   progress(26,u8"НАВИГАЦИЯ ТАНКОВ",true);
   if(!bots.prepareNavigation(height,scene.collision,[&](unsigned done,unsigned total){progress(Loading30::span(26,28,done,total),u8"НАВИГАЦИЯ ТАНКОВ");})){log("AI navigation preparation failed");return false;}
   {char msg[180];std::snprintf(msg,sizeof msg,"ai351 navigation ready cells=%u heap_bytes=%u preplanned=%u failed=%u",unsigned(bots.navigation.cells.size()),unsigned(bots.navigation.bytes()),bots.navigation.completed,bots.navigation.failed);log(msg);}
#endif
   if(WOT_HOTFIX296)log("battle-load 2/6: physics and bots ready");
  }
  memoryPoint("navigation");
  progress(28,u8"МОДЕЛИ И ТЕКСТУРЫ",true);unsigned batchDone=0;
  loadOperation364="upload-tables";
  buffers.resize(scene.batches.size());owned.reserve(scene.batches.size()*4+512);
  auto keepIndices=GeometryMemory364::retainedIndices(scene.batches.size(),combat.spans);
  const size_t geometryBefore=GeometryMemory364::bytes(scene);size_t geometryReleased=0,outlineWorkspace=0;
  {
   Outline316::Workspace workspace;
   // Upload and release world data first, before allocating tank outline scratch.
   // Original batch indices, damage spans and draw ordering remain unchanged.
   for(unsigned pass=0;pass<2;++pass)for(size_t j=0;j<scene.batches.size();++j){auto& b=scene.batches[j];bool tank=b.kind>=1&&b.kind<=3;if(tank!=(pass==1))continue;
    if(!running)return false;
    loadBatch364=unsigned(j);std::snprintf(loadAsset364,sizeof loadAsset364,"%s",b.texture.c_str());loadOperation364="geometry-rsx";
    if(!b.bounds.valid)b.bounds=Bounds241::from(b.vertices);
    auto& v=buffers[j];if(!v.indices){void* a=gpu(b.vertices.size()*sizeof(TankVertex),v.v);void* i=gpu(b.indices.size()*2,v.i);if(!a||!i)return false;
     std::memcpy(a,b.vertices.data(),b.vertices.size()*sizeof(TankVertex));std::memcpy(i,b.indices.data(),b.indices.size()*2);v.n=b.indices.size();v.indices=static_cast<uint16_t*>(i);}
    if(WOT_BLOCK316&&!garage&&tank){loadOperation364="outline-workspace";loadRequest364=b.vertices.size()*32;
     const auto& normals=Outline316::normals(b,workspace);outlineWorkspace=std::max(outlineWorkspace,workspace.bytes());loadOperation364="outline-rsx";
     auto* dst=gpu(normals.size()*sizeof(RVec),v.normal);if(!dst)return false;std::memcpy(dst,normals.data(),normals.size()*sizeof(RVec));}
    if(WOT_BLOCK316&&!garage)geometryReleased+=GeometryMemory364::release(b,keepIndices[j]!=0);
    progress(Loading30::span(28,garage?50:48,++batchDone,scene.batches.size()),u8"МОДЕЛИ И ТЕКСТУРЫ");
   }
  } // Outline scratch is no longer needed by texture loading or gameplay.
  {char msg[256];std::snprintf(msg,sizeof msg,"memory364 geometry_before=%u streamed_vertices=%u streamed_batches=%u released=%u retained=%u outline_workspace=%u texture_workspace=%u",unsigned(geometryBefore),unsigned(streamedVertices364),unsigned(streamedBatches364),unsigned(geometryReleased),unsigned(GeometryMemory364::bytes(scene)),unsigned(outlineWorkspace),unsigned(sizeof imageWorkspace364));log(msg);}
  memoryPoint("geometry-uploaded");batchDone=0;
  for(auto& b:scene.batches){if(!running)return false;loadBatch364=batchDone;
   if(b.kind!=0&&!images.count(b.texture)){Image im;if(!uploadImage(dir+"/"+b.texture,im)){log("Texture upload failed");return false;}loadOperation364="texture-table";images.emplace(b.texture,im);}
   progress(Loading30::span(garage?50:48,garage?85:68,++batchDone,scene.batches.size()),u8"МОДЕЛИ И ТЕКСТУРЫ");}
  memoryPoint("gpu-models");
  if(WOT_HOTFIX296&&!garage)log("battle-load 3/6: model buffers and base textures ready");
  if(garage&&WOT_HANGAR273){progress(85,u8"ОСВЕЩЕНИЕ АНГАРА",true);
   size_t matches=0;for(size_t j=0;j<scene.batches.size();++j)if(scene.batches[j].texture=="hg27_original.hbtx"){garageShell=j;++matches;}
   std::vector<HangarLightVertex273> extra;if(matches!=1||!loadHangarLight273(dir+"/hangar273.hgl",scene.batches[garageShell].vertices.size(),extra)||!uploadImage(dir+"/hg273_detail.hbtx",garageDetail)){log("Garage light or UV1 load failed");return false;}
   auto* dst=gpu(extra.size()*sizeof(HangarLightVertex273),garageLightOffset);if(!dst)return false;std::memcpy(dst,extra.data(),extra.size()*sizeof(HangarLightVertex273));garageLit=true;char msg[128];std::snprintf(msg,sizeof msg,"hangar273 uv1=1 static_light_vertices=%u detail=%ux%u",unsigned(extra.size()),unsigned(garageDetail.tex.width),unsigned(garageDetail.tex.height));log(msg);
  }
  progress(garage?94:69,u8"ПОДГОТОВКА ОБЪЕКТОВ",true);
  if(perf){bounds.reserve(scene.batches.size());for(const auto& b:scene.batches)bounds.push_back(b.bounds.valid?b.bounds:Bounds241::from(b.vertices));}
  if(!garage){
   progress(72,u8"БОЕВЫЕ РЕСУРСЫ",true);
   if(stage==24){combat.apply(scene,updateDamage,true);if(!uploadImage(dir+"/shot24.hbtx",shotImage))return false;fxVertices=static_cast<TankVertex*>(gpu((WOT_BOTS25?18*(Bots25::Count+1):18)*sizeof(TankVertex),fx.v));auto* ip=static_cast<uint16_t*>(gpu((WOT_BOTS25?72*(Bots25::Count+1):72)*sizeof(uint16_t),fx.i));if(!fxVertices||!ip)return false;const uint16_t oct[]={0,2,3,0,3,4,0,4,5,0,5,2,1,3,2,1,4,3,1,5,4,1,2,5};for(int j=0;j<(WOT_BOTS25?3*(Bots25::Count+1):3);j++)for(int i=0;i<24;i++)ip[j*24+i]=uint16_t(oct[i]+6*j);fx.n=WOT_BOTS25?72*(Bots25::Count+1):72;}
   if(WOT_HOTFIX296)log("battle-load 4/6: combat resources ready; effects use shared HUD atlas");
   progress(77,u8"ТЕКСТУРЫ МЕСТНОСТИ",true);
   if(!cache.init(dir,scene,images,[&](unsigned done,unsigned total){progress(Loading30::span(77,96,done,total),u8"ТЕКСТУРЫ МЕСТНОСТИ");})){log("Terrain cache init failed");return false;}
   memoryPoint("terrain-cache");
   if(WOT_HOTFIX296)log("battle-load 5/6: terrain cache ready");
#if WOT_ASYNC243
   log(cache.reader.enabled?"Async terrain reader ready":"Async terrain reader failed; synchronous fallback");
#endif
   progress(97,u8"ФИНАЛЬНАЯ ПОДГОТОВКА",true);
   void* farPtr=gpu(farIx.size()*2,farOffset);if(!farPtr)return false;std::memcpy(farPtr,farIx.data(),farIx.size()*2);
   shadow=stage>=19;if(shadow){if(!uploadImage(dir+"/blob22.hbtx",blob))return false;shV=static_cast<TankVertex*>(gpu(81*sizeof(TankVertex),sh.v));std::vector<uint16_t> shI;for(int j=0;j<8;j++)for(int i=0;i<8;i++){uint16_t a=j*9+i,c=a+9;shI.insert(shI.end(),{a,c,uint16_t(a+1),uint16_t(a+1),c,uint16_t(c+1)});}void* ptr=gpu(shI.size()*2,sh.i);if(!shV||!ptr)return false;std::memcpy(ptr,shI.data(),shI.size()*2);sh.n=shI.size();}
   log("Terrain cache ready: 9x512 + 16x256 + 24x128 + 100x64");
   if(WOT_HOTFIX296)log("battle-load 6/6: all battle resources ready");
  }
  if(!running)return false;sceneAllocations=nullptr;asm volatile("sync" ::: "memory");char msg[160];std::snprintf(msg,sizeof msg,"scene27 loaded=%s batches=%u terrain_tiles=%u colliders=%u gpu_allocations=%u gpu_bytes=%u",garage?"hangar":"battle",unsigned(scene.batches.size()),unsigned(scene.terrain.count()),unsigned(scene.collision.boxes.size()),unsigned(owned.size()),unsigned(sceneGpuBytes));log(msg);return true;
 }catch(const std::bad_alloc&){log("load360 CPU allocation failed; scene will be released");memory364("bad-alloc",GeometryMemory364::bytes(scene),scene.batches.size());return false;}};
 Settings311 settings;SettingsMenu311 settingsMenu;const std::string legacySettingsPath="/dev_hdd0/game/WOTL00001/settings311.dat",settingsPath=WOT_BLOCK316?base+"/Save/settings311.dat":legacySettingsPath;if(WOT_SETTINGS311){auto source=settings.load(settingsPath);if(WOT_BLOCK316&&source==Settings311::Defaults){Settings311 old;if(old.load(legacySettingsPath)!=Settings311::Defaults){settings=old;source=Settings311::Primary;if(settings.save(settingsPath))log("settings migrated to Save");else log("settings migration write failed");}}log(source==Settings311::Primary?"settings311 loaded":source==Settings311::Backup?"settings311 recovered backup":"settings311 defaults (missing or invalid save)");}
 Progress316 career;Round316 round;
#if WOT_TEAMS350
 BotChat350 chat;
 const std::string chatHistoryPath=base+"/Save/chat_history350.dat";chat.history.load(chatHistoryPath);
#endif
uint32_t pendingRound=0;bool progressError=false;const std::string legacyCareerPath="/dev_hdd0/game/WOTL00001/progress316.dat",careerPath=base+"/Save/progress316.dat";if(WOT_BLOCK316){auto source=career.load(careerPath);if(source==Settings311::Defaults){Progress316 old;if(old.load(legacyCareerPath)!=Settings311::Defaults){career=old;source=Settings311::Primary;if(LocalStore316::save(careerPath,career))log("progress migrated to Save");else log("progress migration write failed");}}log(source==Settings311::Primary?"progress316 loaded":source==Settings311::Backup?"progress316 recovered backup":"progress316 defaults");log("Frame limit: 30 FPS; monotonic deadline plus VSYNC; no catch-up burst");}
 #if WOT_FRONTEND340
 if(!economy.load(economyPath,career,vehicleChoice)){log("economy340 recovery/migration failed; existing records retained");beginLoading(true);showLoadError();ioPadEnd();sysUtilUnregisterCallback(0);return 9;}career=economy.career;vehicleChoice.selected=economy.selected;
 if(economy.owns(economy.selected))economy.configure(selectedBuild);else selectedBuild=LoadoutData340::stock(economy.selected).spec;selectedVehicle=&selectedBuild;{char msg[220];std::snprintf(msg,sizeof msg,"frontend340 ready selected=%u id=%s mesh=%s research_nodes=%u loadouts=%u teams350=%u",economy.selected,selectedVehicle->id,selectedVehicle->mesh,ResearchData340::Count,LoadoutData340::Count,unsigned(WOT_TEAMS350));log(msg);}
 log("nations355 ready: USSR=65 Germany=60 USA=61 France=38 UK=25 China=4 economy=WTE4/16384 legacy=WTE1/WTE2/WTE3 HUD=2048x1024 shared_dead_contours=1");
#endif
 auto reserveRound=[&](uint32_t& id){
#if WOT_FRONTEND340
 bool ok=economy.reserve(economyPath,id);career=economy.career;return ok;
#else
 return career.reserve(careerPath,id);
#endif
 };
 auto settleRound=[&](Round316& result){
#if WOT_FRONTEND340
 bool ok=economy.settle(economyPath,result);career=economy.career;return ok;
#else
 return career.settle(careerPath,result);
#endif
 };
 beginLoading(sessionEnabled);
 if(!loadScene(sessionEnabled)){log("Initial scene load failed");showLoadError();unloadScene();ioPadEnd();sysUtilUnregisterCallback(0);return 9;}
 if(sessionEnabled)log("Session27 original garage ready; balance271 training");
#if WOT_AUDIO28
 progress(98,u8"ЗАГРУЗКА ЗВУКА",true);
 Audio28 audio;
#if WOT_SETTINGS311 && WOT_AUDIO282
 audio.setVolumes(settings.music/100.f,settings.effects/100.f,settings.voice/100.f);
#endif
 bool audioReady=audio.start(dir);if(!audioReady)audio.close();
 {char m[160];std::snprintf(m,sizeof m,"audio28 ready=%u rc=0x%08x pcm_bytes=%u output=48000 stereo",unsigned(audioReady),unsigned(audio.rc),unsigned(audio.mixer.bytes));log(m);}
 #if WOT_BLOCK316
 BattleSound316 soundCues;
#endif
 unsigned aRound=0,aSelection=0,aShots=0,aImpacts=0,aHits=0,aBotHits=0,aDead=0,aContacts=0,aIncoming=0;int aMode=-1;bool aStarted=false;std::array<unsigned,Bots25::Count> aBotShots{},aBotImpacts{};
#endif
 progress(100,u8"ГОТОВО",true);
 asm volatile("sync" ::: "memory");log("GPU resources uploaded");double last=now();int exitCode=0;unsigned frames=0;bool firstFrame=false;StickInput held=startupInput;bool fire=false; unsigned packets=0, empty=0, errors=0, moving=0;double measure=last;double sumWait=0,sumSim=0,sumCache=0,sumSubmit=0,sumOther=0;unsigned totalCull=0;FrameStats244 frameStats;float displayFPS=WOT_BLOCK316?30.f:60.f;unsigned long long textureBinds=0,textureSkips=0;while(running){double loopStart=now();sysUtilCheckCallback();if(pending){while(gcmGetFlipStatus()!=0&&running){usleep(200);sysUtilCheckCallback();}if(!running)break;pending=false;}waitFrame();if(!running)break;double waitEnd=now();// A zero-length packet means no change, not button release.
 // Poll directly; connection-info queries must not reset a held button.
 padData packet{};
 int rc=ioPadGetData(0,&packet);
 if(rc==0){
  if(packet.len>=8){
   held.lx=packet.ANA_L_H;held.ly=packet.ANA_L_V;
   held.rx=packet.ANA_R_H;held.ry=packet.ANA_R_V;
   held.up=packet.BTN_UP;held.down=packet.BTN_DOWN;held.left=packet.BTN_LEFT;held.right=packet.BTN_RIGHT;
   held.l1=packet.BTN_L1;held.l2=packet.BTN_L2;held.r1=packet.BTN_R1;held.r2=packet.BTN_R2;held.triangle=packet.BTN_TRIANGLE;held.cross=packet.BTN_CROSS;held.start=packet.BTN_START;held.square=packet.BTN_SQUARE;fire=packet.BTN_R2;
   ++packets;
  }else ++empty;
 }else {held.clear();fire=false;++errors;}
 if(WOT_BLOCK316&&ammo.update(held,paused||settingsMenu.open||!session.combatActive())){combat.reload=combat.reloadSeconds;combat.clipSpent=0;log("ammo selection changed; reload started");}
 bool vehicleBlocked=false;
#if WOT_USSR320 && !WOT_FRONTEND340
 bool vehicleWasOpen=vehicleMenu.open;
 if(vehicleWasOpen&&vehicleMenu.update(held,paused,vehicleChoice,vehiclePath)){selectedVehicle=&VehicleCatalog320::get(vehicleChoice.selected);beginLoading(true);unloadScene();if(!loadScene(true)){log("Vehicle load failed");showLoadError();exitCode=9;running=false;break;}progress(100,u8"ГОТОВО",true);}
 if(!paused&&!vehicleWasOpen&&!settingsMenu.open&&inHangar&&held.square&&!session.prevSquare)vehicleMenu.show(vehicleChoice.selected,held);
 vehicleBlocked=vehicleWasOpen||vehicleMenu.open;
#endif
 #if WOT_FRONTEND340
 auto frontAction=frontend.update(held,paused||settingsMenu.open||!inHangar,economy,economyPath,float(now()-last));career=economy.career;
 if(frontAction==Frontend340::Exit)break;
 if(frontAction==Frontend340::Settings)settingsMenu.show(settings,held);
 if(frontAction==Frontend340::VehicleChanged){vehicleChoice.selected=economy.selected;beginLoading(true);unloadScene();if(economy.owns(economy.selected))economy.configure(selectedBuild);else selectedBuild=LoadoutData340::stock(economy.selected).spec;selectedVehicle=&selectedBuild;if(!loadScene(true)){log("frontend340 vehicle load failed");showLoadError();exitCode=9;running=false;break;}progress(100,u8"ГОТОВО",true);}
 vehicleBlocked=inHangar&&(frontend.modal()||frontAction!=Frontend340::Nothing);
#endif
 bool menuWasOpen=settingsMenu.open;bool settingsApplied=false;
 if(WOT_SETTINGS311&&menuWasOpen)settingsApplied=settingsMenu.update(held,paused,settings,settingsPath);
 if(settingsApplied){log("settings311 saved and applied");
#if WOT_AUDIO282
 audio.setVolumes(settings.music/100.f,settings.effects/100.f,settings.voice/100.f);
#endif
 }
 bool transition=vehicleBlocked||menuWasOpen!=settingsMenu.open;
 if(sessionEnabled){auto prior=session;auto old=session.mode;
#if WOT_BLOCK316
 if(!paused&&!menuWasOpen&&session.mode==Session27::Result&&!round.settled&&held.square&&!session.prevSquare){settleRound(round);progressError=round.saveError;log(round.settled?"progress316 result retry saved":"progress316 result retry failed");}
#endif
 auto a=session.update(held,paused||menuWasOpen||vehicleBlocked||(WOT_FRONTEND340&&inHangar)||(WOT_BLOCK316&&session.mode==Session27::Result&&!round.settled));
#if WOT_FRONTEND340
 if(frontAction==Frontend340::StartBattle)a=session.begin();
#endif
 if(a==Session27::ShowSettings){settingsMenu.show(settings,held);transition=true;}if(a==Session27::Exit)break;
  if(WOT_BLOCK316&&a==Session27::Reset){
   if(session.mode==Session27::Battle){if(!reserveRound(pendingRound)){session=prior;session.update(held,true);a=Session27::None;progressError=true;log("progress316 reserve failed; battle not started");}else {progressError=false;
#if WOT_TEAMS350
 battlePlan.prepare(economy.selected,frontend.teamSize,frontend.randomBattle,uint32_t(pendingRound)^uint32_t(uint64_t(now()*1000000.0)),frontend.mapChoice);
#endif
 }}
   else if(old==Session27::Pause){round.observe(bots,combat);auto abandoned=round;abandoned.finish(Round316::Abandoned);if(!settleRound(abandoned)){session=prior;session.update(held,true);a=Session27::None;progressError=true;log("progress316 abandon save failed; scene retained");}else {round=abandoned;progressError=false;}}
  }
  if(a==Session27::Reset){bool garage=session.mode==Session27::Hangar;
#if WOT_TEAMS350
 if(garage&&!chat.saveHistory(chatHistoryPath))log("chat350 history save failed; retained in memory");
#endif
#if WOT_AUDIO28
 audio.update(-1,session.rounds,0,true);
#endif
   if(garage!=inHangar||(WOT_TEAMS350&&!garage)){beginLoading(garage);progress(2,u8"ВЫГРУЗКА ПРЕДЫДУЩЕЙ СЦЕНЫ",true);unloadScene();if(!loadScene(garage)){log("Scene transition failed");showLoadError();
#if WOT_TEAMS350
    if(!garage&&running){log("load360 recovering to hangar");unloadScene();session=prior;session.mode=Session27::Hangar;session.grace=0;frontend.window=Frontend340::None;garage=true;beginLoading(true);if(!loadScene(true)){log("load360 hangar recovery failed");showLoadError();exitCode=9;running=false;break;}}
    else
#endif
    {exitCode=9;running=false;break;}}progress(100,u8"ГОТОВО",true);if(!running)break;}
   else if(!garage){Session27::reset(scene,bots,combat,initialBody);particles=Effects295{};visuals=BattleVisual316{};combat.apply(scene,updateDamage,true);asm volatile("sync" ::: "memory");}
   if(WOT_BLOCK316&&!garage){ammo.refill();ammo.consumeInput(held);round.begin(pendingRound,bots);
#if WOT_TEAMS350
 if(!chat.saveHistory(chatHistoryPath))log("chat350 history save failed; retained in memory");
 chat.reset(battlePlan.seed);
#endif
bots.assignNames(uint32_t(pendingRound)^uint32_t(uint64_t(now()*1000000.0)));}
  }
  transition=transition||old!=session.mode;if(transition){char m[96];std::snprintf(m,sizeof m,"session27 mode=%u round=%u",unsigned(session.mode),session.rounds);log(m);}
 }else if(held.start)break;
 auto& cache=*cachePtr;double t=now();
 if(transition){last=t;measure=t;frames=packets=empty=errors=moving=0;frameStats.clear();cache.resetStats();textureBinds=textureSkips=0;sumWait=sumSim=sumCache=sumSubmit=sumOther=0;totalCull=0;}
 if(WOT_CONTROLS312&&(paused||settingsMenu.open||vehicleBlocked||transition||(sessionEnabled&&!session.active())))scene.controls.reset();
 if(inHangar&&!paused&&!settingsMenu.open&&!vehicleBlocked&&!transition)hangar.orbit(settings.aimX(held.aim()),float(t-last));
 if(!transition&&t>last&&t-last<.5)displayFPS=displayFPS*.9f+float(1/(t-last))*.1f;
 if(WOT_PERF244&&perf&&firstFrame&&!transition)frameStats.add((t-last)*1000.0);
 if(!paused&&!settingsMenu.open&&!vehicleBlocked&&(!sessionEnabled||(session.active()&&!transition))){
  if(WOT_BLOCK316&&sessionEnabled&&!session.combatActive()){scene.body.speed=0;scene.controls.reset();session.tick(float(t-last),bots);}
  else {
  float move=WOT_BLOCK316?-StickInput::axis(held.ly):held.move(),turn=WOT_BLOCK316?StickInput::axis(held.lx):held.turn();
  if(move||turn)++moving;
  auto previousBody=scene.body;float previousAim=scene.turret,previousElevation=scene.pitch;bool previousSniper=scene.sniper;
  if(WOT_BATTLE295){scene.sniper=held.l2&&bots.playerHP>0;move*=bots.playerModules.drive();turn*=bots.playerModules.traverse();if(bots.playerModules.track>0)scene.body.speed=0;}
  if(WOT_CONTROLS312){if(previousSniper!=scene.sniper)scene.controls.reset();if(WOT_BATTLE295&&bots.playerModules.track>0)scene.controls.steering=0;}
  if(WOT_BOTS25&&bots.playerHP<=0){move=turn=0;scene.body.speed=0;}
  if(!WOT_BOTS25||bots.playerHP>0)scene.step(move,turn,settings.aimX(held.aim())*(WOT_BATTLE295?bots.playerModules.aim()*(scene.sniper?.45f:1.f):1.f),settings.aimY(held.elevation())*(WOT_BATTLE295?bots.playerModules.aim()*(scene.sniper?.45f:1.f):1.f),float(t-last));
  bool actorContact=false;
#if WOT_TEAMS350
  actorContact=WOT_BOTS25&&bots.blocksPlayer(scene.body);
#else
  actorContact=WOT_BOTS25&&bots.blocksPlayer(scene.x,scene.z);
#endif
  if(actorContact){scene.body=previousBody;scene.body.speed=0;scene.x=scene.body.x;scene.z=scene.body.z;scene.yaw=scene.body.yaw;}
  if(stage==24){RVec start{},dir{};bool valid=scene.muzzle(start,dir);unsigned beforeShots=combat.shots;if(WOT_BATTLE295){float dt=std::clamp(float(t-last),0.f,.1f);float aimMotion=settings.aimX(held.aim());if(scene.controls.enabled&&dt>0)aimMotion=std::min(1.f,std::abs(std::remainder(scene.turret-previousAim,6.2831853f))/(dt*scene.controls.yawRate)+std::abs(scene.pitch-previousElevation)/(dt*scene.controls.pitchRate));bots.aimState.tick(scene.body.speed,scene.controls.enabled?scene.controls.steering:turn,aimMotion,dt,false,bots.playerModules.gun>0,scene.vehicle);combat.reloadSeconds=bots.playerModules.reload(scene.vehicle?scene.vehicle->reload:3.f);if(scene.vehicle){combat.shotSpeed=ammo.shells[ammo.selected].speed;combat.shotGravity=ammo.shells[ammo.selected].gravity;combat.clipSize=scene.vehicle?scene.vehicle->clipCount:1;combat.clipInterval=scene.vehicle?scene.vehicle->clipInterval:.1f;combat.shotDamage=ammo.shells[ammo.selected].damage;combat.shotPenetration=ammo.shells[ammo.selected].penetration;combat.shotHE=ammo.shells[ammo.selected].kind==2;combat.shotRange=ammo.shells[ammo.selected].range;}if(valid&&fire&&(!WOT_BLOCK316||ammo.available())&&combat.reload<=dt&&(!combat.previous||combat.repeatTrigger)&&(!sessionEnabled||session.grace<=0)&&bots.playerHP>0)dir=bots.aimState.direction(dir);}if(WOT_BLOCK316&&fire&&ammo.available()&&valid&&combat.reload<=std::clamp(float(t-last),0.f,.1f)&&(!combat.previous||combat.repeatTrigger))ammo.beforeShot();combat.stepTarget(scene.collision,height,fire&&(!WOT_BLOCK316||ammo.available())&&(!sessionEnabled||session.grace<=0)&&(!WOT_BOTS25||bots.playerHP>0),start,dir,valid,float(t-last),[&](RVec p){return WOT_BOTS25&&(WOT_BLOCK316?bots.hitBot(p,combat.v,int(WOT_FRONTEND340?combat.contactDamage:ammo.projectile().damage),WOT_FRONTEND340?combat.contactPenetration:ammo.projectile().penetration,WOT_FRONTEND340?combat.contactHE:(scene.vehicle?ammo.projectile().kind==2:ammo.inFlight==2)):bots.hitBot(p,combat.v));});if(WOT_BLOCK316&&combat.shots>beforeShots){ammo.shot();scene.body.shotImpulse(scene.turret);}if(WOT_BOTS25&&(!sessionEnabled||session.grace<=0))bots.step(height,scene.collision,scene.body,float(t-last),[&](const Bot25& b,RVec& p,RVec& d){return scene.tankMuzzle(b.body,b.aim,b.elevation,p,d);});if(WOT_BATTLE295){if(combat.shots!=beforeShots)bots.aimState.spread=scene.vehicle?std::max(.025f,scene.vehicle->dispersion*.04f):.025f;bots.tickBattle(height,scene.collision,scene.body,float(t-last),combat.shots);}bots.outgoing.tick(float(t-last));bots.incoming.tick(float(t-last));combat.tickFalls(scene.collision,float(t-last));if(sessionEnabled){auto old=session.mode;session.tick(float(t-last),bots);if(old!=session.mode)log("session27 battle ended");}}
 
  }
 }
#if WOT_BLOCK316
 if(sessionEnabled&&(session.mode==Session27::Battle||session.mode==Session27::Result))round.observe(bots,combat);
 if(sessionEnabled&&session.mode==Session27::Result&&round.id&&round.outcome==Round316::Unfinished){round.finish((WOT_TEAMS350&&bots.living(true)==0&&bots.living(false)==0)?Round316::Draw:(WOT_TEAMS350?bots.living(true)==0:bots.playerHP<=0)?Round316::Defeat:session.timedOut?Round316::Draw:Round316::Victory);settleRound(round);progressError=round.saveError;log(round.settled?"progress316 result saved":"progress316 result save failed; retry available");}
#endif
#if WOT_AUDIO28
 if(audioReady){int m=int(session.mode);
#if WOT_AUDIO282
  std::array<Audio28::BotSound,3> botSound{};std::array<float,3> nearestSound{{1e9f,1e9f,1e9f}};
  if(m==int(Session27::Battle)){for(unsigned j=0;j<bots.bots.size();++j){const auto& b=bots.bots[j];if(!b.spawned||b.hp<=0)continue;float dx=b.body.x-scene.x,dz=b.body.z-scene.z,dist=std::sqrt(dx*dx+dz*dz);if(dist>180.f)continue;for(unsigned slot=0;slot<botSound.size();++slot)if(dist<nearestSound[slot]){for(unsigned move=unsigned(botSound.size())-1;move>slot;--move){nearestSound[move]=nearestSound[move-1];botSound[move]=botSound[move-1];}nearestSound[slot]=dist;botSound[slot]={.22f/(1.f+dist/40.f),std::clamp((dx*std::cos(scene.yaw)-dz*std::sin(scene.yaw))/std::max(1.f,dist),-1.f,1.f),b.body.speed};break;}}}
  #if WOT_BLOCK316
  audio.update(m,session.rounds,scene.body.speed,paused||m==int(Session27::Pause),botSound,BattleSound316::burning(scene,bots),bots.playerHP>0);
#else
  audio.update(m,session.rounds,scene.body.speed,paused||m==int(Session27::Pause),botSound);
#endif
#else
  audio.update(m,session.rounds,scene.body.speed,paused||m==int(Session27::Pause));
#endif
#if WOT_BLOCK316
  if(aRound!=session.rounds)soundCues=BattleSound316{};
#endif
  if(aRound!=session.rounds){aRound=session.rounds;aStarted=false;aShots=aImpacts=aHits=aBotHits=aDead=aContacts=aIncoming=0;aBotShots.fill(0);aBotImpacts.fill(0);audio.event(AudioMixer28::Play,.38f);}
  if(m==int(Session27::Hangar)){unsigned focus=session.selection;
#if WOT_FRONTEND340
 focus=frontend.top+unsigned(frontend.window)*8+frontend.tab*64+frontend.cursor*128+frontend.setupRow*100000+frontend.nation*400000;
#endif
 if(aMode==m&&aSelection!=focus)audio.event(AudioMixer28::UI,.45f);aSelection=focus;}
#if WOT_BLOCK316
  if(aMode!=m&&m==int(Session27::Hangar))soundCues=BattleSound316{};
#endif
  if(m==int(Session27::Battle)||m==int(Session27::Result)){
#if WOT_BLOCK316
   soundCues.tick(scene,bots,float(t-last),[&](AudioMixer28::Id id,float gain){audio.event(id,gain);});
#endif
   if(combat.shots>aShots)audio.event(
#if WOT_BLOCK316
    AudioMixer28::Gun85,
#else
    AudioMixer28::Gun,
#endif
    .72f);
   if(combat.impacts>aImpacts)audio.event((bots.playerHits>aHits||bots.outgoing.contacts>aContacts)?
#if WOT_BLOCK316
    BattleSound316::impact(bots.outgoing.last.outcome)
#else
    AudioMixer28::Armor
#endif
    :AudioMixer28::Ground,.45f);
   if(bots.botHits>aBotHits||bots.incoming.contacts>aIncoming)audio.event(
#if WOT_BLOCK316
    BattleSound316::impact(bots.incoming.last.outcome),
#else
    AudioMixer28::Armor,
#endif
    .65f);
   if(bots.dead>aDead|| (m==int(Session27::Result)&&aMode!=m&&bots.playerHP<=0))audio.event(AudioMixer28::Death,.65f);
#if WOT_AUDIO282
   if(m==int(Session27::Battle)&&session.grace<=0&&!aStarted){aStarted=true;audio.event(aRound%2?AudioMixer28::Start1:AudioMixer28::Start2,.72f);}
   if(m==int(Session27::Result)&&aMode!=m&&!(WOT_BLOCK316&&session.timedOut))audio.event(bots.playerHP<=0?AudioMixer28::Defeat:AudioMixer28::Victory,.80f);
   else if(bots.dead>aDead)audio.event(bots.dead%2?AudioMixer28::Kill1:AudioMixer28::Kill2,.78f);
   else if(bots.playerHits>aHits)audio.event(bots.playerHits%2?AudioMixer28::Hit1:AudioMixer28::Hit2,.70f);
#endif
   aShots=combat.shots;aImpacts=combat.impacts;aHits=bots.playerHits;aBotHits=bots.botHits;aDead=bots.dead;aContacts=bots.outgoing.contacts;aIncoming=bots.incoming.contacts;
   for(unsigned i=0;i<Bots25::Count;++i){const auto& b=bots.bots[i];float dx=b.body.x-scene.x,dz=b.body.z-scene.z;float dist=std::sqrt(dx*dx+dz*dz);float pan=std::clamp((dx*std::cos(scene.yaw)-dz*std::sin(scene.yaw))/std::max(1.f,dist),-1.f,1.f);float gain=.50f/(1.f+dist/45.f);if(b.gun.shots>aBotShots[i])audio.event(dist<35?
#if WOT_BLOCK316
    AudioMixer28::Gun85
#else
    AudioMixer28::Gun
#endif
    :AudioMixer28::Far,gain,pan);if(b.gun.impacts>aBotImpacts[i])audio.event(AudioMixer28::Ground,gain*.65f,pan);aBotShots[i]=b.gun.shots;aBotImpacts[i]=b.gun.impacts;}
  }aMode=m;
 }
#endif
 if(WOT_BATTLE295&&!paused&&sessionEnabled&&session.mode==Session27::Result&&!inHangar){scene.sniper=false;float dt=std::clamp(float(t-last),0.f,.1f);if(bots.playerHP<=0)bots.playerWreckAge+=dt;for(auto& b:bots.bots)if(b.spawned&&b.hp<=0)b.wreckAge+=dt;combat.flash=std::max(0.f,combat.flash-dt);combat.shotFlash=std::max(0.f,combat.shotFlash-dt);for(auto& b:bots.bots){b.gun.flash=std::max(0.f,b.gun.flash-dt);b.gun.shotFlash=std::max(0.f,b.gun.shotFlash-dt);}}
 if(WOT_BLOCK316&&!inHangar&&!paused&&!settingsMenu.open&&(session.combatActive()||session.mode==Session27::Result)){
  float visualDt=std::clamp(float(t-last),0.f,.1f);visuals.update(scene,bots,visualDt);particles.tick(combat,bots,visualDt);
#if WOT_TEAMS350
 chat.tick(bots,combat,visualDt,session.combatActive(),scene.body.hits,session.mode==Session27::Result?(round.outcome==Round316::Victory?1:round.outcome==Round316::Defeat?2:3):0);
 if(chat.ended&&chat.pending<0&&!chat.historyFlushed){chat.historyFlushed=true;if(!chat.saveHistory(chatHistoryPath))log("chat350 history save failed; retained in memory");}
#endif

  if(session.mode==Session27::Result){scene.body.motion(visualDt,0,0);for(auto& b:bots.bots)if(b.spawned)b.body.motion(visualDt,0,0);}
 }
 if(WOT_BLOCK316&&!inHangar&&!paused&&!settingsMenu.open&&!vehicleBlocked&&!transition&&(!sessionEnabled||session.active()))spectator.update(scene,bots,held,settings.aimX(StickInput::axis(held.rx)),settings.aimY(-StickInput::axis(held.ry)),float(t-last));
 if(WOT_CONTROLS312&&!inHangar&&!paused&&!settingsMenu.open)scene.updateCamera312(float(t-last));
 last=t;
 if(stage==24&&!inHangar){if(combat.changed(scene.collision)){combat.apply(scene,updateDamage);asm volatile("sync" ::: "memory");}
  auto oct=[&](int j,RVec p,float r){const RVec a[6]={{0,r,0},{0,-r,0},{r,0,0},{0,0,r},{-r,0,0},{0,0,-r}};for(int i=0;i<6;i++)fxVertices[6*j+i]={p.x+a[i].x,p.y+a[i].y,p.z+a[i].z,.5f,.5f};};
  oct(0,combat.p,combat.active?.14f:0);oct(1,combat.muzzleFlash,combat.shotFlash>0?.32f:0);oct(2,combat.impact,combat.flash>0?.50f*combat.flash/.35f:0);if(WOT_BOTS25){for(unsigned k=0;k<Bots25::Count;k++){const auto& g=bots.bots[k].gun;oct(3+3*k,g.p,g.active?.14f:0);oct(4+3*k,g.muzzleFlash,g.shotFlash>0?.32f:0);oct(5+3*k,g.impact,g.flash>0?.50f*g.flash/.35f:0);}}asm volatile("sync" ::: "memory");}
 double cacheStart=now();if(!inHangar)cache.update(dir,scene.cameraX(),scene.cameraZ());double cacheEnd=now();
 if(shadow&&settings.shadows){   // The previous displayed frame has completed before its mesh is rewritten.

   for(int j=0;j<9;j++)for(int i=0;i<9;i++){float u=i/8.f,v=j/8.f,dx=(u-.5f)*6.f,dz=(v-.5f)*9.f,cs=std::cos(scene.yaw),sn=std::sin(scene.yaw);float x=scene.x+cs*dx+sn*dz,z=scene.z-sn*dx+cs*dz,y=0;scene.renderHeight(x,z,y);shV[j*9+i]={x,y+.09f,z,u,v};}
   asm volatile("sync" ::: "memory");}

 double submitStart=now();
 surface(color[back],depth,res.width,res.height);float scale[4]={res.width*.5f,-res.height*.5f,.5f,0},offset[4]={res.width*.5f,res.height*.5f,.5f,0};rsxSetViewport(ctx,0,0,res.width,res.height,0,1,scale,offset);rsxSetScissor(ctx,0,0,res.width,res.height);rsxSetColorMask(ctx,GCM_COLOR_MASK_R|GCM_COLOR_MASK_G|GCM_COLOR_MASK_B|GCM_COLOR_MASK_A);rsxSetColorMaskMrt(ctx,0);rsxSetDepthTestEnable(ctx,GCM_TRUE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);rsxSetDepthFunc(ctx,GCM_LESS);rsxSetCullFaceEnable(ctx,GCM_FALSE);rsxSetClearColor(ctx,0xff80abc9);rsxSetClearDepthStencil(ctx,0xffffff00);if(WOT_BLOCK316){rsxSetStencilTestEnable(ctx,GCM_FALSE);rsxSetStencilMask(ctx,0xff);}rsxClearSurface(ctx,GCM_CLEAR_R|GCM_CLEAR_G|GCM_CLEAR_B|GCM_CLEAR_A|GCM_CLEAR_Z|GCM_CLEAR_S);for(int i=0;i<8;i++)rsxSetViewportClip(ctx,i,res.width,res.height);cellGcmSetVertexProgram(reinterpret_cast<CellGcmContextData*>(ctx),vp,vc);cellGcmSetFragmentProgram(reinterpret_cast<CellGcmContextData*>(ctx),fp,fo);rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
 if(hudParam){float world[4]={};cellGcmSetVertexProgramParameter(reinterpret_cast<CellGcmContextData*>(ctx),hudParam,world);}
 unsigned draws=0,tris=0,culled=0,treeLevels[3]={0,0,0};RBatch worldMatrixBatch;worldMatrixBatch.kind=8;const float aspect=float(res.width)/res.height;const RMat worldM=inHangar?hangar.camera(aspect):scene.matrix(worldMatrixBatch,aspect);TextureState244 textureState;
 auto draw=[&](const RBatch& b,const Buffer& v,const Image& im,bool coarse,const RMat* instance=nullptr,const Bounds241* bound=nullptr,const RMat* overrideMatrix=nullptr,const TankPhysics23* trackBody=nullptr){auto m=instance?worldM:inHangar?hangar.matrix(scene,b,worldM):((perf&&!(b.kind>=1&&b.kind<=3)&&b.kind!=6)?worldM:scene.matrix(b,aspect));if(overrideMatrix)m=*overrideMatrix;if(instance)m=treeMatrix224((b.kind>=1&&b.kind<=3)?worldM:m,*instance);if(perf&&bound&&bound->outside(m.m)){++culled;return;}auto* native=reinterpret_cast<CellGcmContextData*>(ctx);u8 wrap=((b.kind>=1&&b.kind<=5)||b.kind==9||b.kind==10||b.kind==11)?GCM_TEXTURE_REPEAT:GCM_TEXTURE_CLAMP_TO_EDGE;bool bind=!WOT_PERF244||!perf||textureState.needsBind(&im,wrap);if(bind){cellGcmSetAlphaTestEnable(native,im.alphaRef?1:0);if(im.alphaRef)cellGcmSetAlphaFunc(native,0x0206,im.alphaRef);}cellGcmSetVertexProgramParameter(reinterpret_cast<CellGcmContextData*>(ctx),mvp,m.m);if(trackParam){const auto& tank=trackBody?*trackBody:scene.body;float phase[4]={tank.leftTrack,tank.rightTrack,(!inHangar&&b.kind==1&&b.track)?1.f:0.f,0};if(b.kind==11){phase[0]=float(std::fmod(t*.012,1.));phase[1]=float(std::fmod(t*.006,1.));phase[2]=2.f;}cellGcmSetVertexProgramParameter(native,trackParam,phase);}if(bind){rsxLoadTexture(ctx,unit,&im.tex);rsxTextureControl(ctx,unit,GCM_TRUE,0,0,GCM_TEXTURE_MAX_ANISO_1);rsxTextureFilter(ctx,unit,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);rsxTextureWrapMode(ctx,unit,wrap,wrap,wrap,0,GCM_TEXTURE_ZFUNC_LESS,0);++textureBinds;}else ++textureSkips;rsxBindVertexArrayAttrib(ctx,posSlot,0,v.v,sizeof(TankVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,uvSlot,0,v.v+offsetof(TankVertex,u),sizeof(TankVertex),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);u32 n=coarse?u32(farIx.size()):v.n;rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,coarse?farOffset:v.i,n,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);++draws;tris+=n/3;};
 rsxSetBlendEnable(ctx,GCM_FALSE);
 if(inHangar){
  for(size_t j=0;j<scene.batches.size();++j){if(garageLit&&j==garageShell)continue;const auto& b=scene.batches[j];draw(b,buffers[j],images.at(b.texture),false);}
  if(garageLit){const auto& v=buffers[garageShell];const auto& im=images.at(scene.batches[garageShell].texture);auto* native=reinterpret_cast<CellGcmContextData*>(ctx);cellGcmSetAlphaTestEnable(native,0);cellGcmSetVertexProgram(native,hvp,hvc);cellGcmSetFragmentProgram(native,hfp,hfo);cellGcmSetVertexProgramParameter(native,hmvp,worldM.m);
   auto bindGarage=[&](int slot,const Image& image){rsxLoadTexture(ctx,slot,&image.tex);rsxTextureControl(ctx,slot,GCM_TRUE,0,0,GCM_TEXTURE_MAX_ANISO_1);rsxTextureFilter(ctx,slot,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);rsxTextureWrapMode(ctx,slot,GCM_TEXTURE_REPEAT,GCM_TEXTURE_REPEAT,GCM_TEXTURE_REPEAT,0,GCM_TEXTURE_ZFUNC_LESS,0);++textureBinds;};bindGarage(hdUnit,im);bindGarage(htUnit,garageDetail);
   rsxBindVertexArrayAttrib(ctx,hpSlot,0,v.v,sizeof(TankVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,huSlot,0,v.v+offsetof(TankVertex,u),sizeof(TankVertex),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
   rsxBindVertexArrayAttrib(ctx,hu2Slot,0,garageLightOffset,sizeof(HangarLightVertex273),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,hlSlot,0,garageLightOffset+offsetof(HangarLightVertex273,r),sizeof(HangarLightVertex273),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
   rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,v.i,v.n,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);++draws;tris+=v.n/3;
   // Restore the original programs and invalidate state tracking before the overlay.
   cellGcmSetVertexProgram(native,vp,vc);cellGcmSetFragmentProgram(native,fp,fo);textureState=TextureState244{};
  }
 }else for(int pass=0;pass<3;pass++){
  if(pass==2&&shadow&&settings.shadows){
   rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetBlendEnable(ctx,GCM_TRUE);rsxSetBlendEquation(ctx,GCM_FUNC_ADD,GCM_FUNC_ADD);rsxSetBlendFunc(ctx,GCM_ZERO,GCM_SRC_COLOR,GCM_ZERO,GCM_ONE);RBatch world;world.kind=8;draw(world,sh,blob,false);rsxSetBlendEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);
  }
  for(size_t j:scene.worldOrder){auto& b=scene.batches[j];if(b.kind>=1&&b.kind<=3&&b.tankSpec!=scene.vehicle)continue;if(b.kind==11||b.kind==9||((stage==224||stage==23||stage==24)&&b.kind==10&&Trees224::nearTile(b.tx,b.tz,scene.cameraX(),scene.cameraZ())))continue;if((pass==0&&b.kind!=6)||(pass==1&&b.kind!=0)||(pass==2&&(b.kind==0||b.kind==6))||!scene.visible(b)||(WOT_BATTLE295&&(scene.sniper||(WOT_BLOCK316&&scene.controls.enabled&&scene.controls.cameraDistance<3))&&b.kind>=1&&b.kind<=3&&!(WOT_BLOCK316&&b.kind>=2&&b.kind<=3&&visuals.player.active)))continue;
   float dx=b.tx*100+50-scene.cameraX(),dz=b.tz*100+50-scene.cameraZ();bool coarse=b.kind==0&&dx*dx+dz*dz>300.f*300.f;
   RMat detached{};const RMat* overrideGun=nullptr;if(WOT_BLOCK316&&b.kind>=2&&b.kind<=3&&visuals.player.active){detached=visuals.player.model(unsigned(b.kind));overrideGun=&detached;}
   draw(b,buffers[j],b.kind==0?cache.choose(b.texture,images):images.at(b.texture),coarse,overrideGun,(perf&&(b.kind==0||b.kind>=4)&&b.kind!=6&&b.kind!=8)?&bounds[j]:nullptr);
  }
  if(pass==2&&(stage==224||stage==23||stage==24)){for(size_t ti:treeDrawOrder){const auto& t=trees.instances[ti];float fall=stage==24?combat.treeFall(ti,scene.collision):-1.f;if(fall>=2.f)continue;if(!Trees224::nearTile(t.tx,t.tz,scene.cameraX(),scene.cameraZ()))continue;float dx=t.model.m[3]-scene.cameraX(),dz=t.model.m[11]-scene.cameraZ();int level=settings.treeLod(Trees224::level(dx*dx+dz*dz));++treeLevels[level];RMat model=t.model;if(fall>=0){float a=std::min(1.f,fall/1.1f)*1.5f;float c=std::cos(a),s=std::sin(a);RMat tilt{{1,0,0,0,0,c,-s,0,0,s,c,0,0,0,0,1}};model=treeMatrix224(model,tilt);}for(size_t j:trees.species[t.species].lod[level]){auto& b=scene.batches[j];draw(b,buffers[j],images.at(b.texture),false,&model,perf?&bounds[j]:nullptr);}}}
  if(pass==2&&WOT_BLOCK316){rsxSetTwoSidedStencilTestEnable(ctx,GCM_FALSE);rsxSetStencilTestEnable(ctx,GCM_TRUE);rsxSetStencilMask(ctx,0xff);rsxSetStencilFunc(ctx,GCM_ALWAYS,1,0xff);rsxSetStencilOp(ctx,GCM_KEEP,GCM_KEEP,GCM_REPLACE);}
  if(pass==2&&WOT_BOTS25&&stage==24&&(!sessionEnabled||session.mode!=Session27::Hangar)){for(const auto& bot:bots.bots){if(!bot.spawned||(!WOT_BATTLE295&&bot.hp<=0)||(WOT_BATTLE295&&bot.hp>0&&!bot.ally&&!bot.spot.visible()&&!scene.observing))continue;for(size_t j:scene.modelParts(bot.body.spec)){const auto& b=scene.batches[j];auto model=(WOT_BLOCK316&&b.kind>=2&&b.kind<=3&&visuals.opponents[unsigned(&bot-bots.bots.data())].active)?visuals.opponents[unsigned(&bot-bots.bots.data())].model(unsigned(b.kind)):scene.tankModel(b,bot.body,bot.aim,bot.elevation);draw(b,buffers[j],images.at(b.texture),false,&model,perf?&bounds[j]:nullptr,nullptr,&bot.body);}}}
  if(pass==2&&WOT_BLOCK316){
   rsxSetStencilMask(ctx,0);rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetBlendEnable(ctx,GCM_TRUE);rsxSetBlendEquation(ctx,GCM_FUNC_ADD,GCM_FUNC_ADD);rsxSetBlendFunc(ctx,GCM_SRC_ALPHA,GCM_ONE_MINUS_SRC_ALPHA,GCM_ONE,GCM_ONE_MINUS_SRC_ALPHA);
   for(size_t j=0;j<scene.batches.size();++j){const auto& b=scene.batches[j];if(b.kind==11&&scene.visible(b))draw(b,buffers[j],images.at(b.texture),false,nullptr,perf?&bounds[j]:nullptr);}
   rsxSetBlendEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);
  }
  if(pass==2&&WOT_BLOCK316){
   auto* native=reinterpret_cast<CellGcmContextData*>(ctx);rsxSetStencilMask(ctx,0);rsxSetStencilFunc(ctx,GCM_NOTEQUAL,1,0xff);rsxSetStencilOp(ctx,GCM_KEEP,GCM_KEEP,GCM_KEEP);rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetDepthFunc(ctx,GCM_LEQUAL);cellGcmSetAlphaTestEnable(native,0);
   cellGcmSetVertexProgram(native,outlineVp,outlineCode);cellGcmSetFragmentProgram(native,outlineFp,outlineFo);float screen[4]={2.f/res.width,2.f/res.height,2.f,0};cellGcmSetVertexProgramParameter(native,outlineScreen,screen);
   for(const auto& bot:bots.bots){if(!bot.spawned||bot.ally||bot.hp<=0||!bot.spot.visible())continue;for(size_t j:scene.modelParts(bot.body.spec)){const auto& b=scene.batches[j];const auto& buffer=buffers[j];if(!buffer.normal)continue;auto model=scene.tankModel(b,bot.body,bot.aim,bot.elevation);auto matrix=treeMatrix224(worldM,model);cellGcmSetVertexProgramParameter(native,outlineMvp,matrix.m);
    rsxBindVertexArrayAttrib(ctx,outlinePos,0,buffer.v,sizeof(TankVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxBindVertexArrayAttrib(ctx,outlineNormal,0,buffer.normal,sizeof(RVec),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,buffer.i,buffer.n,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);++draws;tris+=buffer.n/3;
   }}
   rsxSetStencilTestEnable(ctx,GCM_FALSE);rsxSetStencilMask(ctx,0xff);rsxSetDepthWriteEnable(ctx,GCM_TRUE);rsxSetDepthFunc(ctx,GCM_LESS);cellGcmSetVertexProgram(native,vp,vc);cellGcmSetFragmentProgram(native,fp,fo);textureState=TextureState244{};
  }
  if(pass==2&&stage==24&&(combat.active||combat.shotFlash>0||combat.flash>0||(WOT_BOTS25&&std::any_of(bots.bots.begin(),bots.bots.end(),[](const Bot25& b){return b.gun.active||b.gun.shotFlash>0||b.gun.flash>0;})))){RBatch world;world.kind=8;draw(world,fx,shotImage,false);}
 }
 if(hudReady){
#if WOT_BLOCK316
 if(sessionEnabled&&session.mode==Session27::Battle)BattleUi316::battle(hud,session,scene,bots,combat,round,worldM,ammo);else if(sessionEnabled&&session.mode==Session27::Result)BattleUi316::results(hud,round,career,session.resultSelection);else if(sessionEnabled&&session.mode==Session27::Pause)BattleUi316::pause(hud,progressError,session.pauseSelection);else {if(WOT_FRONTEND340){
#if WOT_FRONTEND340
 if(frontend.window==Frontend340::BattleSetup&&!frontend.randomBattle&&frontend.mapChoice){int choice=int(frontend.mapChoice-1);if(mapPreview357!=choice){std::vector<unsigned char> bytes;frontend.mapPreviewReady=false;const auto path=base+"/Texture/map357_"+std::to_string(choice)+"_a001.hbtx";if(read(path,bytes)){rsxFinish(ctx,++sceneFence);if(Minimap356::patch(bytes,hudImage.pixels,2048,1024,160)){asm volatile("sync" ::: "memory");rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);frontend.mapPreviewReady=true;mapPreview357=choice;}}if(!frontend.mapPreviewReady)log("Map357 preview missing or corrupt");mapPreview357=choice;}}
 else {mapPreview357=-1;frontend.mapPreviewReady=true;}
 frontend.garage(hud,economy,*selectedVehicle,progressError);
#endif
 }else {session.compose(hud,scene,bots,combat,worldM);BattleUi316::garage(hud,career,progressError,session.selection,selectedVehicle);}}
#else
 if(sessionEnabled)session.compose(hud,scene,bots,combat,worldM);else hud.compose(scene,bots,combat,worldM);
#endif
 #if WOT_TEAMS350
 if(session.mode==Session27::Battle&&scene.observing&&spectator.selected>=0){const auto& watched=bots.bots[unsigned(spectator.selected)];char label[160];std::snprintf(label,sizeof label,"%s / %s",Bots25::nickname(watched),watched.body.spec?watched.body.spec->name:"");hud.centeredText(640,114,label,.9f,watched.ally?1:2);}
 if(session.mode==Session27::Battle||session.mode==Session27::Result)chat.compose(hud,BattleUi316::DamagePanelTop);
#endif
 unsigned worldEffects=0;if(WOT_BATTLE295&&!inHangar&&!settingsMenu.open){if(WOT_BLOCK316)worldEffects=particles.appendWorld(hud,scene,bots,combat,worldM);else particles.appendBehind(hud,scene,bots,combat,worldM);}if(settingsMenu.open)settingsMenu.compose(hud);
#if WOT_USSR320 && !WOT_FRONTEND340
 if(vehicleMenu.open)vehicleMenu.compose(hud);
#endif
bool allowFps=!settingsMenu.open;
#if WOT_FRONTEND340
 if(inHangar&&frontend.modal())allowFps=false;
#endif
if(WOT_SETTINGS311&&settings.showFPS&&allowFps){char fpsText[32];std::snprintf(fpsText,sizeof fpsText,"FPS %.1f",double(displayFPS));float fx=WOT_FRONTEND340&&!inHangar?800.f:24.f,fy=WOT_FRONTEND340?(inHangar?84.f:4.f):300.f;hud.rect(fx,fy,142,28,Hud26::GarageDark);hud.text(fx+8,fy+4,fpsText,1);}
 hudBuffer.n=hud.count*6;std::memcpy(hudVertices,hud.v.data(),hud.count*4*sizeof(TankVertex));asm volatile("sync" ::: "memory");RMat identity{{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};RBatch overlay;overlay.kind=8;rsxSetDepthWriteEnable(ctx,GCM_FALSE);rsxSetBlendEnable(ctx,GCM_TRUE);rsxSetBlendEquation(ctx,GCM_FUNC_ADD,GCM_FUNC_ADD);rsxSetBlendFunc(ctx,0x0302,0x0303,GCM_ONE,GCM_ZERO);if(worldEffects){Buffer effectsBuffer=hudBuffer;effectsBuffer.n=worldEffects*6;rsxSetDepthTestEnable(ctx,GCM_TRUE);draw(overlay,effectsBuffer,hudImage,false,nullptr,nullptr,&worldM);}if(hudParam){float ui[4]={1,0,0,0};cellGcmSetVertexProgramParameter(reinterpret_cast<CellGcmContextData*>(ctx),hudParam,ui);}
 Buffer uiBuffer=hudBuffer;uiBuffer.i+=worldEffects*6*sizeof(uint16_t);uiBuffer.n-=worldEffects*6;rsxSetDepthTestEnable(ctx,GCM_FALSE);draw(overlay,uiBuffer,hudImage,false,nullptr,nullptr,&identity);rsxSetBlendEnable(ctx,GCM_FALSE);rsxSetDepthWriteEnable(ctx,GCM_TRUE);rsxSetDepthTestEnable(ctx,GCM_TRUE);}
 if(!firstFrame){log("First frame submitted");firstFrame=true;}gcmResetFlipStatus();if(gcmSetFlip(ctx,back))break;rsxFlushBuffer(ctx);gcmSetWaitFlip(ctx);pending=true;back^=1;frames++;double frameEnd=now();if(perf&&!transition){sumWait+=waitEnd-loopStart;sumSim+=cacheStart-waitEnd;sumCache+=cacheEnd-cacheStart;sumOther+=submitStart-cacheEnd;sumSubmit+=frameEnd-submitStart;totalCull+=culled;}if(t-measure>=5){char msg[512];
#if WOT_AUDIO28
 std::snprintf(msg,sizeof msg,"audio28 ready=%u blocks=%u missed=%u events=%u dropped=%u errors=%u",unsigned(audio.enabled.load()),audio.blocks.load(),audio.missed.load(),audio.played.load(),audio.dropped.load(),audio.errors.load());log(msg);
#if WOT_AUDIO282
 std::snprintf(msg,sizeof msg,"audio282 speech=%u voice_skipped=%u",audio.speech.load(),audio.voiceSkipped.load());log(msg);
#endif
#endif
 std::snprintf(msg,sizeof msg,"FPS %.1f, display %ux%u, pad packets=%u empty=%u errors=%u moving_frames=%u total_frames=%u sticks=%d,%d,%d,%d pos=%.2f,%.2f yaw=%.2f turret=%.2f pitch=%.2f draws=%u tris=%u stream_uploads=%u stream_errors=%u tree_near=%u tree_mid=%u tree_billboard_individual=%u",frames/(t-measure),unsigned(res.width),unsigned(res.height),packets,empty,errors,moving,frames,held.lx,held.ly,held.rx,held.ry,scene.x,scene.z,scene.yaw,scene.turret,scene.pitch,draws,tris,cache.uploads,cache.failures,treeLevels[0],treeLevels[1],treeLevels[2]);log(msg);if(stage==23||stage==24){std::snprintf(msg,sizeof msg,"physics speed=%.2f km/h height=%.2f pitch=%.3f roll=%.3f blocked_steps=%u",scene.body.speed*3.6f,scene.body.y,scene.body.tilt,scene.body.roll,scene.body.hits);log(msg);scene.body.hits=0;}if(stage==24){unsigned destroyed[4]={};for(size_t i=0;i<scene.collision.destroyed.size();++i)if(scene.collision.destroyed[i])++destroyed[scene.collision.types[i]];std::snprintf(msg,sizeof msg,"combat shots=%u impacts=%u object_hits=%u reload=%.2f fences=%u trees=%u buildings=%u",combat.shots,combat.impacts,combat.objectHits,combat.reload,destroyed[1],destroyed[2],destroyed[3]);log(msg);}if(WOT_BOTS25){unsigned live=0,shots=0,impacts=0;for(const auto& b:bots.bots){if(b.spawned&&b.hp>0)++live;shots+=b.gun.shots;impacts+=b.gun.impacts;}std::snprintf(msg,sizeof msg,"bots25 alive=%u destroyed=%u player_hp=%d player_hits=%u bot_hits=%u bot_shots=%u bot_impacts=%u hp=%d,%d,%d",live,bots.dead,bots.playerHP,bots.playerHits,bots.botHits,shots,impacts,bots.bots[0].hp,bots.bots[1].hp,bots.bots[2].hp);log(msg);}if(WOT_BATTLE295){unsigned spotted=0,wrecks=0;for(const auto& b:bots.bots){spotted+=b.spawned&&b.hp>0&&b.spot.visible();wrecks+=b.spawned&&b.hp<=0;}std::snprintf(msg,sizeof msg,"battle295 sniper=%u spread=%.4f spotted=%u detected=%u modules=%u track=%.1f engine=%.1f gun=%.1f crew=%.1f wrecks=%u particles=%u",unsigned(scene.sniper),bots.aimState.spread,spotted,unsigned(bots.playerDetected),bots.moduleEvents,bots.playerModules.track,bots.playerModules.engine,bots.playerModules.gun,bots.playerModules.crew,wrecks,particles.count);log(msg);}if(WOT_ARMOR291){std::snprintf(msg,sizeof msg,"armor291 outgoing=%u pen=%u blocked=%u ricochet=%u incoming=%u pen_in=%u blocked_in=%u ricochet_in=%u",bots.outgoing.contacts,bots.outgoing.penetrations,bots.outgoing.blocked,bots.outgoing.ricochets,bots.incoming.contacts,bots.incoming.penetrations,bots.incoming.blocked,bots.incoming.ricochets);log(msg);}if(sessionEnabled){std::snprintf(msg,sizeof msg,"session27 mode=%u round=%u grace=%.2f",unsigned(session.mode),session.rounds,session.grace);log(msg);}
#if WOT_TEAMS350
 {unsigned states[TankAI351::StateCount]={},replans=0,recoveries=0;for(const auto& b:bots.bots)if(b.spawned&&b.hp>0){++states[unsigned(b.ai.state)];replans+=b.ai.replans;recoveries+=b.ai.recoveries;}std::snprintf(msg,sizeof msg,"ai351 patrol=%u advance=%u engage=%u flank=%u cover=%u hold=%u retreat=%u recover=%u plans=%u failed=%u expanded_max=%u vision_max=%u safety_blocks=%u replans=%u recoveries=%u",states[0],states[1],states[2],states[3],states[4],states[5],states[6],states[7],bots.navigation.completed,bots.navigation.failed,bots.navigation.maxExpanded,bots.maxVisionChecks,bots.fireSafetyBlocks,replans,recoveries);log(msg);}
#endif
if(WOT_HUD26){std::snprintf(msg,sizeof msg,"hud26 ready=%u quads=%u",unsigned(hudReady),hud.count);log(msg);}if(perf){double k=1000.0/frames;std::snprintf(msg,sizeof msg,"perf241 wait_ms=%.2f sim_input_ms=%.2f texture_cache_ms=%.2f shadow_ms=%.2f submit_cpu_ms=%.2f culled_avg=%.1f",sumWait*k,sumSim*k,sumCache*k,sumOther*k,sumSubmit*k,double(totalCull)/frames);log(msg);if(WOT_STREAM242){std::snprintf(msg,sizeof msg,"stream242 plan_ms=%.3f read_ms=%.3f fence_ms=%.3f copy_ms=%.3f replans=%u uploaded=%u",cache.planTime*k,cache.readTime*k,cache.fenceTime*k,cache.copyTime*k,cache.replans,cache.intervalUploads);log(msg);
#if WOT_ASYNC243
 std::snprintf(msg,sizeof msg,"async243 enabled=%u worker_read_ms=%.3f read_done=%u queued=%u discarded=%u busy_frames=%u",unsigned(cache.reader.enabled),cache.completedReads?1000.0*cache.workerTime/cache.completedReads:0.0,cache.completedReads,cache.queued,cache.discarded,cache.busyFrames);log(msg);
#endif
 cache.resetStats();}if(WOT_PERF244){const double p95=frameStats.percentile(.95),p99=frameStats.percentile(.99),mx=frameStats.maximum();std::snprintf(msg,sizeof msg,"frame244 samples=%u p95_ms=%.3f p99_ms=%.3f max_ms=%.3f over34=%u over50=%u texture_binds=%llu texture_skips=%llu",unsigned(frameStats.samples.size()),p95,p99,mx,frameStats.over34,frameStats.over50,textureBinds,textureSkips);log(msg);frameStats.clear();textureBinds=textureSkips=0;}sumWait=sumSim=sumCache=sumOther=sumSubmit=0;totalCull=0;}frames=packets=empty=errors=moving=0;measure=t;}}
#if WOT_TEAMS350
 if(!chat.saveHistory(chatHistoryPath))log("chat350 history save failed at exit");
#endif
 if(pending){while(gcmGetFlipStatus()!=0)usleep(200);}
#if WOT_AUDIO28
 audio.close();{char m[96];std::snprintf(m,sizeof m,"audio28 closed blocks=%u errors=%u",audio.blocks.load(),audio.errors.load());log(m);}
#endif
 unloadScene();
 rsxFinish(ctx,1);if(loadingImage.pixels)rsxFree(loadingImage.pixels);ioPadEnd();sysUtilUnregisterCallback(0);log("World runtime exit");if(logFile)std::fclose(logFile);return exitCode;}
