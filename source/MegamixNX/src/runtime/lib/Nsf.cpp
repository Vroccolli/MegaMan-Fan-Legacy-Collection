#ifdef __SWITCH__
#include "runtime/Nsf.h"
#include "runtime/Audio.h"
#include "runtime/Builtins.h"
#include "game-music-emu/gme/gme.h"
#include <algorithm>
#include <mutex>
#include <cstring>

namespace gm::nsf {
// Maker has one GameMusicEmu context and one PCM queue. Pull directly from
// the decoder on the audio thread so long game steps never starve that queue.
static std::mutex mutex;
static Music_Emu* song = nullptr;
static bool started=false, active=false, suspended=false;
static double volume=1, target=1;
static int fade=0, peak=0;
static unsigned rendered=0;
#define LOCK_NSF std::lock_guard<std::mutex> guard(mutex)
void reset() {
    LOCK_NSF;
    if(song) gme_delete(song);
    song=nullptr;
    started=active=suspended=false;
    volume=target=1;
    fade=rendered=peak=0;
}
void gain(double v,double ms) {
    LOCK_NSF;
    target=std::clamp(v,0.,4.);
    fade=int(std::clamp(ms,0.,600000.)*Audio::kRate/1000.);
    if(!fade) volume=target;
}
double gain() { LOCK_NSF; return volume; }
void pause(bool v) { LOCK_NSF; suspended=v; }
void stop() { LOCK_NSF; active=suspended=false; }
bool playing() { LOCK_NSF; return active; }
bool paused() { LOCK_NSF; return active && suspended; }
bool play() { LOCK_NSF; suspended=false; return active=started; }
void mix(float* out,int frames,double master) {
    LOCK_NSF;
    if(!active || suspended || !song) return;
    short pcm[1024];
    while(frames>0) {
        int n=std::min(frames,512);
        if(gme_play(song,n*2,pcm)) { active=started=false; return; }
        for(int i=0;i<n;++i) {
            if(fade>0) { volume+=(target-volume)/fade; --fade; }
            float scale=float(master*volume/32768.);
            for(int c=0;c<2;++c) {
                float sample=pcm[2*i+c]*scale;
                *out++ += sample;
                peak=std::max(peak,int(std::abs(sample)*32768));
            }
        }
        rendered+=n;
        frames-=n;
    }
}
GMFN(GameMusicEmu_LoadBuffer) {
    reset();
    auto size=I(0);
    if(size<128) return boolV(false);
    auto data=resolveBuffer(ARG(1),size);
    if(!data || memcmp(data,"NESM\x1a",5)) return boolV(false);
    LOCK_NSF;
    auto err=gme_open_data(data,size,&song,Audio::kRate);
    if(rt.debugTrace) rt.log("[nsf] %d bytes %s",size,err?err:"loaded");
    if(err) return boolV(false);
    gme_set_autoload_playback_limit(song,0);
    gme_ignore_silence(song,1);
    return boolV(true);
}
GMFN(GameMusicEmu_StartTrack) {
    LOCK_NSF;
    int track=I(0);
    // Maker passes the stage variant even for a single-song StageStart.nsf.
    if(song && track>0 && gme_track_count(song)==1) track=0;
    active=suspended=false;
    started=song && track>=0 && track<gme_track_count(song) && !gme_start_track(song,track);
    if(rt.debugTrace) rt.log("[nsf] track %d started %d",track,int(started));
    return boolV(started);
}
GMFN(GameMusicEmu_Read) { LOCK_NSF; return boolV(started); }
GMFN(GameMusicEmu_Free) { reset(); return Value(); }
GMFN(GameMusicEmu_NumTracks) { LOCK_NSF; return Value(double(song?gme_track_count(song):0)); }
GMFN(GameMusicEmu_NumVoices) { LOCK_NSF; return Value(double(song?gme_voice_count(song):0)); }
GMFN(GameMusicEmu_SetTempo) { LOCK_NSF; if(song) gme_set_tempo(song,std::clamp(D(0),0.1,4.0)); return Value(); }
GMFN(GameMusicEmu_GetPosition) { LOCK_NSF; return Value(double(started?gme_tell(song):0)); }
GMFN(GameMusicEmu_SetPosition) { LOCK_NSF; if(started) gme_seek(song,std::max(0,I(0))); return Value(); }
GMFN(GameMusicEmu_MuteVoice) { LOCK_NSF; if(song && I(0)>=0 && I(0)<gme_voice_count(song)) gme_mute_voice(song,I(0),B(1)); return Value(); }
GMFN(GameMusicEmu_MuteVoices) { LOCK_NSF; if(song) gme_mute_voices(song,I(0)); return Value(); }
GMFN(audio_create_play_queue) { return Value(double(queue)); }
GMFN(audio_queue_sound) { return boolV(I(0)==queue); }
GMFN(audio_free_play_queue) { if(I(0)==queue) reset(); return Value(); }
void install(Runner& rt) {
    if(rt.dw.gen.name!="MegaMaker") return;
    GMREG(GameMusicEmu_LoadBuffer); GMREG(GameMusicEmu_StartTrack); GMREG(GameMusicEmu_Read);
    GMREG(GameMusicEmu_Free); GMREG(GameMusicEmu_NumTracks); GMREG(GameMusicEmu_NumVoices);
    GMREG(GameMusicEmu_SetTempo); GMREG(GameMusicEmu_GetPosition); GMREG(GameMusicEmu_SetPosition);
    GMREG(GameMusicEmu_MuteVoice); GMREG(GameMusicEmu_MuteVoices);
    GMREG(audio_create_play_queue); GMREG(audio_queue_sound); GMREG(audio_free_play_queue);
}
void report(Runner& rt) {
    LOCK_NSF;
    if(rendered) rt.log("[nsf] %u frames peak %d volume %.2f",rendered,peak,volume);
    rendered=peak=0;
}
}
#endif
