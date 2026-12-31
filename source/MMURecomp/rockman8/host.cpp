#include <switch.h>
#include "recomp/runtime.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cmath>
#include "recomp/shims.h"

namespace {
PadState pad;
unsigned frames=0;
struct Binding { u64 mask; int key; };
constexpr Binding bindings[] = {
    {HidNpadButton_B,'X'}, {HidNpadButton_Y,'Z'}, {HidNpadButton_Plus,'C'},
    {HidNpadButton_L,'A'}, {HidNpadButton_R,'S'},
    {HidNpadButton_Left|HidNpadButton_StickLLeft,37},
    {HidNpadButton_Up|HidNpadButton_StickLUp,38},
    {HidNpadButton_Right|HidNpadButton_StickLRight,39},
    {HidNpadButton_Down|HidNpadButton_StickLDown,40},
    {HidNpadButton_Minus,27}
};
u64 poll() {
    if(!appletMainLoop()) std::exit(0);
    padUpdate(&pad);
    return padGetButtons(&pad);
}
}
extern "C" void rt_load_progress() {}
extern "C" void audioStats();
extern "C" uint64_t r8_clock(){return armTicksToNs(armGetSystemTick());}
extern "C" void f_527660(Cpu* c){
    rt_wr32(0x94cdf0,16667);rt_wr32(0x94cdf4,0);
    c->eax=0; RT_RET_CDECL(c);
}
extern "C" void f_525b70(Cpu* c){
#ifndef R8_TEST
    static uint64_t last;
    uint64_t now=r8_clock();
    if(last && now-last<16666667)svcSleepThread(16666667-(now-last));
    last=r8_clock();
#endif
    c->eax=0; RT_RET_CDECL(c);
}
// MSVC's _CIsin and _CIcos take and return ST(0).
extern "C" void f_694820(Cpu* c){c->st[c->top]=std::sin(c->st[c->top]);RT_RET_CDECL(c);}
extern "C" void f_694a00(Cpu* c){c->st[c->top]=std::cos(c->st[c->top]);RT_RET_CDECL(c);}
extern "C" void f_694910(Cpu* c){
    double v=std::trunc(c->st[c->top]);
    c->top=(c->top+1)&7;
    c->eax=v>=INT32_MIN && v<=INT32_MAX ? (uint32_t)(int32_t)v : 0x80000000u;
    RT_RET_CDECL(c);
}
extern "C" void (*rt_entry_hook)(uint32_t);
static void openingTrace(uint32_t va){
    static unsigned calls;
    if(frames>=1980 && frames<2200 && (++calls%3000000==0 || va==0x67083c || va==0x4c2950))
        rt_crumb("Intro frame %u function %x",frames,va);
}
int main(int,char**) {
    rt_log_init("sdmc:/switch/Rockman8FC");
#ifdef R8_TEST
    setenv("RECOMP_TRACE_LOAD","1",1);
    setenv("RECOMP_STACK_NOTES","1",1);
#endif
    rt_crumb("Rockman 8 FC 3.13b / ARM64 startup");
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    if(!rt_init("sdmc:/switch/Rockman8FC/game")) {
        rt_crumb("Cannot load Rockman8FC.exe and pxtone.dll or reserve memory");
        return 1;
    }
    // Redirect just the 3.13b opening caption sheet to a loose file.
    constexpr char original[]="./image/image/introB/mm8optxt2.bmp";
    constexpr char english[]="./image/mm8optxt2.bmp";
    static_assert(sizeof(english)<=sizeof(original));
    if(FILE* f=fopen("sdmc:/switch/Rockman8FC/game/image/mm8optxt2.bmp","rb")){
        fseek(f,0,SEEK_END);
        if(ftell(f)==983094 && !memcmp(rt_mem+0x704bc0,original,sizeof(original))){
            memcpy(rt_mem+0x704bc0,english,sizeof(english));
            rt_crumb("English opening captions selected");
        }
        fclose(f);
    }
    if(FILE* f=fopen("sdmc:/switch/Rockman8FC/capture","r")){
        fclose(f);rt_entry_hook=openingTrace;
    }
    rt_crumb("Loaded modules, entering translated code");
    int result=rt_run_entry();
    rt_crumb("Game returned %d",result);
    return result;
}

