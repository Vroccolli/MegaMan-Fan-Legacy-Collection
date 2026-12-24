#include <switch.h>
#include <EGL/egl.h>
#include <sys/stat.h>
#include <cstdio>
static PadState pad;
static EGLDisplay display;
static EGLSurface surface;
static EGLContext context;
static AudioOutBuffer buffers[4];
alignas(4096) static int16_t pcm[4][2048];
static bool audio;
static unsigned fresh;
bool nx_audio_init(){
    if(R_FAILED(audoutInitialize())) return false;
    if(R_FAILED(audoutStartAudioOut())){audoutExit();return false;}
    audio=true;
    for(int i=0;i<4;i++){
        buffers[i].buffer=pcm[i];
        buffers[i].buffer_size=buffers[i].data_size=4096;
    }
    return true;
}
void nx_mix(int16_t*);
void nx_audio_tick(){
    if(!audio) return;
    for(int i=0;i<4;i++){
        AudioOutBuffer *b=nullptr;
        u32 count=0;
        if(fresh<4) b=&buffers[fresh++];
        else if(R_FAILED(audoutGetReleasedAudioOutBuffer(&b,&count)) || !count || !b) break;
        nx_mix((int16_t*)b->buffer);
        if(R_FAILED(audoutAppendAudioOutBuffer(b))) break;
    }
}
int nx_buttons(){
    if(!appletMainLoop()) return -1;
    padUpdate(&pad);
    u64 held=padGetButtons(&pad);
    if((held&HidNpadButton_Plus)&&(held&HidNpadButton_Minus)) return -1;
    const u64 keys[]={HidNpadButton_B,HidNpadButton_A,HidNpadButton_Y,HidNpadButton_X,
        HidNpadButton_L,HidNpadButton_R,HidNpadButton_ZL,HidNpadButton_ZR,
        HidNpadButton_StickR,HidNpadButton_StickL,HidNpadButton_Minus,HidNpadButton_Plus,
        HidNpadButton_Up|HidNpadButton_StickLUp,HidNpadButton_Down|HidNpadButton_StickLDown,
        HidNpadButton_Left|HidNpadButton_StickLLeft,HidNpadButton_Right|HidNpadButton_StickLRight};
    int mask=0;
    for(int i=0;i<16;i++) if(held&keys[i])mask|=1<<i;
    return mask;
}
void nx_swap(){eglSwapBuffers(display,surface);}
int godot_main();
int main(){
    mkdir("sdmc:/switch",0777);
    mkdir("sdmc:/switch/RockNRoll",0777);
    freopen("sdmc:/switch/RockNRoll/runtime.log","w",stdout);
    freopen("sdmc:/switch/RockNRoll/errors.log","w",stderr);
    setbuf(stdout,nullptr);setbuf(stderr,nullptr);
    printf("Rock N Roll / Godot 2.1.4\n");
    
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if(!eglInitialize(display,nullptr,nullptr))return 2;
    eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint attr[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,24,EGL_STENCIL_SIZE,8,EGL_NONE};
    EGLConfig cfg; EGLint n=0;
    if(!eglChooseConfig(display,attr,&cfg,1,&n)||!n){puts("EGL config failed");return 3;}
    surface=eglCreateWindowSurface(display,cfg,nwindowGetDefault(),nullptr);
    const EGLint ctx[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
    context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ctx);
    if(!eglMakeCurrent(display,surface,surface,context)){printf("EGL error %x\n",eglGetError());return 4;}
    eglSwapInterval(display,1);
    puts("EGL ready");
    int rc=godot_main();
    if(audio){audoutStopAudioOut();audoutExit();}
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
    return rc;
}
