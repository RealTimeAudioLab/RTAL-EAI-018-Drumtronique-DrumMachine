// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
/* RTAL DRUMTRONIQUE V1.0.2 FINAL - Arduino ESP32 core 3.x
 * Original DSP: fc79/drumtonic, GPL-3.0-only; see LICENSE.
 * Target: JC4827W543 ESP32-S3, PCM5102A, DIN + native USB MIDI Device.
 * ESP32-S3 port and extensions: RealTimeAudioLab (https://github.com/RealTimeAudioLab).
 * Original drum synthesis by Federico Ciapi (fc79): https://github.com/fc79.
 * V1.0.2 FINAL (2026-12-02).
 */
#include <Arduino.h>
#include <driver/i2s_std.h>
#include <esp_timer.h>
#include <string.h>
#include <freertos/queue.h>
#include "AudioEvent.h"
#include "Board.h"
#include "DT_UI.h"
#include "DT_KitStore.h"
#include "DT_Seq.h"
#include "DT_MidiConfig.h"
#include "DT_MidiTransport.h"
#if defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE == 0
#include "USB.h"
#include "USBMIDI.h"
#define DT_USB_MIDI 1
// Global construction registers the MIDI interface before Arduino starts USB.
static USBMIDI usbMidi("RTAL DRUMTRONIQUE");
static bool usbMidiReady=false;
#else
#define DT_USB_MIDI 0
#endif
static uint32_t usbTxDrops=0;
#include "DT_PerfStats.h"
#include <lvgl.h>
#define DRUM_NCH 10u
static void seqBlockHook();
#define DRUM_BLOCK_HOOK() seqBlockHook()
#include "drum.c"             // Original DSP compiled once in this translation unit
#include "kits.c"             // Aligned ten-channel internal factory kits

static constexpr int PIN_BCLK=16, PIN_WS=15, PIN_DOUT=7;
static constexpr int PIN_MIDI_RX=17, PIN_MIDI_TX=18;
static constexpr uint32_t SAMPLE_RATE=44100, FRAMES=256;
static i2s_chan_handle_t tx_chan=nullptr;
static int32_t mixbuf[FRAMES*2];
static int32_t i2sbuf[FRAMES*2];
static uint32_t audio_blocks=0, xruns=0, max_dsp_us=0, max_total_us=0;
static uint32_t prewriteMax=0,deadlineMisses=0;
static volatile uint8_t kit_index=0;
static uint8_t edit_ch=0;
// Scale incoming CC14 to ten drum channels.
static uint8_t channelFromCC14(uint8_t v){return (uint16_t(v)*10u)/128u;}
static uint8_t master_level=127, recallMaster=127;
static uint32_t audioEditRevision=0, audioCleanRevision=0;
static uint32_t snapshotEditRevision=0;
bool dtKitAudioDirty(){return __atomic_load_n(&audioEditRevision,__ATOMIC_RELAXED)!=__atomic_load_n(&audioCleanRevision,__ATOMIC_RELAXED);}
void dtKitAudioMarkSaved(){__atomic_store_n(&audioCleanRevision,snapshotEditRevision,__ATOMIC_RELAXED);}
static void markAudioEdit(){__atomic_add_fetch(&audioEditRevision,1,__ATOMIC_RELAXED);}

