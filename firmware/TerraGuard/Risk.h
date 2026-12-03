#pragma once
#include <cmath>
#include "Config.h"
namespace tg {
struct Vec { float x,y,z; };
inline float norm(Vec v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
inline Vec unit(Vec v){float n=norm(v);return n>0?Vec{v.x/n,v.y/n,v.z/n}:Vec{0,0,0};}
inline float angle(Vec a,Vec b){
  Vec c{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
  return std::atan2(norm(c),a.x*b.x+a.y*b.y+a.z*b.z)*57.295779513f;
}
inline bool validRefs(int d,int w){return d>5 && d<4090 && w>5 && w<4090 && std::abs(d-w)>=cfg::MIN_ADC_SPAN;}
inline float moisture(int d,int w,int r){if(!validRefs(d,w))return NAN;float m=100.0f*(d-r)/(d-w);return m<0?0:m>100?100:m;}
enum class State { NORMAL, WARNING, CRITICAL, FAULT };
inline const char* name(State s){switch(s){case State::NORMAL:return "NORMAL";case State::WARNING:return "WARNING";case State::CRITICAL:return "CRITICAL";default:return "FAULT";}}
struct Reading {float moisture,tilt,creep;bool soilOk,imuOk,creepOk,soilEnabled;};
inline State classify(const Reading& r){
  const bool m=r.soilEnabled && r.soilOk && std::isfinite(r.moisture);
  const bool t=r.imuOk && std::isfinite(r.tilt);
  if(t && (r.tilt>=cfg::TILT_CRIT || (m && r.moisture>=cfg::MOIST_HIGH && r.tilt>=cfg::TILT_WARN)))return State::CRITICAL;
  if(!t || (r.soilEnabled && !m))return State::FAULT;
  if((m && r.moisture>=cfg::MOIST_WARN) || r.tilt>=cfg::TILT_WARN || (r.creepOk && std::isfinite(r.creep) && r.creep>=cfg::CREEP_WARN))return State::WARNING;
  return State::NORMAL;
}
struct Decision {
  State state=State::FAULT, candidate=State::FAULT;unsigned count=0;
  State update(State next){
    if(next==state){candidate=next;count=0;return state;}
    // Critical is immediate, and faults cannot silently clear a critical alarm.
    if(next==State::CRITICAL || (next==State::FAULT && state!=State::CRITICAL)){state=next;candidate=next;count=0;return state;}
    if(state==State::CRITICAL && next==State::FAULT){candidate=state;count=0;return state;}
    if(candidate!=next){candidate=next;count=1;}else ++count;
    const unsigned needed=(next==State::WARNING && state==State::NORMAL)?cfg::WARN_SAMPLES:cfg::RECOVERY_SAMPLES;
    if(count>=needed){state=next;count=0;}return state;
  }
};
}
