// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#include "DT_MidiConfig.h"
#include <Arduino.h>
#include <stdio.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <Preferences.h>
#endif
namespace {portMUX_TYPE midiMux=portMUX_INITIALIZER_UNLOCKED;struct Guard{Guard(){portENTER_CRITICAL(&midiMux);}~Guard(){portEXIT_CRITICAL(&midiMux);}};DTMidiView state;uint32_t revision=0,saved=0;void changed(){++revision;snprintf(state.notice,sizeof(state.notice),"Settings pending - STOP to save");}}
void dtMidiBegin(){
#if defined(ARDUINO_ARCH_ESP32)
 Preferences p;DTMidiConfig c;if(p.begin("dt-midi",true)){if(p.getBytesLength("cfg")==sizeof(c)&&p.getBytes("cfg",&c,sizeof(c))==sizeof(c)&&dtMidiMapValid(c))state.config=c;p.end();}
#endif
}
void dtMidiService(){DTMidiConfig c;uint32_t r;{Guard g;if(revision==saved)return;c=state.config;r=revision;}static uint32_t last=0;uint32_t now=micros();if(now-last<1000000u)return;last=now;bool ok=true;
#if defined(ARDUINO_ARCH_ESP32)
 Preferences p;ok=p.begin("dt-midi",false);if(ok){ok=p.putBytes("cfg",&c,sizeof(c))==sizeof(c);p.end();}
#endif
 {Guard g;if(ok)saved=r;if(revision==r)snprintf(state.notice,sizeof(state.notice),ok?"Settings saved":"NVS write failed - retry");}}
void dtMidiView(DTMidiView &v){Guard g;v=state;}
void dtMidiChange(int op,int d){Guard g;auto &c=state.config;switch(op){case 0:c.channel=(c.channel+17+d)%17;break;case 1:c.clockOut^=1;break;case 2:c.perf^=1;break;case 4:c.recall^=1;break;case 3:{DTMidiConfig def;memcpy(c.cc,def.cc,24);state.learn=-1;break;}default:return;}changed();}
void dtMidiLearn(int p){Guard g;state.learn=p>=0&&p<24?p:-1;snprintf(state.notice,sizeof(state.notice),state.learn>=0?"Move a free MIDI CC":"Learn cancelled");}
bool dtMidiCapture(uint8_t cc){Guard g;if(state.learn<0)return false;if(!dtMidiAssign(state.config,state.learn,cc)){snprintf(state.notice,sizeof(state.notice),"CC %u reserved / already assigned",cc);return true;}state.learn=-1;changed();return true;}
void dtMidiMonitor(uint8_t s,uint8_t a,uint8_t b,uint8_t source){Guard g;if(s==0xf8){++state.clocks;state.clockSource=source;return;}state.rxSource=source;state.status=s;state.data1=a;state.data2=b;++state.messages;}
void dtMidiBank(uint8_t b){if(b>2)return;Guard g;state.bank=b;}

bool dtMidiReadRecall(DTRecallState &r){DTMidiView v{};dtMidiView(v);if(!v.config.recall)return false;
#if defined(ARDUINO_ARCH_ESP32)
 Preferences p;if(!p.begin("dt-midi",true))return false;bool ok=p.getBytesLength("last")==sizeof(r)&&p.getBytes("last",&r,sizeof(r))==sizeof(r)&&dtRecallValid(r);p.end();return ok;
#else
 return false;
#endif
}
void dtMidiRecallService(const DTRecallState &r){DTMidiView v{};dtMidiView(v);if(!v.config.recall)return;static DTRecallState pending{},clean{};static bool initialized=false,written=false;static uint32_t changedAt=0;uint32_t now=micros();if(!initialized||memcmp(&pending,&r,sizeof(r))){initialized=true;pending=r;changedAt=now;return;}if((written&&!memcmp(&clean,&r,sizeof(r)))||now-changedAt<5000000u)return;bool ok=true;
#if defined(ARDUINO_ARCH_ESP32)
 Preferences p;ok=p.begin("dt-midi",false);if(ok){ok=p.putBytes("last",&r,sizeof(r))==sizeof(r);p.end();}
#endif
 if(ok){clean=r;written=true;}else changedAt=now;
}