#define ARG(i) rt_arg(c,i)
#define FN(d,n) extern "C" void imp_##d##__##n(Cpu* c)
#define RET(v,n) do { c->eax=(uint32_t)(v);RT_RET_STDCALL(c,n);return; } while(0)
// 3.13b CRT routines use computed jumps into unrolled byte-copy tails.
// Perform the same cdecl operations without dispatching into mid-function code.
extern "C" void f_672300(Cpu* c){
    auto dst=ARG(0),src=ARG(1),len=ARG(2);
    if(dst>RT_GUEST_SIZE||src>RT_GUEST_SIZE||len>RT_GUEST_SIZE-dst||len>RT_GUEST_SIZE-src)
        rt_fault(0x672300,"memmove range");
    memmove(rt_mem+dst,rt_mem+src,len);
    c->eax=dst; RT_RET_CDECL(c);
}
extern "C" void f_674150(Cpu* c){f_672300(c);}
// This runtime has one guest CPU. Keep the optional DxLib async worker pool empty.
extern "C" void f_5037f0(Cpu* c){
    rt_wr32(0x92bb54,0);
    rt_wr32(0x92bb58,0);
    rt_crumb("DxLib worker pool disabled");
    c->eax=0; RT_RET_CDECL(c);
}
extern "C" void f_672280(Cpu* c){
    auto dst=ARG(0),len=ARG(2);
    if(dst>RT_GUEST_SIZE||len>RT_GUEST_SIZE-dst)rt_fault(0x672280,"memset range");
    memset(rt_mem+dst,ARG(1),len);
    c->eax=dst; RT_RET_CDECL(c);
}
FN(USER32,GetKeyboardState) {
    auto* keys=rt_mem+ARG(0);
    memset(keys,0,256);
    u64 down=poll();
#ifdef R8_TEST
    static int prev=-1;
    if(frames!=unsigned(prev)&&frames%60==0){rt_crumb("keyboard poll %u",frames);prev=frames;}
    if(frames>=60 && frames%65<6)down|=HidNpadButton_B;
    if(frames>=400 && frames%65<6)down|=HidNpadButton_Y;
    if(frames>720)down|=HidNpadButton_Right;
#endif
    for(auto b:bindings) if(down&b.mask) keys[b.key]=128;
    RET(1,1);
}
FN(KERNEL32,QueryPerformanceFrequency) {
    rt_wr32(ARG(0),1000000);rt_wr32(ARG(0)+4,0);RET(1,1);
}
FN(KERNEL32,GlobalAlloc){RET(rt_calloc(1,ARG(1)),2);}
FN(KERNEL32,GlobalFree){if(ARG(0))rt_free(ARG(0));RET(0,1);}
FN(KERNEL32,GlobalSize){RET(rt_msize(ARG(0)),1);}
FN(KERNEL32,GlobalLock){RET(ARG(0),1);}
FN(KERNEL32,GlobalUnlock){RET(0,1);}
FN(KERNEL32,lstrlenA){RET(ARG(0)?strlen(rt_str(ARG(0))):0,1);}
FN(KERNEL32,lstrcmpA){RET(strcmp(rt_str(ARG(0)),rt_str(ARG(1))),2);}
FN(KERNEL32,lstrcpyA){strcpy((char*)rt_ptr(ARG(0)),rt_str(ARG(1)));RET(ARG(0),2);}
FN(KERNEL32,lstrcatA){strcat((char*)rt_ptr(ARG(0)),rt_str(ARG(1)));RET(ARG(0),2);}
FN(KERNEL32,GlobalMemoryStatus){
    uint32_t m=ARG(0), freeRam=RT_HEAP_END-RT_HEAP_BASE;
    rt_wr32(m,32);rt_wr32(m+4,0);
    for(int i=2;i<8;i++)rt_wr32(m+4*i,freeRam);
    RET(0,1);
}
FN(KERNEL32,MulDiv){
    int64_t p=int64_t(int32_t(ARG(0)))*int32_t(ARG(1)),d=int32_t(ARG(2));
    if(!d)RET(-1,3);
    int64_t r=(std::abs(p)+std::abs(d)/2)/std::abs(d);
    if((p<0)!=(d<0))r=-r;
    RET(r>INT32_MAX||r<INT32_MIN?-1:r,3);
}
FN(USER32,MessageBoxA){
    rt_crumb("MessageBox: %s",ARG(1)?rt_str(ARG(1)):"");
    RET(1,4);
}
FN(USER32,GetSystemMetrics){RET(ARG(0)==0?1280:ARG(0)==1?720:0,1);}
FN(USER32,SystemParametersInfoA){
    if(ARG(0)==48 && ARG(2)){
        rt_wr32(ARG(2),0);rt_wr32(ARG(2)+4,0);rt_wr32(ARG(2)+8,1280);rt_wr32(ARG(2)+12,720);RET(1,4);
    }
    RET(0,4);
}
FN(USER32,EnumDisplaySettingsA){
    if(ARG(1)!=0 && ARG(1)<0xfffffffeu) RET(0,3);
    auto p=ARG(2);
    rt_wr32(p+40,0x005c0000);rt_wr32(p+104,32);rt_wr32(p+108,1280);
    rt_wr32(p+112,720);rt_wr32(p+120,60);RET(1,3);
}
FN(USER32,GetMonitorInfoA){
    for(unsigned o:{4,20}){
        rt_wr32(ARG(1)+o,0);rt_wr32(ARG(1)+o+4,0);rt_wr32(ARG(1)+o+8,1280);rt_wr32(ARG(1)+o+12,720);
    }
    rt_wr32(ARG(1)+36,1);RET(1,2);
}
FN(USER32,GetCursorPos){rt_wr32(ARG(0),640);rt_wr32(ARG(0)+4,360);RET(1,1);}
FN(USER32,ClipCursor){RET(1,1);}
FN(USER32,SetClassLongA){RET(0,3);}
FN(USER32,BringWindowToTop){RET(1,1);}
FN(USER32,AttachThreadInput){RET(1,3);}
FN(USER32,SetWindowsHookExA){RET(0,4);}
FN(USER32,UnhookWindowsHookEx){RET(0,1);}
FN(USER32,SetMenu){RET(1,2);}
FN(USER32,DrawMenuBar){RET(1,1);}
FN(USER32,GetMenuItemCount){RET(-1,1);}
FN(USER32,GetQueueStatus){RET(0,1);}
FN(USER32,PostMessageA){RET(0,4);}
FN(USER32,SendMessageA){RET(0,4);}
FN(USER32,DefWindowProcA){RET(0,4);}
FN(USER32,PostQuitMessage){rt_crumb("Window closed");std::exit(ARG(0));}
FN(USER32,ChangeDisplaySettingsA){RET(ARG(0)?-2:0,2);}
FN(GDI32,CreateCompatibleDC){RET(0x20002,1);}
FN(GDI32,DeleteDC){RET(1,1);}
FN(GDI32,SelectObject){RET(0x30000,2);}
FN(GDI32,EnumFontFamiliesExA){RET(0,5);}
FN(GDI32,CreateFontA){RET(0x30010,14);}
FN(GDI32,GetTextMetricsA){
    uint32_t p=ARG(1);memset(rt_ptr(p),0,56);rt_wr32(p,16);rt_wr32(p+4,12);
    rt_wr32(p+8,4);rt_wr32(p+20,8);rt_wr32(p+24,16);RET(1,2);
}
FN(GDI32,GetGlyphOutlineA){RET(-1,7);}
FN(GDI32,SetBkMode){RET(2,2);}
FN(GDI32,SetTextColor){RET(0,2);}
FN(GDI32,SetBkColor){RET(0xffffff,2);}
namespace {
Framebuffer fb;
bool active=false;
void closeDisplay(){if(active) framebufferClose(&fb);active=false;}
int display(uint32_t pixels,uint32_t info){
    if(!pixels||!info||info>RT_GUEST_SIZE-52)return 0;
    int w=rt_rd32(info+4),sh=rt_rd32(info+8),bits=rt_rd32(info+12)>>16;
    if(w<1||w>4096||!sh||sh>4096||sh< -4096||(bits!=16&&bits!=24&&bits!=32))return 0;
    int h=abs(sh),pitch=((w*bits+31)/32)*4;
    if(pixels>RT_GUEST_SIZE-pitch*h)return 0;
    ++frames;
#ifdef R8_TEST
    if(frames%100!=0 && frames!=1)return h;
#endif
    if(!active){
        if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),1280,720,PIXEL_FORMAT_RGBA_8888,2)))return 0;
        if(R_FAILED(framebufferMakeLinear(&fb))){framebufferClose(&fb);return 0;}
        active=true;atexit(closeDisplay);
        rt_crumb("First DIB %dx%d %d bpp",w,sh,bits);
    }
    if(!appletMainLoop())exit(0);
    u32 stride;
    auto* out=(uint8_t*)framebufferBegin(&fb,&stride);
    int width=std::min(1280,w*720/h), height=std::min(720,h*1280/w);
    // Both 1x and 2x window modes contain the same 256x224 pixel grid.
    if(w*224==h*256){width=768;height=672;}
    bool rgb565=rt_rd32(info+16)==3 && rt_rd32(info+40)==0xf800;
    if(bits==16 && w==512 && h==448){
        // The 512x448 DIB uses 2x pixels. Expand pairs to AAB, preserving
        // the exact nearest-neighbour sampling even on non-doubled rows.
        static uint32_t color[65536];
        static int format=-1;
        if(format!=int(rgb565)){
            for(unsigned v=0;v<65536;v++){
                unsigned r=((v>>(rgb565?11:10))&31)*255/31;
                unsigned g=rgb565?((v>>5)&63)*255/63:((v>>5)&31)*255/31;
                color[v]=0xff000000u|((v&31)*255/31<<16)|(g<<8)|r;
            }
            format=rgb565;
        }
        static uint8_t* lastBuffer;
        if(lastBuffer!=out){memset(out,0,720*stride);lastBuffer=out;}
        for(int y=0;y<224;y++){
            auto* src=(const uint16_t*)(rt_mem+pixels+(sh<0?2*y:447-2*y)*pitch);
            auto* next=src+(sh<0?512:-512);
            auto* dst=(uint32_t*)(out+(24+y*3)*stride)+256;
            auto row=[](uint32_t* to,const uint16_t* from){
                for(int x=0;x<256;x++){
                    to[3*x]=to[3*x+1]=color[from[2*x]];
                    to[3*x+2]=color[from[2*x+1]];
                }
            };
            row(dst,src);
            memcpy((uint8_t*)dst+stride,dst,3072);
            auto* third=(uint32_t*)((uint8_t*)dst+stride*2);
            if(!memcmp(src,next,1024))memcpy(third,dst,3072);else row(third,next);
        }
    }else{
    int column[1280];
    for(int x=0;x<width;x++)column[x]=(x*w/width)*(bits/8);
    memset(out,0,720*stride);
    int previous=-1;
    for(int y=0;y<height;y++){
        int sy=y*h/height;
        auto* src=rt_mem+pixels+(sh<0?sy:h-1-sy)*pitch;
        auto* dst=(uint32_t*)(out+(y+(720-height)/2)*stride)+(1280-width)/2;
        if(sy==previous){memcpy(dst,(uint8_t*)dst-stride,width*4);continue;}
        previous=sy;
        for(int x=0;x<width;x++){
            auto* p=src+column[x];
            unsigned r,g,b;
            if(bits==16){
                unsigned v=p[0]+256*p[1];
                r=((v>>(rgb565?11:10))&31)*255/31;
                g=rgb565?((v>>5)&63)*255/63:((v>>5)&31)*255/31;
                b=(v&31)*255/31;
            }else{r=p[2];g=p[1];b=p[0];}
            dst[x]=0xff000000u|(b<<16)|(g<<8)|r;
        }
    }
    }
    static bool capturing=false;
    if(frames==1||frames==30||frames==120||frames%100==0||
       (capturing && frames>=1600 && frames<1800 && frames%20==0)){
        rt_crumb("Rendered frame %u",frames);
        if(frames%200==0)audioStats();
        if(FILE* marker=fopen("sdmc:/switch/Rockman8FC/capture","r")){
            capturing=true;
            fclose(marker);
            char path[128]="sdmc:/switch/Rockman8FC/screen.rgba";
#ifdef R8_TEST
            snprintf(path,sizeof(path),"sdmc:/switch/Rockman8FC/test%u.rgba",frames);
#endif
            if(FILE* shot=fopen(path,"wb")){
                if(stride==5120)fwrite(out,1,720*stride,shot);
                else for(int y=0;y<720;y++)fwrite(out+y*stride,4,1280,shot);
                fclose(shot);
                if(FILE* pos=fopen("sdmc:/switch/Rockman8FC/frame.txt","w")){
                    fprintf(pos,"%u",frames);fclose(pos);
                }
            }
        }
    }
    framebufferEnd(&fb);
    return h;
}
}
FN(GDI32,SetDIBitsToDevice){RET(display(ARG(9),ARG(10)),12);}
FN(GDI32,StretchDIBits){RET(display(ARG(9),ARG(10)),13);}
FN(GDI32,CreateDIBSection){
    int w=rt_rd32(ARG(1)+4),h=rt_rd32(ARG(1)+8),bpp=rt_rd32(ARG(1)+12)>>16;
    if(w<1||w>4096||!h||h>4096||h< -4096||bpp<1||bpp>32)RET(0,6);
    uint32_t buf=rt_calloc(abs(h),((w*bpp+31)/32)*4);
    rt_wr32(ARG(3),buf);RET(buf,6);
}
FN(DSOUND,DirectSoundCreate){rt_wr32(ARG(1),0);RET(0x88780078,3);}
FN(WINMM,waveOutOpen){RET(2,6);}
FN(USER32,FindWindowA){RET(0,2);}
FN(USER32,RegisterWindowMessageA){RET(0xc000,1);}
FN(USER32,LoadIconA){RET(1,2);}
FN(USER32,LoadCursorA){RET(1,2);}
FN(USER32,RegisterClassExA){RET(1,1);}
FN(USER32,CreateWindowExA){
    rt_crumb("CreateWindowExA %ux%u",ARG(6),ARG(7));
    RET(0x10020,12);
}
FN(USER32,PeekMessageA){poll();RET(0,5);}
FN(USER32,AdjustWindowRectEx){RET(1,4);}
FN(USER32,GetWindowRect){rt_wr32(ARG(1),0);rt_wr32(ARG(1)+4,0);rt_wr32(ARG(1)+8,1280);rt_wr32(ARG(1)+12,720);RET(1,2);}
FN(USER32,GetClientRect){imp_USER32__GetWindowRect(c);}
FN(USER32,ClientToScreen){RET(1,2);}
FN(USER32,SetWindowPos){RET(1,7);}
FN(USER32,MoveWindow){RET(1,6);}
FN(USER32,SetWindowTextA){RET(1,2);}
FN(USER32,SetActiveWindow){RET(0x10020,1);}
FN(USER32,SetForegroundWindow){RET(1,1);}
FN(USER32,SetTimer){RET(ARG(1)?ARG(1):1,4);}
FN(USER32,KillTimer){RET(1,2);}
FN(USER32,SetCursor){RET(1,1);}
FN(USER32,ShowCursor){RET(ARG(0)?0:-1,1);}
FN(USER32,SetWindowLongA){RET(0,3);}
FN(USER32,GetWindowLongA){RET(0,2);}
FN(USER32,DestroyWindow){RET(1,1);}
FN(USER32,UnregisterClassA){RET(1,2);}
FN(USER32,GetWindowThreadProcessId){if(ARG(1))rt_wr32(ARG(1),0x1000);RET(0x1004,2);}
FN(SHELL32,DragAcceptFiles){RET(0,2);}
FN(GDI32,GetStockObject){RET(0x30000+ARG(0),1);}
FN(GDI32,CreateSolidBrush){RET(0x30020,1);}
FN(GDI32,DeleteObject){RET(1,1);}
FN(USER32,ShowWindow){RET(1,2);}
FN(USER32,UpdateWindow){RET(1,1);}
FN(USER32,GetDC){RET(0x20001,1);}
FN(USER32,ReleaseDC){RET(1,2);}
FN(GDI32,GetDeviceCaps){
    switch(ARG(1)){
        case 8:RET(1280,2);
        case 10:RET(720,2);
        case 12:RET(32,2);
        case 14:RET(1,2);
        case 88: case 90: RET(96,2);
        default:RET(0,2);
    }
}
namespace {
struct Api {const char* dll;const char* name;RtFn fn;};
const Api api[]={
    {"winmm.dll","timeGetDevCaps",[](Cpu*c){if(ARG(1)<8)RET(97,2);rt_wr32(ARG(0),1);rt_wr32(ARG(0)+4,1000);RET(0,2);}},
    {"winmm.dll","timeGetTime",[](Cpu*c){RET(armTicksToNs(armGetSystemTick())/1000000,0);}},
    {"winmm.dll","timeBeginPeriod",[](Cpu*c){RET(0,1);}},
    {"winmm.dll","timeEndPeriod",[](Cpu*c){RET(0,1);}},
    {"winmm.dll","joyGetPosEx",[](Cpu*c){RET(167,2);}},
    {"winmm.dll","joyGetDevCapsA",[](Cpu*c){RET(6,3);}},
    {"ole32.dll","CoInitializeEx",[](Cpu*c){RET(0,2);}},
    {"ole32.dll","CoUninitialize",[](Cpu*c){RET(0,0);}},
    {"ole32.dll","CoFreeUnusedLibraries",[](Cpu*c){RET(0,0);}},
    {"ole32.dll","CoCreateInstance",[](Cpu*c){rt_wr32(ARG(4),0);RET(0x80040154,5);}},
    {"ole32.dll","CoTaskMemAlloc",[](Cpu*c){RET(rt_malloc(ARG(0)),1);}},
    {"ole32.dll","CoTaskMemFree",[](Cpu*c){if(ARG(0))rt_free(ARG(0));RET(0,1);}},
    {"imm32.dll","ImmGetContext",[](Cpu*c){RET(0,1);}},
    {"imm32.dll","ImmReleaseContext",[](Cpu*c){RET(1,2);}},
    {"imm32.dll","ImmSetOpenStatus",[](Cpu*c){RET(0,2);}},
    {"imm32.dll","ImmGetOpenStatus",[](Cpu*c){RET(0,1);}},
    {"comctl32.dll","InitCommonControls",[](Cpu*c){RET(0,0);}},
    {"user32.dll","WINNLSEnableIME",[](Cpu*c){RET(0,2);}},
    {"ws2_32.dll","WSAStartup",[](Cpu*c){RET(10091,2);}},
    {"ws2_32.dll","WSACleanup",[](Cpu*c){RET(0,0);}}
};
constexpr uint32_t count=sizeof api/sizeof api[0];
}
extern "C" uint32_t r8_module(const char* dll){
    for(unsigned i=0;i<count;++i)if(!strcmp(api[i].dll,dll))return 0x71000000+i;
    return 0;
}
extern "C" uint32_t r8_address(uint32_t mod,const char* name){
    for(unsigned i=0;i<count;++i)
        if(!strcmp(api[i].name,name)&&r8_module(api[i].dll)==mod)return 0x72000000+i*16;
    return 0;
}
extern "C" int r8_dispatch(Cpu* c,uint32_t target){
    uint32_t index=target-0x72000000;
    if(index>=count*16||index%16)return 0;
    api[index/16].fn(c);
    return 1;
}