static portMUX_TYPE uiMux=portMUX_INITIALIZER_UNLOCKED;
static uint8_t uiValues[10][24]={};
static uint32_t uiRevision=0;
static void uiSetValue(uint8_t ch,uint8_t param,uint8_t value) {
  portENTER_CRITICAL(&uiMux); uiValues[ch][param]=value; __atomic_add_fetch(&uiRevision,1,__ATOMIC_RELAXED); portEXIT_CRITICAL(&uiMux);
}
static drum_patch_t patches[DRUM_NCH];
#include "DT_SeqPatch.h"
#include "DT_Panic.h"
static DTKitPayload transferKit={};
#include "DT_KitTransfer.h"
static DTKitTransfer kitTransfer;
enum { EV_NOTE=1, EV_PATCH=2, EV_KIT=3, EV_MASTER=4, EV_PARAM=5, EV_SNAPSHOT=6, EV_APPLY=7 };
static QueueHandle_t audioQueue=nullptr;
struct RTClockEvent {uint32_t us;uint8_t byte;};
static QueueHandle_t rtQueue=nullptr;
static uint32_t rtDrops=0;
static uint32_t seqBlockStartUs=0,seqBlockOffset=0;
static void seqBlockHook(){
 const uint32_t logicalUs=seqBlockStartUs+(seqBlockOffset*1000000u)/SAMPLE_RATE;seqBlockOffset+=16;
 RTClockEvent ev;for(int i=0;i<8&&xQueuePeek(rtQueue,&ev,0)==pdTRUE&&dtClockDue(logicalUs,ev.us);i++){if(xQueueReceive(rtQueue,&ev,0)!=pdTRUE)break;dtSeqRealtime(ev.byte,ev.us);}
 uint8_t hits[10];DTStepHit locks[10];bool running,kitActive;DTKitPayload songKit;dtSeqAudio(hits,locks,&running,&songKit,&kitActive);for(unsigned ch=0;ch<10;ch++){if(hits[ch]){setHitPatch(ch,locks[ch],kitActive?songKit.params[ch]:nullptr);drum_hit_isr(ch,hits[ch],0);}else if((!running||(!kitActive&&appliedSongBase[ch]))&&appliedLockActive[ch])setBasePatch(ch);}
}
static uint32_t event_drops=0;
static portMUX_TYPE perfStatsMux=portMUX_INITIALIZER_UNLOCKED;
static DTPerfStats perfStats;
static uint32_t dropBase=0,rtDropBase=0,usbDropBase=0,panicRequest=0;
static void atomicMax(uint32_t &dst,uint32_t val){uint32_t old=__atomic_load_n(&dst,__ATOMIC_RELAXED);while(val>old&&!__atomic_compare_exchange_n(&dst,&old,val,false,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){} }
void dtSystemView(DTSystemView &v){
 portENTER_CRITICAL(&perfStatsMux);v.stats=perfStats;v.audioDrops=__atomic_load_n(&event_drops,__ATOMIC_RELAXED)-dropBase;v.rtDrops=__atomic_load_n(&rtDrops,__ATOMIC_RELAXED)-rtDropBase;v.usbDrops=__atomic_load_n(&usbTxDrops,__ATOMIC_RELAXED)-usbDropBase;portEXIT_CRITICAL(&perfStatsMux);
 v.heap=ESP.getFreeHeap();v.psram=ESP.getFreePsram();v.cpuMHz=ESP.getCpuFreqMHz();v.rate=SAMPLE_RATE;v.frames=FRAMES;v.budgetUs=FRAMES*1000000u/SAMPLE_RATE;
}
void dtSystemReset(){portENTER_CRITICAL(&perfStatsMux);perfStats=DTPerfStats{};dropBase=__atomic_load_n(&event_drops,__ATOMIC_RELAXED);rtDropBase=__atomic_load_n(&rtDrops,__ATOMIC_RELAXED);usbDropBase=__atomic_load_n(&usbTxDrops,__ATOMIC_RELAXED);portEXIT_CRITICAL(&perfStatsMux);}
void dtPanic(bool hard){__atomic_fetch_or(&panicRequest,hard?2u:1u,__ATOMIC_RELAXED);}

static bool sendEvent(uint8_t type,uint8_t a,uint8_t b=0,uint8_t value=0, uint32_t token=0) {
  AudioEvent ev={type,a,b,value,token};
  if(!audioQueue || xQueueSend(audioQueue,&ev,0)!=pdTRUE) { __atomic_add_fetch(&event_drops,1,__ATOMIC_RELAXED); return false; }
  return true;
}
void dtSnapshot(uint8_t ch,uint8_t *dst) {
  portENTER_CRITICAL(&uiMux); memcpy(dst,uiValues[ch],24); portEXIT_CRITICAL(&uiMux);
}
uint8_t dtSelected(){return __atomic_load_n(&edit_ch,__ATOMIC_RELAXED);}
uint8_t dtKit(){return kit_index;}
uint32_t dtRevision(){return __atomic_load_n(&uiRevision,__ATOMIC_RELAXED);}
void dtSelect(uint8_t ch){if(ch<10){__atomic_store_n(&edit_ch,ch,__ATOMIC_RELAXED);__atomic_add_fetch(&uiRevision,1,__ATOMIC_RELAXED);}}
void dtTrigger(uint8_t ch){if(ch<10){dtSeqRecord(ch,110);sendEvent(EV_NOTE,ch,110);}}
void dtChangeParam(uint8_t ch,uint8_t p,uint8_t v){if(ch>=10||p>=24)return;if(dtSeqRecordAutomation(ch,p,v))return;if(sendEvent(EV_PARAM,ch,p,v))uiSetValue(ch,p,v);}
void dtChangeKit(uint8_t k){if(k<DRUM_NKITS)sendEvent(EV_KIT,k);}

static const uint8_t NOTES[10]={53,54,55,56,57,58,59,60,61,62};

// Called on AudioTask only after startup; never mutate DSP coefficients from loop().
static void loadKitAudio(uint8_t k) {
  if(k>=DRUM_NKITS) return;
  for(unsigned ch=0;ch<DRUM_NCH;ch++) {
    patches[ch]=DRUM_KITS[k].pat[ch];
    setBasePatch(ch);
  }
  kit_index=k;
  portENTER_CRITICAL(&uiMux);
  for(unsigned ch=0;ch<10;ch++)memcpy(uiValues[ch],patches[ch].p,24);
  __atomic_add_fetch(&uiRevision,1,__ATOMIC_RELAXED);portEXIT_CRITICAL(&uiMux);
}
// Read-only internal kit payload, also used by the Core-0 kit browser/service.
bool dtKitInternalPayload(uint8_t slot, DTKitPayload &out) {
  if(slot>=DRUM_NKITS) return false;
  out=DTKitPayload{};
  memcpy(out.name,DRUM_KITS[slot].name,sizeof(DRUM_KITS[slot].name));
  for(unsigned ch=0;ch<10;ch++) memcpy(out.params[ch],DRUM_KITS[slot].pat[ch].p,24);
  out.master=127; // matches the released K000-K002 files
  return true;
}
static void handleAudioEvent(const AudioEvent &ev) {
  switch(ev.type) {
    case EV_SNAPSHOT:
      if(!kitTransfer.claim(ev.token))break;
      for(uint8_t i=0;i<10;i++) memcpy(transferKit.params[i],patches[i].p,24);
      transferKit.master=master_level;
      snapshotEditRevision=__atomic_load_n(&audioEditRevision,__ATOMIC_RELAXED);
      kitTransfer.finish(ev.token);
      break;
    case EV_APPLY:
      if(!kitTransfer.claim(ev.token))break;
      for(uint8_t i=0;i<10;i++) {memcpy(patches[i].p,transferKit.params[i],24);setBasePatch(i);}
      master_level=transferKit.master;__atomic_store_n(&recallMaster,master_level,__ATOMIC_RELAXED);
      kit_index=255; // user kit (slot reported by storage console)
      portENTER_CRITICAL(&uiMux);
      for(uint8_t i=0;i<10;i++)memcpy(uiValues[i],patches[i].p,24);
      __atomic_add_fetch(&uiRevision,1,__ATOMIC_RELAXED);portEXIT_CRITICAL(&uiMux);
      __atomic_store_n(&audioCleanRevision,__atomic_load_n(&audioEditRevision,__ATOMIC_RELAXED),__ATOMIC_RELAXED);
      kitTransfer.finish(ev.token);
      break;
    case EV_NOTE: if(ev.a<DRUM_NCH && ev.b){if(appliedLockActive[ev.a])setBasePatch(ev.a);drum_trigger(ev.a,ev.b,0); } break;
    case EV_KIT: loadKitAudio(ev.a); break;
    case EV_PATCH:
      if(ev.a<DRUM_NCH && ev.b<DRUM_NP) setBasePatch(ev.a);
      break;
    case EV_MASTER: if(master_level!=ev.a){master_level=ev.a;__atomic_store_n(&recallMaster,master_level,__ATOMIC_RELAXED);markAudioEdit();} break;
    case EV_PARAM:
      if(ev.a<DRUM_NCH && ev.b<DRUM_NP) {
        if(patches[ev.a].p[ev.b]!=ev.value)markAudioEdit();
        patches[ev.a].p[ev.b]=ev.value;
        setBasePatch(ev.a);
      }
      break;
  }
}
static void setupI2S() {
  i2s_chan_config_t chcfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
  chcfg.dma_desc_num=6; chcfg.dma_frame_num=FRAMES;
  ESP_ERROR_CHECK(i2s_new_channel(&chcfg,&tx_chan,nullptr));
  i2s_std_config_t cfg={};
  cfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE);
  cfg.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO);
  cfg.gpio_cfg.mclk=I2S_GPIO_UNUSED;
  cfg.gpio_cfg.bclk=(gpio_num_t)PIN_BCLK;
  cfg.gpio_cfg.ws=(gpio_num_t)PIN_WS;
  cfg.gpio_cfg.dout=(gpio_num_t)PIN_DOUT;
  cfg.gpio_cfg.din=I2S_GPIO_UNUSED;
  cfg.gpio_cfg.invert_flags.mclk_inv=false;
  cfg.gpio_cfg.invert_flags.bclk_inv=false;
  cfg.gpio_cfg.invert_flags.ws_inv=false;
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_chan,&cfg));
  ESP_ERROR_CHECK(i2s_channel_enable(tx_chan));
}
static void audioTask(void*) {
  for(;;) {
    const int64_t blockWorkStart=esp_timer_get_time();
    // Apply pending commands between blocks, before the render.
    AudioEvent ev;
    uint32_t panic=__atomic_exchange_n(&panicRequest,0,__ATOMIC_RELAXED);
    unsigned handled=0;
    while(handled<(panic?128u:64u) && xQueueReceive(audioQueue,&ev,0)==pdTRUE) {if(!panic||ev.type!=EV_NOTE)handleAudioEvent(ev);handled++;}
    const uint32_t latePanic=__atomic_exchange_n(&panicRequest,0,__ATOMIC_RELAXED);
    if(latePanic&&!panic){ // also discard notes queued before a panic arriving during command processing
      while(handled<128u&&xQueueReceive(audioQueue,&ev,0)==pdTRUE){if(ev.type!=EV_NOTE)handleAudioEvent(ev);++handled;}
    }
    panic|=latePanic;
    if(panic){xQueueReset(rtQueue);dtSeqStop();dtSilenceDrums((panic&2u)!=0);}
    memset(mixbuf,0,sizeof(mixbuf));
    int64_t start=esp_timer_get_time();
    seqBlockStartUs=(uint32_t)start;seqBlockOffset=0;
    drum_render(mixbuf,FRAMES);
    uint32_t dsp=(uint32_t)(esp_timer_get_time()-start);
    atomicMax(max_dsp_us,dsp);
    // Q15 -> signed 32-bit I2S, left justified. Stereo ordering L,R.
    for(unsigned i=0;i<FRAMES*2;i++) i2sbuf[i]=(int32_t)(((int64_t)mixbuf[i]*master_level*65536)/127);
    uint32_t work=(uint32_t)(esp_timer_get_time()-blockWorkStart);
    atomicMax(prewriteMax,work);
    if(work>=(FRAMES*1000000u)/SAMPLE_RATE)__atomic_add_fetch(&deadlineMisses,1,__ATOMIC_RELAXED);
    size_t written=0;
    esp_err_t err=i2s_channel_write(tx_chan,i2sbuf,sizeof(i2sbuf),&written,portMAX_DELAY);
    const bool xrun=err!=ESP_OK || written!=sizeof(i2sbuf);
    if(xrun)__atomic_add_fetch(&xruns,1,__ATOMIC_RELAXED);
    uint32_t total=(uint32_t)(esp_timer_get_time()-start);
    atomicMax(max_total_us,total);
    __atomic_add_fetch(&audio_blocks,1,__ATOMIC_RELAXED);
    portENTER_CRITICAL(&perfStatsMux);perfStats.record(dsp,work,total,xrun,FRAMES*1000000u/SAMPLE_RATE);portEXIT_CRITICAL(&perfStatsMux);
  }
}
static void midiNote(uint8_t note,uint8_t vel) {
  if(!vel) return;
  for(uint8_t i=0;i<10;i++) if(note==NOTES[i]) { dtSeqRecord(i,vel);sendEvent(EV_NOTE,i,vel); return; }
}
// Dedicated MIDI task; no UART calls in AudioTask. No clock echo in EXT.
static void midiClockOut(){
 static DTClockOut clock;DTMidiView m{};dtMidiView(m);bool run,ext;uint16_t bpm;dtSeqTransportView(run,ext,bpm);
 uint8_t bytes[2];unsigned n=clock.poll(esp_timer_get_time(),m.config.clockOut&&!ext,run,bpm,bytes);
 for(unsigned i=0;i<n;i++){
   Serial1.write(bytes[i]);
#if DT_USB_MIDI
   if(usbMidiReady && USB){midiEventPacket_t p={0x0f,bytes[i],0,0};if(!usbMidi.writePacket(&p))__atomic_add_fetch(&usbTxDrops,1,__ATOMIC_RELAXED);}
#endif
 }
}
static void midiPerformance(uint8_t cc,uint8_t value){
 static uint8_t high[8]{};if(cc==80){if(value<4)dtSeqPerformanceVar(value);return;}
 if(cc==85){if(value>=64)dtSeqStartInternal();else dtSeqStop();return;}
 if(cc<81||cc>87||cc==86)return;unsigned i=cc-80;bool edge=value>=64&&!high[i];high[i]=value>=64;if(!edge)return;
 uint8_t ch=dtSelected();switch(cc){case 81:dtSeqMute(ch);break;case 82:dtSeqSolo(ch);break;case 83:dtSeqRollToggle(ch);break;case 84:dtSeqRollRate();break;case 87:dtSeqRec();break;}
}
static DTClockSource clockSource;
// Identical channel filter, mapping, learn and audio event routing for both ports.
static void dispatchMidi(uint8_t source,uint8_t status,uint8_t a,uint8_t b){
  if(status>=0xf8){
    const uint32_t now=(uint32_t)esp_timer_get_time();
    if(!clockSource.accept(source,now))return;
    dtMidiMonitor(status,0,0,source);
    RTClockEvent ev{now,status};if(status==0xf8)dtSeqClockDisplayTick(now);
    if(xQueueSend(rtQueue,&ev,0)!=pdTRUE)__atomic_add_fetch(&rtDrops,1,__ATOMIC_RELAXED);
    return;
  }
  const uint8_t hi=status&0xf0;
  DTMidiView m{};dtMidiView(m);dtMidiMonitor(status,a,b,source);
  if(m.config.channel&&m.config.channel!=(status&15)+1)return;
  if(hi==0x90)midiNote(a,b); // Note Off / velocity zero: one-shot tails unchanged.
  if(hi==0xc0){if(m.bank==0)dtKitRequestLoad(a);else if(m.bank==1)dtSeqRequest(1,a);else dtSongRequest(false,a);}
  if(hi==0xb0){const uint8_t cc=a,value=b;
    if(cc==120||cc==123)dtPanic(cc==120);
    else if(cc==14)dtSelect(channelFromCC14(value));
    else if(cc==7)sendEvent(EV_MASTER,value);
    else if(cc==32)dtMidiBank(value);
    else if(m.config.perf&&((cc>=80&&cc<=85)||cc==87))midiPerformance(cc,value);
    else if(!dtMidiReserved(cc)&&!dtMidiCapture(cc)){int param=dtMidiFind(m.config,cc);if(param>=0)dtChangeParam(dtSelected(),param,dtMidiRaw(param,cc,value));}
  }
}
static void pollMidi(){
  static DTDinParser din;
  static bool previousExt=false;
  bool run,ext;uint16_t bpm;dtSeqTransportView(run,ext,bpm);
  if(ext!=previousExt){clockSource.reset();previousExt=ext;}
  for(unsigned n=0;n<32&&Serial1.available();++n)
    din.feed((uint8_t)Serial1.read(),[](uint8_t s,uint8_t a,uint8_t b){dispatchMidi(1,s,a,b);});
#if DT_USB_MIDI
  midiEventPacket_t p{};
  if(usbMidiReady && USB)for(unsigned n=0;n<32&&usbMidi.readPacket(&p);++n)
    dtUsbDecode(p.header,p.byte1,p.byte2,p.byte3,[](uint8_t s,uint8_t a,uint8_t b){dispatchMidi(2,s,a,b);});
#endif
}
static void controlService();
void setup() {
  Serial.begin(115200);
#if DT_USB_MIDI
  usbMidi.begin();
  // CDC-on-boot may have already started USB; begin() is idempotent.
  usbMidiReady=USB.begin();
  Serial.println(usbMidiReady?"USB MIDI Device initialized: RTAL DRUMTRONIQUE":"USB MIDI init failed; DIN remains available");
#else
  Serial.println("USB MIDI Device disabled: select USB-OTG (TinyUSB) in Tools");
#endif
  Serial1.begin(31250,SERIAL_8N1,PIN_MIDI_RX,PIN_MIDI_TX);
  audioQueue=xQueueCreate(128,sizeof(AudioEvent));
  rtQueue=xQueueCreate(128,sizeof(RTClockEvent));
  if(!audioQueue||!rtQueue) { Serial.println("ERROR: audio queue allocation failed"); abort(); }
  Serial.println("DT BOOT: board init"); Serial.flush();
  if(!Board::begin()) { Serial.println("DISPLAY INIT FAILED"); abort(); }
  Serial.println("DT BOOT: board ready"); Serial.flush();
  dtUIBegin();
  Serial.println("DT BOOT: GUI ready"); Serial.flush();
  for(int i=0;i<8;i++){Board::serviceLVGL();delay(5);}
  drum_init(); loadKitAudio(0); setupI2S();
  Serial.println("DT BOOT: audio initialized"); Serial.flush();
  if(xTaskCreatePinnedToCore(audioTask,"RTAL_AUDIO",8192,nullptr,configMAX_PRIORITIES-2,nullptr,1)!=pdPASS)abort();
  dtKitStoreBegin();
  dtSeqBegin();
  dtMidiBegin();
  // Restore only saved slot references, never start transport automatically.
  DTRecallState last{};if(dtMidiReadRecall(last)){
    if(last.kit<128&&last.kit!=dtKitCurrentSlot()){dtKitRequestLoad(last.kit);dtKitStoreService();}
    if(last.pattern!=0){dtSeqRequest(1,last.pattern);dtSeqService();}
    if(last.song<128){dtSongRequest(false,last.song);dtSeqService();}
    dtSeqRestoreRecall(last.mode,last.external);sendEvent(EV_MASTER,last.master);
  }
  if(xTaskCreatePinnedToCore([](void*){for(;;){Board::serviceLVGL();dtUIRefresh();vTaskDelay(pdMS_TO_TICKS(10));}},"DT_GUI",16384,nullptr,4,nullptr,0)!=pdPASS)abort();
  if(xTaskCreatePinnedToCore([](void*){for(;;){pollMidi();midiClockOut();vTaskDelay(1);}},"DT_MIDI",4096,nullptr,5,nullptr,0)!=pdPASS)abort();
  if(xTaskCreatePinnedToCore([](void*){for(;;)controlService();},"DT_CONTROL",16384,nullptr,2,nullptr,0)!=pdPASS)abort();
  Serial.println("RTAL DRUMTRONIQUE V1.0.2 FINAL | 44100 Hz | 256 frames | 10 channels | DSP PORT");
  Serial.println("MIDI configurable OMNI/1..16 | notes 53..62 | CC32 bank 0 kit/1 pattern/2 song");
  Serial.println("CC14 edit channel 0..127 -> drum 1..10 | 24 mapped CCs | CC22 4..103 -> 0..127 | CC7 master");
}
void loop(){delay(1000);}
static void controlService() {
  dtKitStoreService();
  dtSeqService();
  bool transportRunning,external;uint16_t tempo;dtSeqTransportView(transportRunning,external,tempo);
  if(!transportRunning)dtMidiService();
  static uint32_t recallPoll=0;if(!transportRunning&&millis()-recallPoll>=500){recallPoll=millis();DTRecallState r{};bool mode,ext;dtSeqRecallView(r.pattern,r.song,mode,ext);r.mode=mode;r.external=ext;r.kit=dtKitCurrentSlot();r.master=__atomic_load_n(&recallMaster,__ATOMIC_RELAXED);dtMidiRecallService(r);}
  static uint32_t last=0;
  if(millis()-last>=2000) {
    last=millis();
    Serial.printf("RTAL DT | blocks=%lu dsp_max=%lu us total_max=%lu us xruns=%lu drops=%lu kit=%u heap=%lu rt_drops=%lu psram_free=%lu prewrite_max=%lu us deadline_misses=%lu usb_tx_drops=%lu\n",
      (unsigned long)__atomic_load_n(&audio_blocks,__ATOMIC_RELAXED),(unsigned long)__atomic_exchange_n(&max_dsp_us,0,__ATOMIC_RELAXED),
      (unsigned long)__atomic_exchange_n(&max_total_us,0,__ATOMIC_RELAXED),(unsigned long)__atomic_load_n(&xruns,__ATOMIC_RELAXED),(unsigned long)__atomic_load_n(&event_drops,__ATOMIC_RELAXED),(unsigned)kit_index,(unsigned long)ESP.getFreeHeap(),(unsigned long)__atomic_load_n(&rtDrops,__ATOMIC_RELAXED),(unsigned long)ESP.getFreePsram(),(unsigned long)__atomic_exchange_n(&prewriteMax,0,__ATOMIC_RELAXED),(unsigned long)__atomic_load_n(&deadlineMisses,__ATOMIC_RELAXED),(unsigned long)__atomic_load_n(&usbTxDrops,__ATOMIC_RELAXED));

  }
  // Serial console (115200): SAVE 016, LOAD 016, NAME My Kit, STATUS.
  static char command[64]; static uint8_t commandLen=0;
  while(Serial.available()) {
    char c=(char)Serial.read();
    if(c=='\r'||c=='\n') { if(commandLen){command[commandLen]=0;dtKitConsole(command);commandLen=0;} }
    else if(commandLen<sizeof(command)-1)command[commandLen++]=c;
  }
  delay(1);
}

// Setup/control is the sole producer; audio task is the sole consumer.
// A stale queue event cannot claim a later request. Once claimed, wait for
// completion rather than falsely reporting a failed load that later applies.
static bool runKitTransfer(uint8_t type){
  const uint32_t id=kitTransfer.begin();
  if(!sendEvent(type,0,0,0,id)){kitTransfer.cancel(id);return false;}
  const uint32_t start=millis();
  while(!kitTransfer.done(id)){
    if(millis()-start>=150u && kitTransfer.cancel(id))return false;
    delay(1);
  }
  return true;
}
bool dtKitAudioSnapshot(DTKitPayload &out) {
  if(!runKitTransfer(EV_SNAPSHOT))return false;
  memcpy(out.params,transferKit.params,sizeof(out.params));out.master=transferKit.master;
  return true;
}
bool dtKitAudioApply(const DTKitPayload &in) {
  if(!dtKitPayloadValid(in))return false;
  memcpy(&transferKit,&in,sizeof(in));
  return runKitTransfer(EV_APPLY);
}
