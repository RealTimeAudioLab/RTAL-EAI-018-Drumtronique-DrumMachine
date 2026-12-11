#include "DT_MidiConfig.h"
#include <Preferences.h>
#include <cassert>
#include <cstdio>
uint32_t mockMicros=0;
int main(){dtMidiBegin();dtMidiChange(0,1);dtMidiChange(1);dtMidiChange(4);dtMidiLearn(0);assert(dtMidiCapture(10));mockMicros=1000001;dtMidiService();dtMidiChange(0,1);dtMidiBegin();DTMidiView v{};dtMidiView(v);assert(v.config.channel==1&&v.config.clockOut&&v.config.recall&&v.config.cc[0]==10);DTRecallState r{};r.kit=2;r.pattern=17;r.song=9;r.mode=1;r.external=1;r.master=90;dtMidiRecallService(r);DTRecallState z{};assert(!dtMidiReadRecall(z));mockMicros+=5000000;dtMidiRecallService(r);assert(dtMidiReadRecall(z)&&!memcmp(&r,&z,sizeof(r)));Preferences p;p.begin("dt-midi",false);r.master=255;p.putBytes("last",&r,sizeof(r));p.end();assert(!dtMidiReadRecall(z));puts("PASS: mocked Preferences persistence of channel/map/clock/recall, 5s stable snapshot, malformed recall rejection");}
