#include "Preview.hpp"
#include <rsx/rsx.h>
#include <rsx/gcm_sys.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <malloc.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/time.h>
static bool running=true,paused=false;
static void event(u64 status,u64,void*){if(status==SYSUTIL_EXIT_GAME)running=false;else if(status==SYSUTIL_MENU_OPEN)paused=true;else if(status==SYSUTIL_MENU_CLOSE)paused=false;}
static double now(){timeval t;gettimeofday(&t,0);return t.tv_sec+t.tv_usec*1e-6;}
int main(){Preview scene;const char* dirs[]={"/dev_hdd0/game/WOTL00001/USRDIR/Runtime","/dev_usb000/WoTLegacy/Runtime","/dev_usb001/WoTLegacy/Runtime"};bool loaded=false;for(auto d:dirs)if(scene.load(d)){loaded=true;break;}if(!loaded){std::puts("Missing runtime assets");return 1;}
 void* host=memalign(1024*1024,1024*1024);gcmContextData* ctx=0; if(!host||rsxInit(&ctx,65536,1024*1024,host)!=0||!ctx)return 2;
 videoState state;videoResolution res;videoConfiguration cfg={};if(videoGetState(0,0,&state)||videoGetResolution(state.displayMode.resolution,&res))return 3;cfg.resolution=state.displayMode.resolution;cfg.format=VIDEO_BUFFER_FORMAT_XRGB;cfg.pitch=res.width*4;cfg.aspect=state.displayMode.aspect;if(videoConfigure(0,&cfg,0,0))return 4;gcmSetFlipMode(GCM_FLIP_VSYNC);
 uint32_t* fb[2]={};for(int i=0;i<2;i++){u32 offset;fb[i]=(uint32_t*)rsxMemalign(64,res.width*res.height*4);if(!fb[i]||rsxAddressToOffset(fb[i],&offset)||gcmSetDisplayBuffer(i,offset,cfg.pitch,res.width,res.height))return 5;}
 ioPadInit(7);sysUtilRegisterCallback(0,event,0);int back=0;double last=now();bool pending=false;while(running){sysUtilCheckCallback();if(pending){while(gcmGetFlipStatus()!=0&&running){usleep(200);sysUtilCheckCallback();}if(!running)break;pending=false;}
 padInfo info={};padData pad={};ioPadGetInfo(&info);if(info.status[0])ioPadGetData(0,&pad);if(pad.BTN_START)break;double t=now();float dt=float(t-last);last=t;if(!paused&&pad.len>0)scene.step(float(pad.BTN_UP)-float(pad.BTN_DOWN),float(pad.BTN_RIGHT)-float(pad.BTN_LEFT),float(pad.BTN_R1)-float(pad.BTN_L1),float(pad.BTN_TRIANGLE)-float(pad.BTN_CROSS),dt);
 scene.render();for(unsigned y=0;y<res.height;y++){const uint32_t* src=&scene.pixels[(y*Preview::H/res.height)*Preview::W];for(unsigned x=0;x<res.width;x++)fb[back][y*res.width+x]=src[x*Preview::W/res.width];}
 asm volatile("sync" ::: "memory");gcmResetFlipStatus();if(gcmSetFlip(ctx,back)!=0)break;rsxFlushBuffer(ctx);gcmSetWaitFlip(ctx);pending=true;back^=1;}
 if(pending)while(gcmGetFlipStatus()!=0)usleep(200);rsxFinish(ctx,1);ioPadEnd();sysUtilUnregisterCallback(0);for(auto p:fb)rsxFree(p);free(host);return 0;}
