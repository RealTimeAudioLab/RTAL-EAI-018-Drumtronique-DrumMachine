// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include <stdint.h>
#include <string.h>
// Global map: one CC per parameter, applied to selected drum (CC14).
struct DTMidiConfig {
 uint8_t version=1,channel=0,clockOut=0,perf=0,recall=0;
 uint8_t cc[24]={106,109,110,111,112,115,118,119,75,76,86,89,90,77,78,22,23,30,28,52,29,102,103,105};
};
inline bool dtMidiReserved(unsigned c){return c==0||c==7||c==14||c==32||(c>=80&&c<=85)||c==87||c>=120;}
inline bool dtMidiMapValid(const DTMidiConfig &s){if(s.version!=1||s.channel>16||s.clockOut>1||s.perf>1||s.recall>1)return false;for(unsigned i=0;i<24;i++){if(dtMidiReserved(s.cc[i])||s.cc[i]>127)return false;for(unsigned j=0;j<i;j++)if(s.cc[i]==s.cc[j])return false;}return true;}
inline int dtMidiFind(const DTMidiConfig &s,uint8_t cc){for(int i=0;i<24;i++)if(s.cc[i]==cc)return i;return -1;}
inline bool dtMidiAssign(DTMidiConfig &s,unsigned p,uint8_t cc){if(p>=24||cc>127||dtMidiReserved(cc))return false;int old=dtMidiFind(s,cc);if(old>=0&&old!=(int)p)return false;s.cc[p]=cc;return true;}
inline uint8_t dtMidiRaw(unsigned param,uint8_t cc,uint8_t val){if(param!=15||cc!=22)return val;if(val<=4)return 0;if(val>=103)return 127;return ((val-4)*127u+49u)/99u;}
struct DTMidiView {DTMidiConfig config; int8_t learn=-1;uint8_t bank=0,status=0,data1=0,data2=0;uint32_t messages=0,clocks=0;uint8_t rxSource=0,clockSource=0;char notice[48]{};};
void dtMidiBegin();void dtMidiService();void dtMidiView(DTMidiView &v);void dtMidiChange(int op,int d=0);void dtMidiLearn(int p);bool dtMidiCapture(uint8_t cc);void dtMidiMonitor(uint8_t status,uint8_t a,uint8_t b,uint8_t source=1);void dtMidiBank(uint8_t b);

struct DTRecallState {uint8_t version=1,kit=255,pattern=0,song=255,mode=0,external=0,master=127;};
inline bool dtRecallValid(const DTRecallState &r){return r.version==1&&(r.kit<=127||r.kit==255)&&r.pattern<=127&&(r.song<=127||r.song==255)&&r.mode<=1&&r.external<=1&&r.master<=127;}
bool dtMidiReadRecall(DTRecallState &r);void dtMidiRecallService(const DTRecallState &r);
// 24 PPQN wall-clock sender. Q16 microseconds, no late catch-up bursts.
struct DTClockOut {bool active=false,wasRunning=false;uint64_t nextQ=0;
 unsigned poll(uint64_t nowUs,bool enabled,bool running,unsigned bpm,uint8_t out[2]){unsigned n=0;uint64_t nowQ=nowUs<<16;if(!enabled){if(active&&wasRunning)out[n++]=0xfc;active=wasRunning=false;return n;}if(bpm<40||bpm>300)return 0;uint64_t period=(60000000ULL<<16)/(24u*bpm);if(!active){active=true;nextQ=nowQ;}if(running!=wasRunning){out[n++]=running?0xfa:0xfc;if(running)nextQ=nowQ;wasRunning=running;}if(nowQ>=nextQ){out[n++]=0xf8;nextQ+=period;if(nextQ<=nowQ)nextQ=nowQ+period;}return n;}
};
