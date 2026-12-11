// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include <stdint.h>
#include <string.h>
// 24 PPQN, alternating swing, snapshot and record cursor.
// Audio-owned scheduling; design provenance: see CREDITS.md.
// Drum-specific implementation: one byte per hit, audio-frame timebase.
struct DTPattern {
 char name[24]; uint16_t tempo, mute, solo; uint8_t length[4], swing, reserved;
 uint8_t cell[4][10][64]; // low 7 bits velocity, high bit accent; zero = rest
};
static_assert(sizeof(DTPattern)==2596,"pattern ABI");
inline bool dtPatternValid(const DTPattern &p){
 if(!memchr(p.name,0,24)||!p.name[0]||p.tempo<40||p.tempo>300||p.swing>45||p.mute>1023||p.solo>1023||p.reserved)return false;
 for(unsigned v=0;v<4;v++){if(p.length[v]!=16&&p.length[v]!=32&&p.length[v]!=64)return false;for(unsigned t=0;t<10;t++)for(unsigned s=0;s<64;s++)if(p.cell[v][t][s]==128)return false;}return true;
}
inline DTPattern dtDefaultPattern(){DTPattern p{};strcpy(p.name,"CLASSIC GRID");p.tempo=120;for(unsigned v=0;v<4;v++){p.length[v]=16;for(unsigned s=0;s<16;s++){if(s%4==0)p.cell[v][0][s]=115;if(s%8==4)p.cell[v][1][s]=110;if(s%2==0)p.cell[v][3][s]=80;}}return p;}
// V2 extension: all-zero defaults reproduce V1 exactly. 4 bytes per step.
struct DTStepExtra {
 uint8_t probability, timing, lockParam, lockValue;
 uint8_t chance() const {return probability?probability-1:100;}
 uint8_t ratchet() const {return (timing&7)+1;}
 uint8_t delay() const {return timing>>3;}
};
struct DTAdvanced {
 DTStepExtra step[4][10][64];
 uint8_t trackLength[4][10], direction[4][10], chain, reserved;
};
static_assert(sizeof(DTAdvanced)==10322,"V2 extension ABI");
inline bool dtAdvancedValid(const DTAdvanced &a){
 if(a.reserved || (a.chain!=0&&a.chain!=3&&a.chain!=15))return false;
 for(unsigned v=0;v<4;v++)for(unsigned t=0;t<10;t++){
  if(a.trackLength[v][t]>64||a.direction[v][t]>3)return false;
  for(const auto &e:a.step[v][t])if(e.probability>101||e.delay()>25||e.lockParam>24||e.lockValue>127)return false;
 }return true;
}
// V3: 0 = unlocked, 1..128 = raw value 0..127. All 24 locks per step.
struct DTMultiLocks {uint8_t step[4][10][64][24];};
static_assert(sizeof(DTMultiLocks)==61440,"V3 lock ABI");
inline bool dtMultiValid(const DTMultiLocks &m){for(const auto &v:m.step)for(const auto &t:v)for(const auto &s:t)for(auto x:s)if(x>128)return false;return true;}
struct DTStepHit {uint8_t param,value;uint8_t multi[24]; // legacy V2 lock plus V3 overrides
 bool active()const{if(param)return true;for(auto x:multi)if(x)return true;return false;}
};
// Fixed lookahead for asynchronous DIN input; wrap-safe micros comparison.
inline bool dtClockDue(uint32_t logicalUs,uint32_t receivedUs){return (int32_t)(logicalUs-(receivedUs+8000u))>=0;}
// Song row modes: 0..3 A-D, 4 AB, 5 ABCD; 255 pattern = live editor (legacy).
struct DTSongSettings {
 uint8_t kitMode=0,kit=0,tempoMode=1,swingMode=1,swing=0,bpmLo=120,bpmHi=0;
 uint8_t rowKit[16]{},rowBpmLo[16]={120,120,120,120,120,120,120,120,120,120,120,120,120,120,120,120},rowBpmHi[16]{};
 uint16_t bpm()const{return bpmLo+256u*bpmHi;} uint16_t rowBpm(unsigned i)const{return rowBpmLo[i]+256u*rowBpmHi[i];}
 void setBpm(unsigned n){bpmLo=n&255;bpmHi=n>>8;} void setRowBpm(unsigned i,unsigned n){rowBpmLo[i]=n&255;rowBpmHi[i]=n>>8;}
};
static_assert(sizeof(DTSongSettings)==55,"song settings ABI");
inline bool dtSongSettingsValid(const DTSongSettings &s){if(s.kitMode>2||s.kit>127||s.tempoMode>2||s.swingMode>1||s.swing>45||s.bpm()<40||s.bpm()>300)return false;for(unsigned i=0;i<16;i++)if(s.rowKit[i]>127||s.rowBpm(i)<40||s.rowBpm(i)>300)return false;return true;}
struct DTSong { uint8_t length=4, loop=1; uint8_t var[16]={0,1,2,3}; uint8_t repeats[16]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}; uint8_t pattern[16]={255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255}; DTSongSettings settings{}; };
inline bool dtSongValid(const DTSong &s){if(!dtSongSettingsValid(s.settings)||s.length<1||s.length>16||s.loop>1)return false;for(unsigned i=0;i<16;i++)if(s.var[i]>5||(s.pattern[i]>127&&s.pattern[i]!=255)||s.repeats[i]<1||s.repeats[i]>16)return false;return true;}
struct DTCachedPattern {DTPattern p; DTAdvanced adv; DTMultiLocks multi;};
class DTSeqCore {
public:
 DTPattern p=dtDefaultPattern(); DTAdvanced adv{}; DTMultiLocks *multi=nullptr; // owned by storage; PSRAM on target
 DTSong song{}; bool songMode=false; uint8_t songPos=0,songRepeat=0; bool songEnded=false;
 const DTCachedPattern *songCache[16]{}; bool songReady=true,songBlocked=false,songCacheStale=false; uint8_t songPart=0,songOverride=255;
 bool hasSongKits()const{return song.settings.kitMode!=0;}
 uint8_t songKit(unsigned pos)const{return !hasSongKits()?255:song.settings.kitMode==1?song.settings.kit:song.settings.rowKit[pos];}
 uint16_t playTempo()const{return !songMode||song.settings.tempoMode==1?playPattern().tempo:song.settings.tempoMode==0?song.settings.bpm():song.settings.rowBpm(songPos);}
 uint8_t playSwing()const{return songMode&&song.settings.swingMode==0?song.settings.swing:playPattern().swing;}
 bool hasStoredPatterns() const {for(unsigned i=0;i<song.length;i++)if(song.pattern[i]!=255)return true;return false;}
 const DTCachedPattern *playingCache()const{return songMode&&songReady&&song.pattern[songPos]!=255?songCache[songPos]:nullptr;}
 const DTPattern &playPattern()const{auto c=playingCache();return c?c->p:p;}
 const DTAdvanced &playAdvanced()const{auto c=playingCache();return c?c->adv:adv;}
 const DTMultiLocks *playLocks()const{auto c=playingCache();return c?&c->multi:multi;}
 uint8_t songParts(unsigned pos)const{return song.var[pos]==5?4:song.var[pos]==4?2:1;}
 uint8_t songVariation(unsigned pos,unsigned part)const{return song.var[pos]<4?song.var[pos]:part;}
 uint8_t playTrackLen(uint8_t v,uint8_t t)const{auto &a=playAdvanced();return a.trackLength[v][t]?a.trackLength[v][t]:playPattern().length[v];}
 uint8_t playMap(uint8_t v,uint8_t t,uint8_t phase){unsigned n=playTrackLen(v,t);switch(playAdvanced().direction[v][t]){case 1:return n-1-phase%n;case 2:{unsigned k=n>1?phase%(2*n-2):0;return k<n?k:2*n-2-k;}case 3:return random()%n;default:return phase%n;}}
 uint32_t revision=1, clean=1; uint8_t variation=0, requestedVar=0, next=0, current=255, currentVar=0, rec=0, cursor=0;
 bool external=false, running=false; uint64_t frame=0, due=0, lastOn=0, pendingDue=0; // Q16 audio frames
 uint32_t periodUs=20833,lastClockUs=0; bool haveClock=false,first=true,pending=false;
 uint8_t trackPhase[10]{}, trackCurrent[10]{}; bool manualVar=false, firstBar=true;
 struct Repeat {uint64_t at, spacing; uint8_t count, velocity; DTStepHit lock;};
 Repeat repeat[10]{}; uint32_t rng=0x923ab745u;
 uint32_t random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
 uint8_t trackLen(uint8_t v,uint8_t t)const{return adv.trackLength[v][t]?adv.trackLength[v][t]:p.length[v];}
 void resetTracks(){memset(trackPhase,0,sizeof(trackPhase));memset(trackCurrent,255,sizeof(trackCurrent));}
 void cancelRepeats(){for(auto &r:repeat)r.count=0;}
 uint8_t mapStep(uint8_t v,uint8_t t,uint8_t phase){unsigned n=trackLen(v,t);switch(adv.direction[v][t]){case 1:return n-1-phase%n;case 2:{unsigned k=n>1?phase%(2*n-2):0;return k<n?k:2*n-2-k;}case 3:return random()%n;default:return phase%n;}}
 void advanceTrack(uint8_t v,uint8_t t){unsigned n=playTrackLen(v,t);unsigned cycle=playAdvanced().direction[v][t]==2&&n>1?2*n-2:n;trackPhase[t]=(trackPhase[t]+1)%cycle;}
 uint8_t ticks=0; uint32_t hits=0; uint64_t lastPeriod=0;
 void edit(){++revision;}
 void replace(const DTPattern &value,const DTAdvanced *extra=nullptr){stop();songMode=false;songPos=songRepeat=songPart=0;songEnded=false;p=value;if(extra)adv=*extra;else memset(&adv,0,sizeof(adv));resetTracks();manualVar=false;firstBar=true;variation=requestedVar=0;next=cursor=0;rec=0;current=255;edit();clean=revision;}
 uint64_t base() const {return (44100ULL*60*65536)/(4*playTempo());}
 uint64_t extBase() const {return (uint64_t)periodUs*6*44100*65536/1000000;}
 void stop(){songOverride=255;running=false;pending=false;current=255;cancelRepeats();memset(trackCurrent,255,sizeof(trackCurrent));}
 void start(bool reset){if(songBlocked||(songMode&&(!songReady||songCacheStale)))return;if(songMode)for(unsigned i=0;i<song.length;i++)if(song.pattern[i]!=255&&!songCache[i])return;if(reset||songEnded){songOverride=255;songPos=songRepeat=songPart=0;songEnded=false;variation=songMode?songVariation(0,0):requestedVar;next=0;cursor=0;resetTracks();firstBar=true;manualVar=false;}cancelRepeats();running=true;first=true;ticks=0;pending=false;due=frame;current=255;}
 void setExternal(bool b){if(external!=b){stop();external=b;haveClock=false;}}
 void clock(uint8_t b,uint32_t us){
  if(b==0xF8){if(haveClock){uint32_t d=us-lastClockUs;if(d>=7000&&d<=65000)periodUs=(periodUs*3+d)/4;else if(d>65000)periodUs=20833;}lastClockUs=us;haveClock=true;}
  if(!external)return;
  if(b==0xFA){start(true);return;}if(b==0xFB){if(!running)start(false);return;}if(b==0xFC){stop();return;}
  if(b!=0xF8||!running)return;
  if(first||++ticks>=6){first=false;ticks=0;pending=true;pendingDue=frame+(next&1?extBase()*playSwing()/100:0);}
 }
 void setVariation(uint8_t v){if(v>3)return;requestedVar=v;cursor=0;manualVar=true;if(!running&&!songMode){variation=v;next=0;resetTracks();firstBar=true;}}
 void setLength(uint8_t v,uint8_t n){if(v>3||(n!=16&&n!=32&&n!=64))return;if(p.length[v]!=n){p.length[v]=n;edit();if(v==requestedVar&&cursor>=n)cursor=0;}}
 void setCell(uint8_t v,uint8_t t,uint8_t s,uint8_t x){if(v<4&&t<10&&s<64&&x!=128&&p.cell[v][t][s]!=x){p.cell[v][t][s]=x;edit();}}
 uint8_t upcomingVariation()const{
  if(next!=0)return variation;if(songMode){if(firstBar)return songVariation(songPos,songPart);if(songPart+1<songParts(songPos))return songVariation(songPos,songPart+1);if(songRepeat+1<song.repeats[songPos])return songVariation(songPos,0);return songVariation((songPos+1)%song.length,0);}if(firstBar||manualVar||!adv.chain)return requestedVar;
  for(unsigned i=1;i<=4;i++){uint8_t v=(variation+i)%4;if(adv.chain&(1<<v))return v;}return variation;
 }
 void record(uint8_t t,uint8_t vel){
  if((songMode&&hasStoredPatterns())||!rec||rec>2||t>=10||!vel||(rec==2&&!running))return;
  uint8_t v=requestedVar,s=cursor;
  if(rec==2){
   if(songMode&&!song.loop&&next==0&&!firstBar&&songPos+1==song.length&&songRepeat+1==song.repeats[songPos]&&songPart+1==songParts(songPos)&&current!=255&&frame-lastOn>=lastPeriod*(100+(current&1?-(int)playSwing():(int)playSwing()))/200)return;
   bool previous=current!=255&&frame-lastOn<lastPeriod*(100+(current&1?-(int)playSwing():(int)playSwing()))/200;
   if(previous){v=currentVar;s=trackCurrent[t];}
   else{v=upcomingVariation();uint8_t phase=v==variation?trackPhase[t]:0;
    // A random future step is not predictable without consuming RNG. Record
    // to the last heard step in RANDOM mode; before first hit use phase zero.
    if(adv.direction[v][t]==3)s=(v==currentVar&&trackCurrent[t]!=255&&current!=255)?trackCurrent[t]:phase%trackLen(v,t);
    else s=mapStep(v,t,phase);
   }
  }
  if(s>=trackLen(v,t))s=0;setCell(v,t,s,vel&127);if(rec==1)cursor=(s+1)%trackLen(v,t);
 }
 // REC AUTO writes the most recently played per-track step, never the kit.
 // Return true if armed, including blocked states; callers must not edit base patch.
 bool recordAutomation(uint8_t t,uint8_t param,uint8_t value){
  if(rec!=3)return false;
  if(!running||!multi||current==255||songMode||t>=10||param>=24||value>127||trackCurrent[t]>=trackLen(currentVar,t))return true;
  auto &e=adv.step[currentVar][t][trackCurrent[t]];auto &x=multi->step[currentVar][t][trackCurrent[t]][param];
  if(e.lockParam==param+1){e.lockParam=e.lockValue=0;x=value+1;edit();}else if(x!=value+1){x=value+1;edit();}return true;
 }
 // Audio owned clock, bounded one repeat per track per quantum.
 void quantum(uint8_t *out,DTStepHit *locks=nullptr){
  memset(out,0,10);if(locks)memset(locks,0,10*sizeof(*locks));
  if(running&&((!external&&frame>=due)||(external&&pending&&frame>=pendingDue))){
   pending=false;if(next>=playPattern().length[variation])next=0;
   if(next==0){uint8_t old=variation,oldPos=songPos;
    if(songMode){
     if(!firstBar && ++songPart>=songParts(songPos)){songPart=0;if(++songRepeat>=song.repeats[songPos]){songRepeat=0;if(++songPos>=song.length){if(!song.loop){songPos=song.length-1;songRepeat=song.repeats[songPos]-1;songPart=songParts(songPos)-1;songEnded=true;stop();frame+=16ULL<<16;return;}songPos=0;}}}
     variation=songVariation(songPos,songPart);if(songOverride<4){variation=songOverride;songOverride=255;}
    }else variation=upcomingVariation();
    if(old!=variation||(songMode&&oldPos!=songPos))resetTracks();firstBar=false;manualVar=false;
   }
   const auto &pp=playPattern();const auto &aa=playAdvanced();const auto *mm=playLocks();
   current=next;currentVar=variation;lastOn=frame;lastPeriod=external?extBase():base();
   uint64_t delta=lastPeriod*(100+(current&1?-(int)playSwing():(int)playSwing()))/100;
   for(unsigned t=0;t<10;t++){
    uint8_t st=playMap(variation,t,trackPhase[t]);trackCurrent[t]=st;advanceTrack(variation,t);
    auto &r=repeat[t];r.count=0;const uint8_t x=pp.cell[variation][t][st];const auto &e=aa.step[variation][t][st];
    if(!x||(pp.mute&(1<<t))||(pp.solo&&!(pp.solo&(1<<t))))continue;
    unsigned chance=e.chance();if(!chance||(chance<100&&random()%100>=chance))continue;
    unsigned vel=x&127;if(x&128){vel+=20;if(vel>127)vel=127;}
    const uint64_t delay=e.delay()?delta*e.delay()/100:0;
    r.at=frame+delay;r.spacing=e.ratchet()>1?(delta-delay)/e.ratchet():0;r.count=e.ratchet();r.velocity=vel;r.lock={e.lockParam,e.lockValue,{}};if(mm)memcpy(r.lock.multi,mm->step[variation][t][st],24);
   }
   ++hits;next=(next+1)%pp.length[variation];if(!external)due+=delta;
  }
  if(running)for(unsigned t=0;t<10;t++){auto &r=repeat[t];if(r.count&&frame>=r.at){
   if(!(playPattern().mute&(1<<t))&&(!playPattern().solo||(playPattern().solo&(1<<t)))){out[t]=r.velocity;if(locks)locks[t]=r.lock;}
   --r.count;r.at+=r.spacing;
  }}
  frame+=16ULL<<16;
 }
};
