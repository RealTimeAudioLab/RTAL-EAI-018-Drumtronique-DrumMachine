// Host integration harness: includes the actual MIDI section extracted from the sketch.
#include <cassert>
#include <cstdio>
#include <deque>
#include <vector>
#include <array>
#include "DT_MidiConfig.h"
#include "DT_MidiTransport.h"
uint32_t mockMicros=0;
static uint64_t nowUs=0;
static uint64_t esp_timer_get_time(){return nowUs;}
static bool transportRun=false,transportExt=false;
static void dtSeqTransportView(bool &r,bool &e,uint16_t &b){r=transportRun;e=transportExt;b=120;}
struct DinMock {std::deque<uint8_t> rx;std::vector<uint8_t> tx;bool available(){return !rx.empty();}uint8_t read(){auto b=rx.front();rx.pop_front();return b;}void write(uint8_t b){tx.push_back(b);}} Serial1;
struct midiEventPacket_t {uint8_t header,byte1,byte2,byte3;};
struct UsbMock {std::deque<midiEventPacket_t> rx;std::vector<midiEventPacket_t> tx;bool reject=false;bool readPacket(midiEventPacket_t*p){if(rx.empty())return false;*p=rx.front();rx.pop_front();return true;}bool writePacket(midiEventPacket_t*p){if(reject)return false;tx.push_back(*p);return true;}} usbMidi;
static bool USB=true,usbMidiReady=true;
static uint32_t usbTxDrops=0,rtDrops=0;
#define DT_USB_MIDI 1
struct RTClockEvent{uint32_t us;uint8_t byte;};
static std::vector<RTClockEvent> realtime;
static unsigned rtQueue=0;
static bool xQueueSend(unsigned,RTClockEvent *e,int){realtime.push_back(*e);return true;}
#define pdTRUE true
static unsigned displayTicks=0;
static void dtSeqClockDisplayTick(uint32_t){++displayTicks;}
static uint8_t selected=0,master=127,lastParam=255,lastValue=0,lastCh=255,loadKit=255,loadPattern=255,loadSong=255;
static unsigned noteCount=0,recordCount=0,panicCount=0,muteCount=0;
static uint8_t dtSelected(){return selected;}
static void dtSelect(uint8_t ch){selected=ch;}
static uint8_t channelFromCC14(uint8_t v){return (uint16_t(v)*10u)/128u;}
static void dtSeqRecord(uint8_t,uint8_t){++recordCount;}
static const uint8_t NOTES[10]={53,54,55,56,57,58,59,60,61,62};
enum{EV_NOTE=1,EV_MASTER=4};
static bool sendEvent(uint8_t type,uint8_t a,uint8_t b=0){if(type==EV_NOTE){++noteCount;lastCh=a;lastValue=b;}if(type==EV_MASTER)master=a;return true;}
static void dtChangeParam(uint8_t ch,uint8_t p,uint8_t b){lastCh=ch;lastParam=p;lastValue=b;}
static void dtKitRequestLoad(uint8_t a){loadKit=a;}
static void dtSeqRequest(uint8_t,uint8_t a){loadPattern=a;}
static void dtSongRequest(bool,uint8_t a){loadSong=a;}
static void dtPanic(bool){++panicCount;}
static void dtSeqPerformanceVar(uint8_t){}
static void dtSeqStartInternal(){transportRun=true;}
static void dtSeqStop(){transportRun=false;}
static void dtSeqMute(uint8_t){++muteCount;}
static void dtSeqSolo(uint8_t){}
static void dtSeqRollToggle(uint8_t){}
static void dtSeqRollRate(){}
static void dtSeqRec(){}
#include "midi_sketch_section.inc"
static void usb(uint8_t h,uint8_t s,uint8_t a=0,uint8_t b=0){usbMidi.rx.push_back({h,s,a,b});}
static void din(std::initializer_list<uint8_t> bytes){for(auto b:bytes)Serial1.rx.push_back(b);}
int main(){
 dtMidiBegin();
 // Partial DIN running status must survive USB CC and realtime traffic.
 din({0x90,53});usb(0x0b,0xb0,14,127);pollMidi();assert(selected==9&&noteCount==0);
 din({100,54,111});usb(9,0x90,62,120);pollMidi();assert(noteCount==3&&recordCount==3&&lastCh==9);
 usb(8,0x80,62,0);usb(9,0x90,62,0);usb(9,0x90,128,100);usb(0x19,0x90,62,100);usb(4,0xf0,0,0);pollMidi();assert(noteCount==3);
 for(unsigned v=0;v<128;++v){usb(11,0xb0,14,v);pollMidi();assert(selected==v*10/128);}
 usb(11,0xb0,22,103);pollMidi();assert(lastParam==15&&lastValue==127&&lastCh==9);
 dtMidiLearn(0);usb(11,0xb0,10,90);pollMidi();usb(11,0xb0,10,55);pollMidi();assert(lastParam==0&&lastValue==55);
 dtMidiChange(0,1);usb(11,0xb1,14,0);pollMidi();assert(selected==9);usb(11,0xb0,14,0);pollMidi();assert(selected==0);
 usb(11,0xb0,7,42);usb(12,0xc0,3,255);pollMidi();assert(master==42&&loadKit==3);
 usb(11,0xb0,32,1);usb(12,0xc0,9);usb(11,0xb0,32,2);usb(12,0xc0,4);pollMidi();assert(loadPattern==9&&loadSong==4);
 usb(11,0xb0,120,0);usb(11,0xb0,123,0);pollMidi();assert(panicCount==2);
 dtMidiChange(2);usb(11,0xb0,81,127);usb(11,0xb0,81,127);usb(11,0xb0,81,0);usb(11,0xb0,81,127);pollMidi();assert(muteCount==2);
 DTMidiView view{};dtMidiView(view);assert(view.rxSource==2);
 puts("PASS: actual sketch DIN + USB common routing, partial DIN status, 128 CC14 values, note/velocity, channel filter, learn, CC scaling, master, bank/PC, panic, performance, invalid packets and monitor");
 transportExt=true;nowUs=100;din({0xfa,0xf8});usb(15,0xf8);usb(15,0xfc);pollMidi();assert(realtime.size()==2&&displayTicks==1);
 nowUs+=20000;din({0xf8});usb(15,0xf8);pollMidi();assert(realtime.size()==3&&displayTicks==2);
 nowUs+=600000;usb(15,0xfa);usb(15,0xf8);pollMidi();assert(realtime.size()==5&&displayTicks==3);dtMidiView(view);assert(view.clockSource==2);
 nowUs+=20000;usb(15,0xfb);usb(15,0xfc);pollMidi();assert(realtime.size()==7&&realtime.back().byte==0xfc);
 dtMidiChange(1);midiClockOut();assert(Serial1.tx.empty()&&usbMidi.tx.empty());
 transportExt=false;pollMidi();transportRun=true;midiClockOut();assert(Serial1.tx.size()==2&&Serial1.tx[0]==0xfa&&Serial1.tx[1]==0xf8&&usbMidi.tx.size()==2&&usbMidi.tx[0].header==15&&usbMidi.tx[0].byte1==0xfa);
 nowUs+=21000;midiClockOut();assert(usbMidi.tx.back().byte1==0xf8);transportRun=false;midiClockOut();assert(Serial1.tx.back()==0xfc&&usbMidi.tx.back().byte1==0xfc);
 USB=false;nowUs+=21000;auto before=usbMidi.tx.size();midiClockOut();assert(usbMidi.tx.size()==before&&Serial1.tx.back()==0xf8);USB=true;usbMidi.reject=true;nowUs+=21000;midiClockOut();assert(usbTxDrops==1);
 puts("PASS: duplicate external clocks blocked, source timeout/takeover, start/continue/stop, EXT no echo, INT clock/transport both ports, disconnected USB and nonblocking TX failure");
 DTClockSource wrap;assert(wrap.accept(1,0xffff0000));assert(!wrap.accept(2,0x100));assert(wrap.accept(2,0x90000));
 for(unsigned i=0;i<40;++i)usb(11,0xb0,14,i);pollMidi();assert(usbMidi.rx.size()==8);pollMidi();assert(usbMidi.rx.empty());
 puts("PASS: 32-bit timer wrap and USB polling budget");
}
