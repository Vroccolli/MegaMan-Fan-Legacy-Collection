#pragma once
namespace gm {
class Runner;
class Value;
namespace nsf {
constexpr int queue = 0x3f000001;
#ifdef __SWITCH__
const void* resolveBuffer(const Value&,int);
void report(Runner&);
void install(Runner&);
void reset();
void mix(float*, int, double);
void gain(double, double);
double gain();
void pause(bool);
void stop();
bool playing();
bool paused();
bool play();
#else
inline void reset() {}
inline void mix(float*, int, double) {}
inline void gain(double,double) {}
inline double gain() {return 1;}
inline void pause(bool) {}
inline void stop() {}
inline bool playing() {return false;}
inline bool paused() {return false;}
inline bool play() {return false;}
#endif
}
}
