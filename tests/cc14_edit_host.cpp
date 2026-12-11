#include <cassert>
#include <cstdio>
#include "../DT_SeqUI.cpp"
uint32_t mockMicros=0;
static uint8_t selected=0, cursor=0;
static uint8_t lengths[10]={64,16,32,48,64,16,32,48,64,16};
uint8_t dtSelected(){return selected;}
void dtSelect(uint8_t ch){assert(ch<10);selected=ch;}
void dtSeqView(uint8_t t,uint8_t,DTSeqView &v){v.cursor=cursor;v.trackLength=lengths[t];}
void dtSeqCursor(uint8_t s){cursor=s;}
int main(){
 track=0;page=2;cursor=35;advConfirm=22;force=false;dtSelect(1);syncEditTrack(dtSelected());assert(track==1&&page==0&&cursor==0&&advConfirm==-1&&force);
 cursor=27;selectEditTrack(2);assert(dtSelected()==2&&track==2&&page==1&&cursor==27);
 force=false;syncEditTrack(2);assert(!force);syncEditTrack(10);assert(track==2);
 for(unsigned v=0;v<128;++v){dtSelect(v*10/128);syncEditTrack(dtSelected());assert(track==dtSelected());}
 assert(track==9);puts("PASS: Simulated CC14 0..127, actual SEQ selection helper, cursor/page bounds, touch selection and confirmation reset");
}
