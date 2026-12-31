#include <switch.h>
#include "recomp/runtime.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <vector>
#include <memory>
#include <cmath>
#include "pxtnService.h"

namespace {
constexpr int rate=48000, block=512;
struct File {
    std::vector<uint8_t> bytes;
    size_t pos=0;
    bool open(const char *name) {
        if(!name||strstr(name,"..")||strchr(name,':'))return false;
        char path[512];
        snprintf(path,sizeof(path),"sdmc:/switch/Rockman8FC/game/%s",name);
        for(char& c:path)if(c==92)c='/';
        FILE* f=fopen(path,"rb");if(!f)return false;
        fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
        if(n>0&&n<32000000)bytes.resize(n);
        bool ok=!bytes.empty()&&fread(bytes.data(),1,bytes.size(),f)==bytes.size();
        fclose(f);return ok;
    }
    static bool read(void* v,void* dst,int32_t s,int32_t n){
        auto& f=*(File*)v;
        if(s<0||n<0||size_t(s)*n>f.bytes.size()-f.pos)return false;
        memcpy(dst,f.bytes.data()+f.pos,size_t(s)*n);f.pos+=size_t(s)*n;return true;
    }
    static bool write(void*,const void*,int32_t,int32_t){return false;}
    static bool seek(void* v,int32_t mode,int32_t offset){
        auto& f=*(File*)v;
        int64_t p=mode==SEEK_SET?0:mode==SEEK_CUR?f.pos:f.bytes.size();
        p+=offset;if(p<0||size_t(p)>f.bytes.size())return false;
        f.pos=p;return true;
    }
    static bool tell(void* v,int32_t* p){*p=((File*)v)->pos;return true;}
};
struct Sound {
    std::vector<int16_t> pcm;
    size_t cursor=0;
    bool active=false,loop=false;
    bool load(const char* name){
        File file;if(!file.open(name))return false;
        auto& b=file.bytes;
        auto word=[&](size_t i){return b[i]|(b[i+1]<<8);};
        auto dword=[&](size_t i){return word(i)|(uint32_t(word(i+2))<<16);};
        if(b.size()<44||memcmp(b.data(),"RIFF",4)||memcmp(b.data()+8,"WAVE",4))return false;
        int ch=0,hz=0,bits=0;
        for(size_t i=12;i+8<=b.size();){
            size_t n=dword(i+4),start=i+8;
            if(n>b.size()-start)return false;
            if(!memcmp(b.data()+i,"fmt ",4)&&n>=16&&word(start)==1){
                ch=word(start+2);hz=dword(start+4);bits=word(start+14);
            }
            if(!memcmp(b.data()+i,"data",4)){
                if((bits!=8&&bits!=16)||(ch!=1&&ch!=2)||hz<8000||hz>96000)return false;
                size_t frames=n/(ch*bits/8);
                if(!frames)return false;
                auto sample=[&](size_t j){return bits==8?(int(b[start+j])-128)*256:int(int16_t(word(start+j*2)));};
                pcm.resize(frames*rate/hz*2);
                for(size_t k=0;k<pcm.size()/2;k++){
                    size_t t=k*hz,a=t/rate,z=std::min(a+1,frames-1);
                    float f=float(t%rate)/rate;
                    for(int c=0;c<2;c++){
                        int x=sample(a*ch+c%ch),y=sample(z*ch+c%ch);
                        pcm[2*k+c]=x+(y-x)*f;
                    }
                }
                return !pcm.empty();
            }
            i=start+n+(n&1);
        }
        return false;
    }
};
Sound sounds[160];
int loaded=0;
std::unique_ptr<pxtnService> tune;
bool playing=false,loop=true;
float volume=1;
Mutex lock;
struct Guard {Guard(){mutexLock(&lock);} ~Guard(){mutexUnlock(&lock);}};
Thread worker;
std::atomic<bool> running{false};
alignas(4096) int16_t samples[4][2048];
AudioOutBuffer buffers[4];
unsigned submitted=0,musicBlocks=0,effectBlocks=0,clips=0,failures=0;
int peak=0;
bool diagnostics=false;
void mix(int16_t* out){
    Guard guard;
    int32_t effects[block*2]={};
    memset(out,0,block*4);
    if(playing&&tune&&!tune->Moo(out,block*4))playing=false;
    for(int h=1;h<=loaded;++h){
        Sound& s=sounds[h];if(!s.active)continue;
        for(int i=0;i<block*2;++i){
            effects[i]+=s.pcm[s.cursor++];
            if(s.cursor==s.pcm.size()){
                s.cursor=0;
                if(!s.loop){s.active=false;break;}
            }
        }
    }
    int music=0,fx=0;
    for(int i=0;i<block*2;++i){
        music|=out[i];fx|=effects[i];
        int value=(int(out[i])*3+effects[i]*2)/4;
        peak=std::max(peak,abs(value));clips+=abs(value)>32767;
        out[i]=std::clamp(value,-32768,32767);
    }
    musicBlocks+=music!=0;effectBlocks+=fx!=0;
}
void pump(void*){
    unsigned next=0;
    while(running){
        AudioOutBuffer* b=nullptr;u32 count=0;
        if(next<4)b=&buffers[next++];
        else if(R_FAILED(audoutWaitPlayFinish(&b,&count,50000000))||!count||!b)continue;
        mix((int16_t*)b->buffer);
        if(R_FAILED(audoutAppendAudioOutBuffer(b))){Guard g;++failures;break;}
        {Guard g;++submitted;}
    }
}
void shutdown(){
    if(!running.exchange(false))return;
    threadWaitForExit(&worker);threadClose(&worker);
    audoutStopAudioOut();audoutExit();
}
void start(){
    if(running)return;
    FILE* f=fopen("sdmc:/switch/Rockman8FC/capture","r");
    if(f){diagnostics=true;fclose(f);}
    Result rc=audoutInitialize();
    if(R_FAILED(rc)){rt_crumb("Audio init failed %x",rc);return;}
    for(int i=0;i<4;i++){
        buffers[i].buffer=samples[i];buffers[i].buffer_size=4096;buffers[i].data_size=block*4;
    }
    rc=audoutStartAudioOut();
    if(R_SUCCEEDED(rc)){
        rc=threadCreate(&worker,pump,nullptr,nullptr,128*1024,0x2b,-2);
        if(R_SUCCEEDED(rc)){
            running=true;
            rc=threadStart(&worker);
            if(R_SUCCEEDED(rc)){atexit(shutdown);rt_crumb("Audio started 48000 stereo");return;}
            running=false;threadClose(&worker);
        }
        audoutStopAudioOut();
    }
    audoutExit();rt_crumb("Audio startup failed %x",rc);
}
void release(){
    std::unique_ptr<pxtnService> old;
    Guard guard;playing=false;old.swap(tune);
}
}
extern "C" void audioStats(){
    if(!diagnostics||!running)return;
    Guard g;
    rt_crumb("Audio blocks %u music %u effects %u peak %d clipped %u errors %u wav %d",submitted,musicBlocks,effectBlocks,peak,clips,failures,loaded);
}
#define RETURN(x) do{c->eax=(x);RT_RET_CDECL(c);return;}while(0)
extern "C" void f_4ecb30(Cpu* c){
    start();
    const char* name=rt_str(rt_arg(c,0));
    if(loaded>=159)RETURN(-1);
    int h=loaded+1;
    if(!sounds[h].load(name))rt_crumb("WAV unavailable %s",name);
    Guard g; loaded=h;RETURN(h);
}
extern "C" void f_4e8f60(Cpu* c){
    unsigned h=rt_arg(c,0);Guard g;
    if(h&&h<=unsigned(loaded))sounds[h].active=false;
    RETURN(0);
}
extern "C" void f_4ec4b0(Cpu* c){
    unsigned h=rt_arg(c,0);Guard g;
    if(!h||h>unsigned(loaded)||sounds[h].pcm.empty())RETURN(-1);
    auto& s=sounds[h];s.cursor=0;s.loop=rt_arg(c,1)==3;s.active=true;
    RETURN(0);
}
extern "C" void f_580010e0(Cpu* c){start();RETURN(1);}
extern "C" void f_580012e0(Cpu* c){release();RETURN(1);}
extern "C" void f_580015f0(Cpu* c){release();RETURN(1);}
extern "C" void f_58001420(Cpu* c){
    const char* path=rt_str(rt_arg(c,2));
    File file;
    auto p=std::make_unique<pxtnService>(File::read,File::write,File::seek,File::tell);
    if(!file.open(path)||p->init()!=pxtnOK||!p->set_destination_quality(2,rate)||p->read(&file)!=pxtnOK||p->tones_ready()!=pxtnOK){
        rt_crumb("Music unavailable %s",path);release();RETURN(1);
    }
    if(diagnostics)rt_crumb("Music loaded %s",path);
    Guard g;playing=false;tune.swap(p);RETURN(1);
}
extern "C" void f_58001730(Cpu* c){
    Guard g;volume=std::clamp(rt_argf(c,0),0.f,1.f);
    if(tune)tune->moo_set_master_volume(volume);
    RETURN(1);
}
extern "C" void f_58001790(Cpu* c){
    Guard g;loop=rt_arg(c,0)!=0;if(tune)tune->moo_set_loop(loop);RETURN(1);
}
extern "C" void f_58001750(Cpu* c){Guard g;playing=false;RETURN(1);}
extern "C" void f_58001610(Cpu* c){
    Guard g;
    if(tune){
        pxtnVOMITPREPARATION prep{};
        prep.flags=loop?pxtnVOMITPREPFLAG_loop:0;
        prep.master_volume=volume;
        playing=tune->moo_preparation(&prep);
        if(diagnostics)rt_crumb("Music playing %d loop %d volume %d",playing,loop,int(volume*100));
    }
    RETURN(1);
}
