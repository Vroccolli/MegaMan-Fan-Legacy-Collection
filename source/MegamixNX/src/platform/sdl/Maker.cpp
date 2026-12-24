#ifdef __SWITCH__
#include <switch.h>
#include <sys/socket.h>
#include <poll.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <zlib.h>
#include <algorithm>
#include <stdexcept>
#include "util/Fs.h"
#include "platform/sdl/Host.h"
#include "platform/sdl/Ui.h"
#include "render/Renderer.h"
#include "util/Png.h"
using namespace gm;
using namespace gm::host;

namespace {
using std::string;
using std::runtime_error;
constexpr size_t limit = 16*1024*1024;
void check(int n, const char* op) {
    if (n < 0) throw runtime_error(string(op)+" failed ("+std::to_string(n)+")");
}
struct Network {
    Network() { if (R_FAILED(socketInitializeDefault())) throw runtime_error("Network unavailable"); }
    ~Network() { socketExit(); }
};
struct Client {
    mbedtls_net_context net;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config config;
    mbedtls_x509_crt trust;
    mbedtls_ctr_drbg_context rng;
    mbedtls_entropy_context entropy;
    Client() {
        mbedtls_net_init(&net);
        mbedtls_ssl_init(&ssl);
        mbedtls_ssl_config_init(&config);
        mbedtls_x509_crt_init(&trust);
        mbedtls_ctr_drbg_init(&rng);
        mbedtls_entropy_init(&entropy);
    }
    ~Client() {
        mbedtls_net_free(&net);
        mbedtls_ssl_free(&ssl);
        mbedtls_ssl_config_free(&config);
        mbedtls_x509_crt_free(&trust);
        mbedtls_ctr_drbg_free(&rng);
        mbedtls_entropy_free(&entropy);
    }
};
// Yuzu implements BSD Send/Recv but stubs BSD Read.
int transmit(void* ctx,const unsigned char* data,size_t n) {
    return send(static_cast<mbedtls_net_context*>(ctx)->fd,data,n,0);
}
int receive(void* ctx,unsigned char* data,size_t n) {
    pollfd fd{static_cast<mbedtls_net_context*>(ctx)->fd,POLLIN,0};
    if(poll(&fd,1,15000)<=0) return MBEDTLS_ERR_SSL_TIMEOUT;
    return recv(fd.fd,data,n,0);
}
string get(const string& game, const string& host, const string& path) {
    Client c;
    std::vector<unsigned char> pem;
    if (!gm::readFile(game+"/cacert.pem",pem)) throw runtime_error("Missing cacert.pem");
    pem.push_back(0);
    check(mbedtls_x509_crt_parse(&c.trust,pem.data(),pem.size()),"CA bundle");
    check(mbedtls_ctr_drbg_seed(&c.rng,mbedtls_entropy_func,&c.entropy,nullptr,0),"RNG");
    check(mbedtls_ssl_config_defaults(&c.config,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT),"TLS setup");
    mbedtls_ssl_conf_authmode(&c.config,MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&c.config,&c.trust,nullptr);
    mbedtls_ssl_conf_rng(&c.config,mbedtls_ctr_drbg_random,&c.rng);
    mbedtls_ssl_conf_read_timeout(&c.config,15000);
    check(mbedtls_ssl_setup(&c.ssl,&c.config),"TLS");
    check(mbedtls_ssl_set_hostname(&c.ssl,host.c_str()),"hostname");
    fprintf(stderr,"[maker] connecting to %s\n",host.c_str());
    check(mbedtls_net_connect(&c.net,host.c_str(),"443",MBEDTLS_NET_PROTO_TCP),"connection");
    mbedtls_ssl_set_bio(&c.ssl,&c.net,transmit,receive,nullptr);
    check(mbedtls_ssl_handshake(&c.ssl),"TLS handshake");
    string request="GET "+path+" HTTP/1.1\r\nHost: "+host+"\r\nUser-Agent: MegamixNX/1\r\nConnection: close\r\n\r\n";
    for(size_t p=0;p<request.size();) {
        int n=mbedtls_ssl_write(&c.ssl,(const unsigned char*)request.data()+p,request.size()-p);
        if(n<=0) throw runtime_error("Request failed");
        p+=n;
    }
    string raw;
    unsigned char buf[8192];
    for(;;) {
        int n=mbedtls_ssl_read(&c.ssl,buf,sizeof(buf));
        if(!n || n==MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) break;
        check(n,"read");
        raw.append((char*)buf,n);
        if(raw.size()>limit+65536) throw runtime_error("Download too large");
    }
    auto split=raw.find("\r\n\r\n");
    if(split==string::npos || raw.substr(8,5)!=" 200 ") throw runtime_error("Level unavailable");
    string h=raw.substr(0,split), body=raw.substr(split+4);
    for(char& x:h) x=tolower((unsigned char)x);
    if(h.find("transfer-encoding: chunked")!=string::npos) {
        string result;
        for(size_t p=0;;) {
            size_t q=body.find("\r\n",p);
            if(q==string::npos || q==p || q-p>8) throw runtime_error("Bad chunk");
            auto size=std::stoul(body.substr(p,q-p),nullptr,16);
            p=q+2;
            if(size>limit || size>body.size()-p || body.compare(p+size,2,"\r\n")) throw runtime_error("Incomplete response");
            if(!size) return result;
            result.append(body,p,size);
            p+=size+2;
        }
    }
    auto len=h.find("content-length:");
    if(len!=string::npos && std::stoul(h.substr(len+15))!=body.size()) throw runtime_error("Short download");
    return body;
}
string download(const string& game,const string& save,unsigned number) {
    if(!number || number>99999999) throw runtime_error("Invalid ID");
    string id=std::to_string(number);
    string dir=save+"/Levels", dest=dir+"/"+id+".mmlv";
    gm::makeDirs(dir);
    if(access(dest.c_str(),F_OK)==0) return "Already saved: "+id;
    Network network;
    string ticket=get(game,"api.megamanmaker.com","/level/download/"+id);
    const string prefix="https://cdn.megamanmaker.com";
    auto start=ticket.find(prefix);
    if(start==string::npos) throw runtime_error("Missing level URL");
    start+=prefix.size();
    string path=ticket.substr(start,ticket.find('"',start)-start);
    string suffix="/"+id+".mmlv.gz";
    if(path.size()>160 || path.rfind("/levels/",0)!=0 || path.size()<7+suffix.size() ||
       path.compare(path.size()-suffix.size(),suffix.size(),suffix) ||
       path.substr(7,path.size()-suffix.size()-7).find_first_not_of("/0123456789")!=string::npos)
        throw runtime_error("Unexpected level URL");
    string gzip=get(game,"cdn.megamanmaker.com",path);
    string level(32*1024*1024,'\0');
    z_stream z{};
    z.next_in=(Bytef*)gzip.data(); z.avail_in=gzip.size();
    z.next_out=(Bytef*)level.data(); z.avail_out=level.size();
    if(inflateInit2(&z,31)!=Z_OK) throw runtime_error("Cannot initialize gzip");
    int status=inflate(&z,Z_FINISH);
    inflateEnd(&z);
    if(status!=Z_STREAM_END || z.avail_in) throw runtime_error("Invalid or oversized level");
    level.resize(z.total_out);
    if(level.rfind("[Level]",0)!=0 || level.find("\n1a=\"")==string::npos || level.find('\0')!=string::npos)
        throw runtime_error("Invalid level data");
    string tmp=dest+".part";
    FILE* f=fopen(tmp.c_str(),"wb");
    if(!f) throw runtime_error("Cannot open temporary file");
    bool ok=fwrite(level.data(),1,level.size(),f)==level.size();
    if(fclose(f) || !ok || access(dest.c_str(),F_OK)==0 || rename(tmp.c_str(),dest.c_str())) {
        remove(tmp.c_str());
        throw runtime_error("Unable to save level");
    }
    fprintf(stderr,"[maker] saved %s (%zu bytes)\n",dest.c_str(),level.size());
    return "Saved "+id+" in Play > My Levels";
}
void defaults(const string& save) {
    gm::makeDirs(save+"/Settings");
    auto seed=[&](string name,const char* text) {
        string p=save+"/Settings/"+name+".ini";
        if(access(p.c_str(),F_OK)==0) return;
        if(auto f=fopen(p.c_str(),"wb")) { fputs(text,f); fclose(f); }
    };
    seed("Profile","[Profile]\r\nName=\"Player\"\r\nIcon=\"0\"\r\n");
    seed("Settings","[Settings]\r\nPromptedEmail=\"1\"\r\nuseOldControllerSystem=\"1\"\r\n");
}
}
void makerStart(SdlPlatform& platform,bool gles,const string& game,const string& save,bool test) {
    defaults(save);
    unsigned id=0;
    if(test) {
        if(auto f=fopen("sdmc:/switch/MegamixNX/maker-download.txt","r")) {
            fscanf(f,"%u",&id);
            fclose(f);
        }
    }
    Renderer r; if(!r.init(true,gles)) return; Painter paint(r);
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    string digits="00104213",msg;
    if(test && id && id<100000000) {
        digits=std::to_string(id);
        digits.insert(0,8-digits.size(),'0');
    }
    size_t pos=7;
    auto draw = [&](const string& status, bool capture) {
        int w,h;
        platform.drawableSize(w,h);
        r.bindTarget(-1,w,h);
        r.setViewport(0,0,w,h);
        r.setProjection(0,0,1280,720);
        auto white=rgb(246,250,255), cyan=rgb(74,222,246), muted=rgb(170,197,225);
        r.clear(rgb(10,21,44),1);
        paint.rect(0,0,1280,8,cyan,1);
        paint.text(100,74,3,"MEGA MAN MAKER",cyan,1);
        paint.text(100,132,6,"Community levels",white,1);
        paint.text(100,235,3,"LEVEL ID",muted,1);
        for(size_t n=0;n<8;n++) {
            double x=100+86*n;
            paint.rect(x,277,76,94,n==pos?cyan:rgb(29,53,85),1);
            paint.textCentered(x+38,324,8,digits.substr(n,1),n==pos?rgb(10,21,44):white,1);
        }
        paint.text(100,402,3,"Left / Right select digit     Up / Down change",muted,1);
        paint.text(100,480,3,status.empty()?"Open Play > My Levels in game to play saved levels.":status,cyan,1);
        paint.rect(100,572,450,78,rgb(37,94,189),1);
        paint.textCentered(325,611,4,"X  Download",white,1);
        paint.rect(570,572,610,78,rgb(21,62,107),1);
        paint.textCentered(875,611,4,"A or +  Launch game",white,1);
        r.flush();
        if(capture) {
            std::vector<uint8_t> px(size_t(w)*h*4);
            r.readPixels(0,0,w,h,px.data());
            writePng("sdmc:/switch/MegamixNX/maker-menu.png",px.data(),w,h);
        }
        SDL_GL_SwapWindow(platform.window);
    };
    int testFrame=0;
    while(appletMainLoop()) { SDL_PumpEvents();
        padUpdate(&pad);
        u64 down=padGetButtonsDown(&pad);
        if(test) {
            ++testFrame;
            if(testFrame==20 && id) down |= HidNpadButton_X;
            if(testFrame==60) down |= HidNpadButton_A;
        }
        if(down & (HidNpadButton_A|HidNpadButton_Plus)) break;
        if(down & HidNpadButton_Left) pos=(pos+7)%8;
        if(down & HidNpadButton_Right) pos=(pos+1)%8;
        if(down & HidNpadButton_Up) digits[pos]='0'+(digits[pos]-'0'+1)%10;
        if(down & HidNpadButton_Down) digits[pos]='0'+(digits[pos]-'0'+9)%10;
        if(down & HidNpadButton_X) {
            draw("Downloading "+digits+" ...",false);
            try { msg=download(game,save,std::stoul(digits)); }
            catch(const std::exception& e){ msg=e.what(); }
            fprintf(stderr,"[maker] %s\n",msg.c_str());
        }
        draw(msg,test && testFrame==45);
    }
}
#endif