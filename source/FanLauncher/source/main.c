#include <switch.h>
#include <stdio.h>
#include <string.h>
#include <zlib.h>

#define ROOT "sdmc:/switch/"
#define GM_ROOT ROOT "MegamixNX/games/"
#define ROKKO_NRO ROOT "Rokko_Chan/RokkoChan.nro"
#define PREF ROOT "MegaManFanLegacy/menu.cfg"
#define W 1280
#define H 720
static const char *games[]={
 ROOT "Mega Man W/Mega Man W.nro", ROOT "mmu_recomp/mmu_recomp.nro",
 GM_ROOT "MMRF/MMRF.nro", GM_ROOT "MMSFR/MMSFR.nro", ROOT "RockNRoll/RockNRoll.nro",
 ROKKO_NRO,
 GM_ROOT "MegaMet/MegaMet.nro", GM_ROOT "MaGMML1R/MaGMML1R.nro",
 GM_ROOT "MaGMML2/MaGMML2.nro", GM_ROOT "MaGMML3/MaGMML3.nro",
 GM_ROOT "MaGMMLEZ/MaGMMLEZ.nro", GM_ROOT "MaG48HMML/MaG48HMML.nro", GM_ROOT "SFXMM/SFXMM.nro", GM_ROOT "MMForce/MMForce.nro", ROOT "Rockman8FC/Rockman8FC.nro"
};
enum {N=sizeof(games)/sizeof(*games)};

