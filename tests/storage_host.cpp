#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
uint32_t mockMicros=0;
FakeSD SD{};namespace Board{bool sdReady(){return true;}}
int main(int argc,char **argv){assert(argc==2);SD.root=argv[1];dtSeqBegin();dtSongEdit(0,7,-1);dtSongEdit(0,10,1);dtSongEdit(0,13);DTSeqView v{};dtSeqView(0,0,v);assert(v.slot==0&&!v.dirty&&v.tempo==102);for(int i=0;i<128;i++){dtSeqRequest(1,i);dtSeqService();dtSeqView(0,0,v);assert(v.slot==i&&!v.dirty);}
 // Reproduce the UI workflow using production API, with distinguishable audio hits.
 for(unsigned a=0;a<4;a++){dtSeqVar(a);dtSeqClear();dtSeqToggle(a,0);while(true){dtSeqView(a,0,v);if(v.length==16)break;dtSeqLength();}}
 dtSeqVar(0);dtSeqAdvancedEdit(0,0,ADV_CHAIN);dtSeqAdvancedEdit(0,0,ADV_CHAIN);dtSeqPlay();
 unsigned bars=0;uint8_t last=255;for(unsigned q=0;q<500000&&bars<9;q++){uint8_t h[10];dtSeqAudio(h);for(unsigned t=0;t<10;t++)if(h[t]){dtSeqView(t,0,v);assert(t==bars%4&&v.activeVar==t&&v.var==0&&v.chain==15);assert(t!=last);last=t;bars++;}}
 assert(bars==9);dtSeqStop();dtSeqRequest(1,127);dtSeqService();dtSeqView(0,0,v);puts("PASS: production edit/play API ABCD, nine distinct audible variation starts, editor stays A");
 // Real public MIDI input / view path: display does not modify pattern tempo/dirty state.
 dtSeqView(0,0,v);const auto originalTempo=v.tempo;const auto originalRevision=v.revision;
 for(int i=0;i<32;i++){mockMicros+=20000;dtSeqClockDisplayTick(mockMicros);}
 dtSeqView(0,0,v);assert(!v.external&&!v.externalBpm);
 dtSeqSync();dtSeqView(0,0,v);assert(v.external&&v.externalBpm==125&&v.tempo==originalTempo&&!v.dirty);
 dtSeqTempo(5);dtSeqView(0,0,v);assert(v.tempo==originalTempo&&v.revision==originalRevision);
 mockMicros+=600000;dtSeqView(0,0,v);assert(v.external&&!v.externalBpm&&!v.dirty);
 dtSeqSync();dtSeqView(0,0,v);assert(!v.external&&!v.externalBpm&&v.tempo==originalTempo&&!v.dirty);
 puts("PASS: external display view, timeout, INT tempo and revision preserved");
 // V1 migration uses all-zero advanced defaults. Exercise V2 through the actual edit API.
 assert(v.extra.chance()==100&&v.extra.ratchet()==1&&v.extra.delay()==0&&!v.extra.lockParam&&!v.trackOverride&&!v.chain);
 dtSeqCursor(0);dtSeqAdvancedEdit(0,0,ADV_PROB,-37);dtSeqAdvancedEdit(0,0,ADV_RATCHET,7);dtSeqAdvancedEdit(0,0,ADV_DELAY,25);dtSeqAdvancedEdit(0,0,ADV_LOCK_PARAM,24);dtSeqAdvancedEdit(0,0,ADV_LOCK_VALUE,89);dtSeqAdvancedEdit(0,0,ADV_TRACK_LENGTH,5-(int)v.length);dtSeqAdvancedEdit(0,0,ADV_DIRECTION);dtSeqAdvancedEdit(0,0,ADV_CHAIN);
 dtSeqView(0,0,v);assert(v.extra.chance()==63&&v.extra.ratchet()==8&&v.extra.delay()==25&&v.extra.lockParam==24&&v.extra.lockValue==89&&v.trackLength==5&&v.direction==1&&v.chain==3&&v.dirty);
 dtSeqAdvancedEdit(0,0,ADV_COPY_STEP);dtSeqCursor(1);dtSeqView(0,0,v);assert(v.extra.chance()==63&&v.extra.lockValue==89);dtSeqAdvancedEdit(0,0,ADV_COPY_TRACK);dtSeqView(1,0,v);assert(v.extra.ratchet()==8&&v.trackLength==5&&v.direction==1);dtSeqAdvancedEdit(1,1,ADV_CLEAR_TRACK);dtSeqView(1,0,v);assert(v.extra.chance()==100&&!v.extra.lockParam&&!v.cell[0]&&!v.cell[1]);
 dtSeqCopy();dtSeqVar(1);dtSeqCursor(0);dtSeqView(0,0,v);assert(v.extra.chance()==63&&v.trackLength==5&&v.direction==1);dtSeqClear();dtSeqView(0,0,v);assert(v.extra.chance()==100&&!v.extra.lockParam);dtSeqVar(0);dtSeqCursor(0);
 dtSeqRequest(2,125);dtSeqService();dtSeqRequest(1,125);dtSeqService();dtSeqView(0,0,v);assert(v.slot==125&&!v.dirty&&v.extra.chance()==63&&v.extra.ratchet()==8&&v.extra.delay()==25&&v.extra.lockParam==24&&v.extra.lockValue==89&&v.trackLength==5&&v.direction==1&&v.chain==3);
 // Verify header version/size, corrupt the extension rather than the V1 portion.
 FILE *vf=fopen(SD.path("/RTAL_DRUMTRONIQUE/PATTERNS/P125.rtp").c_str(),"r+b");assert(vf);unsigned char header[16];assert(fread(header,1,16,vf)==16&&header[4]==2&&header[5]==0);assert(fseek(vf,0,SEEK_END)==0&&ftell(vf)==16+2596+10322);fseek(vf,16+2596+3,SEEK_SET);int old=fgetc(vf);fseek(vf,16+2596+3,SEEK_SET);fputc(old^1,vf);fclose(vf);dtSeqRequest(1,125);dtSeqService();dtSeqView(0,0,v);assert(v.extra.chance()==100&&!v.extra.lockParam&&!v.chain&&!v.trackOverride);
 // Build a genuine V2 file from the original factory V1 payload.
 {const std::string name=SD.path("/RTAL_DRUMTRONIQUE/PATTERNS/P124.rtp");FILE*f=fopen(name.c_str(),"rb");assert(f);uint8_t header[16];DTPattern p{};DTAdvanced a{};assert(fread(header,1,16,f)==16&&fread(&p,1,sizeof(p),f)==sizeof(p));fclose(f);a.step[0][0][0]={0,0,2,37};uint32_t crc=~0u;auto update=[&](const void*ptr,size_t n){auto b=(const uint8_t*)ptr;while(n--){crc^=*b++;for(int i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1)));}};update(&p,sizeof(p));update(&a,sizeof(a));crc=~crc;uint32_t bytes=sizeof(p)+sizeof(a);header[4]=2;memcpy(header+8,&bytes,4);memcpy(header+12,&crc,4);f=fopen(name.c_str(),"wb");assert(f&&fwrite(header,1,16,f)==16&&fwrite(&p,1,sizeof(p),f)==sizeof(p)&&fwrite(&a,1,sizeof(a),f)==sizeof(a));fclose(f);}
 dtSeqRequest(1,124);dtSeqService();dtSeqView(0,0,v);assert(v.lockCount==1&&v.locks[1]==38&&v.multiReady&&v.lockFlags[0]);
 for(unsigned i=0;i<24;i++)dtSeqSetLock(0,0,i,i*127/23);dtSeqView(0,0,v);assert(v.lockCount==24&&v.locks[0]==1&&v.locks[23]==128&&!v.extra.lockParam&&v.dirty);
 dtSeqSetLock(0,0,5,-1);dtSeqView(0,0,v);assert(v.lockCount==23&&!v.locks[5]);dtSeqSetLock(0,0,5,0);dtSeqView(0,0,v);assert(v.lockCount==24&&v.locks[5]==1);
 dtSeqAdvancedEdit(0,0,ADV_COPY_STEP);dtSeqCursor(1);dtSeqView(0,0,v);assert(v.lockCount==24&&v.lockFlags[1]);dtSeqAdvancedEdit(0,1,ADV_COPY_TRACK);dtSeqView(1,0,v);assert(v.lockCount==24);dtSeqAdvancedEdit(1,1,ADV_CLEAR_TRACK);dtSeqView(1,0,v);assert(!v.lockCount&&!v.lockFlags[0]&&!v.lockFlags[1]);
 dtSeqCopy();dtSeqVar(1);dtSeqView(0,0,v);assert(v.lockCount==24);dtSeqClear();dtSeqView(0,0,v);assert(!v.lockCount);dtSeqVar(0);dtSeqCursor(0);
 dtSeqRequest(2,123);dtSeqService();dtSeqClearLocks(0,0);dtSeqView(0,0,v);assert(!v.lockCount&&v.dirty);dtSeqRequest(1,123);dtSeqService();dtSeqView(0,0,v);assert(v.lockCount==24&&!v.dirty&&v.locks[23]==128&&v.locks[5]==1);
 // Corrupt V3-only lock area; production parser must recover V1 backup.
 {FILE*f=fopen(SD.path("/RTAL_DRUMTRONIQUE/PATTERNS/P123.rtp").c_str(),"r+b");assert(f);fseek(f,16+2596+10322+23,SEEK_SET);fputc(129,f);fclose(f);}dtSeqRequest(1,123);dtSeqService();dtSeqView(0,0,v);assert(!v.lockCount&&!v.dirty);puts("PASS: genuine V2 load, all 24 locks, V3 roundtrip, copy/clear, CRC recovery in V3 lock area");
 dtSeqRequest(1,127);dtSeqService();puts("PASS: advanced edit/copy/clear, V1 defaults, V2 compact roundtrip, V2 header and CRC extension recovery");
 dtSeqRename("TEST EDIT");dtSeqView(0,0,v);assert(v.dirty);dtSeqRequest(2,127);dtSeqService();dtSeqView(0,0,v);assert(!v.dirty&&!strcmp(v.name,"TEST EDIT"));assert(SD.exists("/RTAL_DRUMTRONIQUE/PATTERNS/P127.bak"));
 dtSeqToggle(0,0);dtSeqView(0,0,v);assert(v.dirty);dtSeqRequest(1,127);dtSeqService();dtSeqView(0,0,v);assert(!v.dirty&&!strcmp(v.name,"TEST EDIT"));
 FILE *f=fopen(SD.path("/RTAL_DRUMTRONIQUE/PATTERNS/P127.rtp").c_str(),"r+b");assert(f);fseek(f,100,SEEK_SET);int c=fgetc(f);fseek(f,100,SEEK_SET);fputc(c^1,f);fclose(f);dtSeqRequest(1,127);dtSeqService();dtSeqView(0,0,v);assert(!strcmp(v.name,"PATTERN LAB"));
 dtSeqRename("RECOVERED");dtSeqRequest(2,127);dtSeqService();dtSeqView(0,0,v);assert(!v.dirty&&!strcmp(v.name,"RECOVERED"));
 SD.remove("/RTAL_DRUMTRONIQUE/PATTERNS/P126.rtp");dtSeqRename("UNSAVED");dtSeqRequest(1,126);dtSeqService();dtSeqView(0,0,v);assert(v.slot==127&&v.dirty&&!strcmp(v.name,"UNSAVED"));char m[64];dtSeqStorageStatus(m,sizeof(m));assert(strstr(m,"FAILED"));puts("PASS: all 128 bank files loaded by production parser, save/reload, CRC corruption and backup recovery, save after recovery, failed load retains edits");
 DTSongView sv{};dtSongRename("TEST SONG");dtSongEdit(0,0);dtSongEdit(0,3,2);dtSongEdit(0,4,3);dtSongRequest(true);dtSeqService();dtSongEdit(0,3,1);dtSongRequest(false);dtSeqService();dtSongView(sv);assert(sv.song.var[0]==2&&sv.song.repeats[0]==4);dtSongEdit(0,3,1);dtSongRequest(true);dtSeqService();{FILE*f=fopen(SD.path("/RTAL_DRUMTRONIQUE/SONGS/S000.rts").c_str(),"r+b");assert(f);fseek(f,16,SEEK_SET);fputc(0,f);fclose(f);}dtSongRequest(false);dtSeqService();dtSongView(sv);assert(sv.song.var[0]==2&&sv.song.repeats[0]==4);assert(sv.enabled&&!sv.running&&!strcmp(sv.name,"TEST SONG"));dtSongEdit(0,0);dtSongRename("SECOND");dtSongRequest(true,127);dtSeqService();dtSongRequest(false,0);dtSeqService();dtSongView(sv);assert(sv.enabled&&sv.slot==0);dtSongRequest(false,127);dtSeqService();dtSongView(sv);assert(!sv.enabled&&!sv.running&&sv.slot==127&&!strcmp(sv.name,"SECOND"));puts("PASS: song slots, name, ON/OFF, CRC backup, stopped load");
 // Genuine legacy V1 song on a fresh bank, fallback to S000.
 SD.remove("/RTAL_DRUMTRONIQUE/SONGS/S000.rts");SD.remove("/RTAL_DRUMTRONIQUE/SONGS/S000.bak");
 DTSong legacy{};legacy.var[0]=3;uint32_t crc=~0u;for(unsigned i=0;i<34;i++){crc^=((uint8_t*)&legacy)[i];for(int j=0;j<8;j++)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1)));}uint32_t hdr[]={0x47534452,0x00100001,34,~crc};FILE*lf=fopen(SD.path("/RTAL_DRUMTRONIQUE/SONG.rts").c_str(),"wb");assert(lf&&fwrite(hdr,1,16,lf)==16&&fwrite(&legacy,1,34,lf)==34);fclose(lf);dtSongRequest(false,0);dtSeqService();dtSongView(sv);assert(sv.song.var[0]==3&&!sv.enabled&&!sv.running);puts("PASS: legacy V1 song migration to S000");
}