static int pos;
static unsigned stars;
static Framebuffer fb;
static u32 screen[W*H],overlay[620*196];
static unsigned char packed[W*H*4];
static bool readArt(const char *id,u32 *dst,int w,int h){
 char path[80]; snprintf(path,sizeof(path),"romfs:/%s.bin",id);
 FILE *f=fopen(path,"rb"); if(!f)return false;
 u32 dim[2]; bool ok=fread(dim,4,2,f)==2&&dim[0]==w&&dim[1]==h;
 size_t size=fread(packed,1,sizeof(packed),f);fclose(f);
 uLongf bytes=w*h*4;
 return ok&&uncompress((Bytef*)dst,&bytes,packed,size)==Z_OK&&bytes==w*h*4;
}
static void paste(int x,int y,int w,int h){
 for(int i=0;i<h;i++) memcpy(screen+(y+i)*W+x,overlay+i*w,w*4);
}
#ifndef HOST_TEST
#include "notes.h"
#endif
static bool draw(int msg,bool notebook){
#ifndef HOST_TEST
 if(notebook){notesDraw();}else
#endif
 {
 char id[16];snprintf(id,sizeof(id),"%d",pos);
 if(!readArt(id,screen,W,H))return false;
 if((stars&(1u<<pos))&&readArt("star",overlay,52,50))paste(243,385,52,50);
 if(msg>=0){
  snprintf(id,sizeof(id),"msg%d",msg);
  for(int i=0;i<W*H;i++)screen[i]=0xff000000|((screen[i]>>2)&0x003f3f3f);
  if(!readArt(id,overlay,620,196))return false;
  paste(330,262,620,196);
 }
 }
 u32 stride;u8 *dst=framebufferBegin(&fb,&stride);
 for(int i=0;i<H;i++)memcpy(dst+i*stride,screen+i*W,W*4);
 framebufferEnd(&fb);return true;
}
static bool save(void){
 FILE *f=fopen(PREF,"w");if(!f)return false;
 bool ok=fprintf(f,"%d %u 11\n",pos,stars)>0;return fclose(f)==0&&ok;
}
static bool valid(const char *path){
 FILE *f=fopen(path,"rb");if(!f)return false;
 u8 h[32];bool ok=fread(h,1,sizeof(h),f)==sizeof(h)&&!memcmp(h+16,"NRO0",4);
 fclose(f);return ok;
}
// Prefer the runner next to data.win. Older cards can upgrade one game at a time.
static const char *runner_path(const char *path){
 if(!strcmp(path,GM_ROOT "MMForce/MMForce.nro")){ FILE *f=fopen(GM_ROOT "MMForce/data.win","rb"); if(!f)return NULL; fclose(f); }
 if(valid(path))return path;
 if(strncmp(path,GM_ROOT,sizeof(GM_ROOT)-1))return NULL;
 const char *relative=path+sizeof(GM_ROOT)-1;
 static char legacy[128];
 if(strlen(relative)+sizeof(ROOT)>sizeof(legacy))return NULL;
 if(!strcmp(relative,"MegaMet/MegaMet.nro"))
  return valid(ROOT "MegaMan Fan legacy Collection/MegaMet.nro")?
   ROOT "MegaMan Fan legacy Collection/MegaMet.nro":NULL;
 snprintf(legacy,sizeof legacy,"%s%s",ROOT,relative);
 return valid(legacy)?legacy:NULL;
}
// FlashNX accepts the SWF as argv[1]. Leave its global library setting alone.
static const char *rokko_swf(void){
 static const char *paths[]={ROOT "Rokko_Chan/RokkoChan.swf","sdmc:/flashnx/RokkoChan.swf"};
 for(size_t i=0;i<sizeof(paths)/sizeof(*paths);i++){
  FILE *f=fopen(paths[i],"rb");
  if(f){fclose(f);return paths[i];}
 }
 return NULL;
}
int main(void){
 padConfigureInput(1,HidNpadStyleSet_NpadStandard);
 PadState pad;padInitializeDefault(&pad);
 if(R_FAILED(romfsInit()))return 1;
 if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),W,H,PIXEL_FORMAT_RGBA_8888,2))){romfsExit();return 1;}
 if(R_FAILED(framebufferMakeLinear(&fb))){framebufferClose(&fb);romfsExit();return 1;}
 FILE *f=fopen(PREF,"r");
 if(f){
  int v=0; if(fscanf(f,"%d %u %d",&pos,&stars,&v)<2){stars=0;pos=0;} if(v!=11){if(pos>=6)pos--;stars=(stars&63)|((stars>>1)&~63u);} if(pos<0||pos>=N)pos=0;
  stars&=(1u<<N)-1;fclose(f);
 }
 int msg=-1;bool dirty=true,notebook=false;
 padUpdate(&pad);
 while(appletMainLoop()){
  if(dirty&&!draw(msg,notebook))break;
  dirty=false;svcSleepThread(16666667);padUpdate(&pad);
  u64 k=padGetButtonsDown(&pad);if(!k)continue;
#ifndef HOST_TEST
  if(notebook){
   if(!back&&(k&HidNpadButton_B))notebook=false;
   else notesInput(k,&pad);
   dirty=true;continue;
  }
  if(msg<0&&(k&HidNpadButton_Minus)){
   if(loadFont()){notebook=true;row=back=0;status="";}else msg=4;
   dirty=true;continue;
  }
#endif
  if(k&HidNpadButton_Plus){save();break;}
  if(msg>=0){if(k&(HidNpadButton_B|HidNpadButton_A)){msg=-1;dirty=true;}continue;}
  dirty=true;
  if(k&(HidNpadButton_AnyLeft|HidNpadButton_L))pos=(pos+N-1)%N;
  else if(k&(HidNpadButton_AnyRight|HidNpadButton_R))pos=(pos+1)%N;
  else if(k&HidNpadButton_X){stars^=1u<<pos;if(!save())msg=3;}
  else if(k&HidNpadButton_Y){
   if(!stars)msg=2;
   else do{pos=(pos+1)%N;}while(!(stars&(1u<<pos)));
  }else if(k&HidNpadButton_A){
   const char *path=runner_path(games[pos]);
   if(!path)msg=0;
   else if(!envHasNextLoad())msg=1;
   else{
    const char *swf=!strcmp(path,ROKKO_NRO)?rokko_swf():NULL;
    char args[256];
    if(swf)snprintf(args,sizeof(args),"\"%s\" \"%s\"",path,swf);
    else snprintf(args,sizeof(args),"\"%s\"",path);
    if(R_SUCCEEDED(envSetNextLoad(path,args))){save();break;}
    msg=1;
   }
  }
 }
#ifndef HOST_TEST
 if(face){FT_Done_Face(face);FT_Done_FreeType(library);plExit();}
#endif
 framebufferClose(&fb);romfsExit();return 0;
}
